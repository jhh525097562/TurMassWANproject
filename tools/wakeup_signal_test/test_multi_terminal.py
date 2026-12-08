import copy
import csv
import io
from contextlib import redirect_stdout
import json
from pathlib import Path
import sys
import tempfile
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0,str(Path(__file__).resolve().parent))
import run
from multi_terminal import Receivers, PortJournal, receiver_config, result_text


class MultiTests(unittest.TestCase):
    def setUp(self):
        self.config=json.loads(Path(__file__).with_name("config.example.json").read_text())
        self.config.update(ids=[47],modes=[3])
        self.case={"case":"m3_id47_r1","mode":3,"id":47,"repeat":1}

    def test_mismatch_wrap_and_other_dimensions(self):
        cfg={**self.config,"test_type":"false_wakeup"}
        rx,target=receiver_config(cfg,{**self.case,"id":255})
        self.assertEqual(target["id"],0)
        self.assertEqual(target["mode"],3)
        self.assertEqual(rx["frequency_hz"],cfg["frequency_hz"])
        cfg.update(receiver_id_offset=0,receiver_mode=2,receiver_frequency_hz=500000000)
        run.validate(cfg)
        rx,target=receiver_config(cfg,self.case)
        self.assertEqual((target["id"],target["mode"],rx["frequency_hz"]),(47,2,500000000))
        cfg.update(receiver_mode=0,receiver_frequency_hz=0)
        with self.assertRaises(ValueError):run.validate(cfg)

    def test_port_journal_identifies_serial_bytes(self):
        journal=Mock()
        PortJournal(journal,"COM_FAKE_2").emit("serial_bytes",base64="QQ==")
        journal.emit.assert_called_once_with("serial_bytes",port="COM_FAKE_2",base64="QQ==")

    def simulation(self,false_test=False,timer_only=False,broken=False):
        cfg={**self.config,"timer_wakeup_ms":140,"timer_guard_ms":40,
             "duration_ms":300,"serial_timeout":.01,"poll_interval":.005,
             "test_type":"false_wakeup" if false_test else "matching","min_radio_window_ms":1}
        tx=Mock()
        radio=threading.Event()
        sleeps={}
        lock=threading.Lock()
        def prepare(device,c,target):
            if broken and device.port=="BAD":raise RuntimeError("AT rejected")
            with lock:sleeps[device.port]=time.monotonic()
            return sleeps[device.port]
        def send(case):
            # Both healthy receivers were prepared before the single shared send.
            self.assertEqual(len(sleeps),1 if broken else 2)
            radio.set()
            return time.monotonic()
        tx.send.side_effect=send
        ready=Mock()
        api=SimpleNamespace(enter_sleep=prepare,configure_terminal=Mock(),wait_terminal_ready=ready,check_cancel=Mock())
        devices={}
        for port in (["GOOD","BAD"] if broken else ["ONE","TWO"]):
            device=Mock(port=port,last_sleep_started=None,recovery_not_before=0.0)
            def awake(timeout,port=port):
                time.sleep(min(timeout,.01))
                if timer_only:return time.monotonic()>=sleeps[port]+.14
                return radio.is_set() and port in ("ONE","GOOD")
            device.awake.side_effect=awake
            devices[port]=device
        receivers=Receivers(devices,Mock(),api)
        result=receivers.attempt(tx,cfg,{**self.case,"attempt":1})
        tx.send.assert_called_once()
        return {r["port"]:r for r in result},tx

    def test_parallel_observation_mixed_response(self):
        result,tx=self.simulation()
        self.assertEqual(result["ONE"]["status"],"PASS")
        self.assertEqual(result["TWO"]["status"],"WAKE_TIMEOUT")
        tx.stop_signal.assert_called_once()

    def test_timer_only_never_passes_radio_window(self):
        result,_=self.simulation(timer_only=True)
        self.assertTrue(all(r["status"]=="WAKE_TIMEOUT" for r in result.values()))

    def test_false_wakeup_classification(self):
        result,_=self.simulation(false_test=True)
        self.assertEqual(result["ONE"]["status"],"FALSE_WAKE")
        self.assertEqual(result["TWO"]["status"],"PASS")
        self.assertEqual(result["ONE"]["receiver_id"],48)

    def test_one_port_config_error_keeps_other_evidence(self):
        result,_=self.simulation(broken=True)
        self.assertEqual(result["BAD"]["status"],"ERROR")
        self.assertEqual(result["GOOD"]["status"],"PASS")

    def test_earlier_false_wake_is_not_erased_by_later_pass(self):
        rx=Receivers({"A":Mock(),"B":Mock()},Mock(),SimpleNamespace(check_cancel=Mock()))
        def attempt(tx,cfg,case):
            return [{"port":p,"status":"FALSE_WAKE" if p=="A" and case["attempt"]==1 else "PASS",
                     "wireless_awake":p=="A" and case["attempt"]==1,"receiver_id":48,
                     "receiver_mode":3,"receiver_frequency_hz":492300000} for p in ("A","B")]
        with patch.object(rx,"attempt",side_effect=attempt) as operation:
            result=rx.run_case(Mock(),{**self.config,"test_type":"false_wakeup"},self.case)
        self.assertEqual(operation.call_count,3)
        self.assertEqual(result["status"],"FALSE_WAKE")
        self.assertEqual(result["terminals"][0]["false_wake_count"],1)
        self.assertEqual(result["terminals"][1]["status"],"PASS")

    def test_normal_success_accumulates_per_terminal(self):
        rx=Receivers({"A":Mock(),"B":Mock()},Mock(),SimpleNamespace(check_cancel=Mock()))
        def attempt(tx,cfg,case):
            return [{"port":p,"status":"PASS" if (case["attempt"]==1)==(p=="A") else "WAKE_TIMEOUT",
                     "receiver_id":47,"receiver_mode":3,"receiver_frequency_hz":492300000}
                    for p in ("A","B")]
        with patch.object(rx,"attempt",side_effect=attempt) as operation:
            result=rx.run_case(Mock(),self.config,self.case)
        self.assertEqual(operation.call_count,2)
        self.assertEqual(result["status"],"PASS")
        self.assertFalse(result["same_attempt_all_pass"])

    def aggregate(self, histories, test_type="matching"):
        rx=Receivers({p:Mock() for p in histories},Mock(),SimpleNamespace(check_cancel=Mock()))
        def attempt(tx,cfg,case):
            rows=[]
            for port, history in histories.items():
                item=history[min(case["attempt"]-1,len(history)-1)]
                status,phase=item if isinstance(item,tuple) else (item,None)
                row={"port":port,"status":status,"receiver_id":47,"receiver_mode":3,
                     "receiver_frequency_hz":492300000}
                if phase:row.update(error_phase=phase,error="simulated failure")
                if status!="ERROR":row["wireless_awake"]=status in ("PASS","FALSE_WAKE") if test_type!="false_wakeup" else status=="FALSE_WAKE"
                rows.append(row)
            return rows
        with patch.object(rx,"attempt",side_effect=attempt):
            return rx.run_case(Mock(),{**self.config,"test_type":test_type},self.case)

    def test_preparation_error_then_pass_preserves_both_facts(self):
        output=io.StringIO()
        with redirect_stdout(output):
            row=self.aggregate({"A":[("ERROR","enter_sleep"),"PASS"],"B":["PASS","PASS"]})
        self.assertEqual(row["status"],"PASS")
        self.assertEqual(row["status_text"],"通过（曾有准备异常）")
        self.assertTrue(row["passed_with_errors"])
        self.assertTrue(row["has_error"])
        self.assertEqual(row["error_attempts"],1)
        self.assertEqual(row["error_phases"],["enter_sleep"])
        self.assertIn("A 最终: 通过（曾有准备异常）",output.getvalue())
        self.assertEqual(row["attempts"][0]["terminals"][0]["status"],"ERROR")
        self.assertFalse(row["terminals"][1]["has_error"])
        self.assertTrue(row["same_attempt_all_pass"])

    def test_later_error_does_not_erase_earlier_wake(self):
        row=self.aggregate({"A":["PASS",("ERROR","enter_sleep")],
                            "B":["WAKE_TIMEOUT","PASS"]},"group_wakeup")
        self.assertEqual(row["status"],"PASS")
        self.assertEqual(row["terminals"][0]["status_text"],"通过（曾有准备异常）")
        self.assertFalse(row["same_attempt_all_pass"])

    def test_error_without_confirmed_wake_remains_error(self):
        row=self.aggregate({"A":[("ERROR","enter_sleep"),"WAKE_TIMEOUT","WAKE_TIMEOUT"]})
        self.assertEqual(row["status"],"ERROR")
        self.assertFalse(row["passed_with_errors"])
        self.assertTrue(row["has_error"])
        self.assertEqual(row["error_attempts"],1)

    def test_other_terminal_failure_keeps_case_failure(self):
        row=self.aggregate({"A":[("ERROR","enter_sleep"),"PASS"],"B":["WAKE_TIMEOUT"]})
        self.assertEqual(row["status"],"WAKE_TIMEOUT")
        self.assertEqual(row["terminals"][0]["status"],"PASS")
        self.assertTrue(row["terminals"][0]["passed_with_errors"])

    def test_false_wakeup_with_unobserved_attempt_is_not_pass(self):
        row=self.aggregate({"A":[("ERROR","enter_sleep"),"PASS","PASS"]},"false_wakeup")
        self.assertEqual(row["status"],"ERROR")
        self.assertEqual(row["attempt_count"],3)

    def test_false_wake_and_error_both_retained(self):
        row=self.aggregate({"A":["FALSE_WAKE",("ERROR","enter_sleep"),"PASS"]},"false_wakeup")
        self.assertEqual(row["status"],"FALSE_WAKE")
        self.assertEqual(row["terminals"][0]["false_wake_count"],1)
        self.assertEqual(row["error_attempts"],1)

    def test_recovery_error_has_accurate_stage_label(self):
        row=self.aggregate({"A":[("ERROR","timer_recovery"),"PASS"]})
        self.assertEqual(row["status_text"],"通过（曾有流程异常）")
        self.assertEqual(row["error_phases"],["timer_recovery"])

    def test_compact_result_omits_zero_error_explanations(self):
        self.assertEqual(result_text({"status":"PASS","error_attempts":0}),"PASS")
        self.assertEqual(result_text({"status":"ERROR","error_attempts":3,
                                      "error_phases":["timer_recovery"]}),"ERROR [异常3次:恢复]")

    def test_sixteen_terminal_final_log_groups_clean_ports(self):
        histories={f"FAKE{i}":[("ERROR","timer_recovery")] if i<4 else ["PASS"] for i in range(16)}
        stream=io.StringIO()
        with redirect_stdout(stream):
            row=self.aggregate(histories,"false_wakeup")
        lines=stream.getvalue().splitlines()
        self.assertEqual(len(lines),5)
        self.assertIn("正常通过12台",lines[-1])
        self.assertNotIn("异常阶段=无",stream.getvalue())
        self.assertEqual(row["error_attempts"],12)

    def test_attempt_log_is_one_line_with_full_journal(self):
        stream=io.StringIO()
        with redirect_stdout(stream):
            rows,_=self.simulation(broken=True)
        self.assertEqual(len(stream.getvalue().splitlines()),1)
        self.assertIn("PASS=1 ERROR=1",stream.getvalue())
        self.assertIn("异常端口=BAD",stream.getvalue())
        self.assertEqual(rows["BAD"]["error_phase"],"enter_sleep")

    def test_cli_exports_recovered_pass_and_error_counters(self):
        cfg={**self.config,"serial_port":"COM_FAKE_A,COM_FAKE_B"}
        result=self.aggregate({"COM_FAKE_A":[("ERROR","enter_sleep"),"PASS"],
                               "COM_FAKE_B":["PASS","PASS"]})
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/"config.json";path.write_text(json.dumps(cfg))
            output=Path(directory)/"result";output.mkdir()
            snapshot={**cfg,"local_bin":str((path.parent/cfg["local_bin"]).resolve())}
            (output/"config.json").write_text(json.dumps(snapshot))
            stream=io.StringIO()
            with patch.object(run,"connect",return_value=(Mock(),"/remote")), \
                    patch.object(run,"WakeTerminal",return_value=Mock()), \
                    patch.object(run,"Transmitter",return_value=Mock()), \
                    patch.object(run,"run_case",return_value=result), \
                    patch.object(run,"download_logs"),redirect_stdout(stream):
                self.assertEqual(run.main(["--config",str(path),"--resume",str(output)]),0)
            self.assertIn("m3_id47_r1: 通过（曾有准备异常） [异常1次:休眠]",stream.getvalue())
            summary=json.loads((output/"summary.json").read_text())
            self.assertEqual(summary["counts"],{"PASS":1,"WAKE_TIMEOUT":0,"FALSE_WAKE":0,"ERROR":0})
            self.assertEqual(summary["passed_with_errors"],1)
            self.assertEqual(summary["error_attempts"],1)
            self.assertEqual(summary["per_terminal"]["COM_FAKE_A"]["passed_with_errors"],1)
            self.assertEqual(summary["per_terminal"]["COM_FAKE_A"]["items_with_errors"],1)
            self.assertEqual(summary["per_group"]["m3_group32"]["COM_FAKE_A"]["error_attempts"],1)
            for name in ("results.csv","terminal_results.csv"):
                with (output/name).open(encoding="utf-8-sig",newline="") as file:
                    saved=list(csv.DictReader(file))
                self.assertEqual(saved[0]["status"],"PASS")
                self.assertEqual(saved[0]["status_text"],"通过（曾有准备异常）")
                self.assertEqual(saved[0]["error_attempts"],"1")
                self.assertEqual(saved[0]["error_phases"],"enter_sleep")
            history=json.loads((output/"results.jsonl").read_text(encoding="utf-8").splitlines()[0])
            self.assertEqual(history["attempts"][0]["terminals"][0]["status"],"ERROR")

    def test_preparation_is_parallel_and_individually_timed(self):
        barrier=threading.Barrier(2)
        cfg={**self.config,"timer_wakeup_ms":100,"timer_guard_ms":20,
             "duration_ms":200,"serial_timeout":.01,"poll_interval":.005,"min_radio_window_ms":1}
        tx=Mock();radio=threading.Event()
        devices={port:Mock(port=port,last_sleep_started=None) for port in ("A","B")}
        def prepare(device,c,target):
            barrier.wait(timeout=1)  # A sequential implementation would time out.
            return time.monotonic()
        def send(case):radio.set();return time.monotonic()
        tx.send.side_effect=send
        for d in devices.values():d.awake.side_effect=lambda timeout:(time.sleep(.002) or radio.is_set())
        api=SimpleNamespace(enter_sleep=prepare,configure_terminal=Mock(),wait_terminal_ready=Mock(),check_cancel=Mock())
        rows=Receivers(devices,Mock(),api).attempt(tx,cfg,{**self.case,"attempt":1})
        self.assertTrue(all(r["status"]=="PASS" for r in rows))
        self.assertTrue(all("deadline" in r for r in rows))
        tx.send.assert_called_once()

    def test_cli_closes_first_port_when_second_open_fails(self):
        cfg={**self.config,"serial_port":"COM_FAKE_A,COM_FAKE_B"}
        device=Mock()
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/"config.json";path.write_text(json.dumps(cfg))
            output=Path(directory)/"result";output.mkdir()
            snapshot={**cfg,"local_bin":str((path.parent/cfg["local_bin"]).resolve())}
            (output/"config.json").write_text(json.dumps(snapshot))
            with patch.object(run,"connect",return_value=(Mock(),"/remote")), \
                    patch.object(run,"WakeTerminal",side_effect=[device,OSError("occupied")]), \
                    patch.object(run,"download_logs"),patch.object(run,"Transmitter") as tx:
                self.assertEqual(run.main(["--config",str(path),"--resume",str(output)]),2)
            device.close.assert_called_once()
            tx.assert_not_called()

    def test_auto_selects_all_ports_and_exports_terminal_counts(self):
        cfg={**self.config,"multi_terminal":True,"test_type":"false_wakeup"}
        devices=[]
        def terminal(*args):
            device=Mock();devices.append(device);return device
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/"config.json"
            path.write_text(json.dumps(cfg))
            output=Path(directory)/"result";output.mkdir()
            snapshot={**cfg,"local_bin":str((path.parent/cfg["local_bin"]).resolve())}
            (output/"config.json").write_text(json.dumps(snapshot))
            result={**self.case,"status":"FALSE_WAKE","attempt_count":3,"test_type":"false_wakeup",
                    "terminals":[{"port":"COM_FAKE_A","status":"FALSE_WAKE","attempt_count":3,
                                 "observed_attempts":3,"false_wake_count":1,"wireless_wake_count":1},
                                {"port":"COM_FAKE_B","status":"PASS","attempt_count":3,
                                 "observed_attempts":3,"false_wake_count":0}]}
            tx=Mock()
            with patch.object(run,"connect",return_value=(Mock(),"/remote")), \
                    patch("serial_probe.detect",return_value=(["COM_FAKE_A","COM_FAKE_B"],[])), \
                    patch.object(run,"WakeTerminal",side_effect=terminal), \
                    patch.object(run,"Transmitter",return_value=tx), \
                    patch.object(run,"run_case",return_value=result),patch.object(run,"download_logs"):
                self.assertEqual(run.main(["--config",str(path),"--resume",str(output)]),1)
            self.assertEqual(len(devices),2)
            for device in devices:device.close.assert_called_once()
            summary=json.loads((output/"summary.json").read_text())
            self.assertEqual(summary["per_terminal"]["COM_FAKE_A"]["FALSE_WAKE"],1)
            self.assertEqual(summary["per_terminal"]["COM_FAKE_A"]["false_wake_count"],1)
            self.assertAlmostEqual(summary["per_terminal"]["COM_FAKE_A"]["false_wake_rate"],1/3)
            self.assertTrue((output/"terminal_results.csv").exists())
            self.assertTrue((output/"terminal_attempts.csv").exists())


if __name__=="__main__":unittest.main()
