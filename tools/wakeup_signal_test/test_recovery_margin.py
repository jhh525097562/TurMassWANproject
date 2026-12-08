import json
from pathlib import Path
import sys
import threading
import time
from types import SimpleNamespace
import unittest
from unittest.mock import Mock,patch

sys.path.insert(0,str(Path(__file__).resolve().parent))
import run
from multi_terminal import Receivers


class Clock:
    now=0.0
    def sleep(self,seconds):self.now+=seconds


class RecoveryTests(unittest.TestCase):
    def setUp(self):
        self.config=json.loads(Path(__file__).with_name("config.example.json").read_text())
        self.case={"case":"m3_id47_r1","mode":3,"id":47,"repeat":1,"attempt":1}

    def test_entersleep_timeout_retains_recovery_anchor(self):
        clock=Clock();clock.now=10
        terminal=Mock(last_sleep_started=None,recovery_not_before=0.0)
        terminal.command.side_effect=TimeoutError("missing ACK")
        with patch.object(run.time,"monotonic",lambda:clock.now),self.assertRaisesRegex(RuntimeError,"先等待定时唤醒"):
            run.enter_sleep(terminal,self.config,self.case)
        self.assertEqual(terminal.last_sleep_started,10)
        self.assertEqual(terminal.recovery_not_before,16)

    def test_no_queries_or_configuration_before_timer_plus_margin(self):
        clock=Clock();clock.now=3
        terminal=Mock(recovery_not_before=6.0)
        queries=[]
        def awake(timeout):queries.append(clock.now);return True
        terminal.awake.side_effect=awake
        with patch.object(run.time,"monotonic",lambda:clock.now),patch.object(run.time,"sleep",clock.sleep):
            run.wait_terminal_ready(terminal,self.config)
        self.assertGreaterEqual(min(queries),6)
        self.assertGreaterEqual(queries[-1]-queries[0],.5)
        self.assertGreaterEqual(len(queries),2)
        terminal.command.assert_not_called()
        self.assertEqual(terminal.recovery_not_before,0)

    def test_intermittent_queries_restart_stable_guard(self):
        clock=Clock();terminal=Mock(recovery_not_before=0.0)
        replies=iter([True,False,True,True,True,True])
        calls=[]
        terminal.awake.side_effect=lambda timeout:(calls.append(clock.now) or next(replies))
        with patch.object(run.time,"monotonic",lambda:clock.now),patch.object(run.time,"sleep",clock.sleep):
            run.wait_terminal_ready(terminal,self.config)
        self.assertGreaterEqual(clock.now,1)

    def test_timer_never_returns_stops_without_configuration(self):
        clock=Clock();terminal=Mock(recovery_not_before=6.0)
        terminal.awake.side_effect=lambda timeout:(clock.sleep(timeout) and False)
        with patch.object(run.time,"monotonic",lambda:clock.now),patch.object(run.time,"sleep",clock.sleep),self.assertRaises(RuntimeError):
            run.wait_terminal_ready(terminal,self.config)
        terminal.command.assert_not_called()
        self.assertGreaterEqual(clock.now,14)

    def test_all_16_recovered_and_configured_before_any_sleep(self):
        lock=threading.Lock();restored=set();configured=set();slept=set()
        devices={f"FAKE_{i}":Mock(port=f"FAKE_{i}",last_sleep_started=None) for i in range(16)}
        def ready(terminal,*args):
            time.sleep(.001)
            with lock:restored.add(terminal.port)
        def configure(terminal,*args):
            with lock:
                self.assertEqual(len(restored),16)
                configured.add(terminal.port)
        def sleep(terminal,*args):
            with lock:
                self.assertEqual(len(configured),16)
                slept.add(terminal.port)
            return time.monotonic()
        def send(case):self.assertEqual(len(slept),16);return time.monotonic()
        tx=Mock();tx.send.side_effect=send
        for terminal in devices.values():terminal.awake.return_value=True
        api=SimpleNamespace(wait_terminal_ready=ready,configure_terminal=configure,enter_sleep=sleep,check_cancel=Mock())
        rows=Receivers(devices,Mock(),api).attempt(tx,{**self.config,"duration_ms":1},self.case)
        self.assertTrue(all(row["status"]=="PASS" for row in rows))

    def test_enter_failure_recovers_even_without_successful_sleep_return(self):
        device=Mock(last_sleep_started=None,recovery_not_before=0.0)
        tx=Mock();calls=[]
        def ready(terminal,*args):calls.append("recovery")
        def enter(terminal,*args):
            terminal.last_sleep_started=time.monotonic()
            terminal.recovery_not_before=terminal.last_sleep_started+6
            raise RuntimeError("ENTER timeout")
        api=SimpleNamespace(wait_terminal_ready=ready,configure_terminal=Mock(),enter_sleep=enter,check_cancel=Mock())
        row=Receivers({"FAKE":device},Mock(),api).attempt(tx,self.config,self.case)[0]
        tx.send.assert_not_called()
        self.assertEqual(calls,["recovery","recovery"])
        self.assertEqual(row["error_phase"],"enter_sleep")
        self.assertIsNotNone(row["sleep_started"])

    def test_insufficient_margin_skips_radio_and_recovers(self):
        device=Mock(last_sleep_started=None)
        tx=Mock();recovery=Mock()
        api=SimpleNamespace(wait_terminal_ready=recovery,configure_terminal=Mock(),check_cancel=Mock(),
                            enter_sleep=lambda *args:time.monotonic()-4)
        row=Receivers({"FAKE":device},Mock(),api).attempt(tx,self.config,self.case)[0]
        tx.send.assert_not_called()
        self.assertEqual(row["status"],"ERROR")
        self.assertEqual(row["error_phase"],"radio_margin")
        self.assertEqual(recovery.call_count,2)

    def test_cancel_interrupts_timer_wait(self):
        clock=Clock();terminal=Mock(recovery_not_before=6.0)
        with patch.object(run.time,"monotonic",lambda:clock.now),patch.object(run.time,"sleep",clock.sleep), \
                patch.object(run,"check_cancel",side_effect=KeyboardInterrupt),self.assertRaises(KeyboardInterrupt):
            run.wait_terminal_ready(terminal,self.config)
        terminal.awake.assert_not_called()

    def test_single_terminal_timeout_recovers_before_next_attempt(self):
        terminal=Mock();tx=Mock();events=[]
        def attempt(*args):
            events.append("attempt")
            if events.count("attempt")==1:raise RuntimeError("ENTER timeout")
            return {**self.case,"status":"PASS","query_latency_s":.3}
        with patch.object(run,"wait_terminal_ready",side_effect=lambda *args:events.append("ready")), \
                patch.object(run,"run_attempt",side_effect=attempt):
            row=run.run_case(tx,terminal,self.config,{k:v for k,v in self.case.items() if k!="attempt"})
        self.assertEqual(events,["ready","attempt","ready","ready","attempt"])
        self.assertEqual(row["attempt_count"],2)
        self.assertEqual(row["status"],"PASS")
        self.assertTrue(row["passed_with_errors"])
        self.assertEqual(row["error_attempts"],1)
        self.assertEqual(row["attempts"][0]["status"],"ERROR")

    def test_single_terminal_error_then_timeouts_remains_error(self):
        attempts=[RuntimeError("ENTER timeout"),
                  {**self.case,"status":"WAKE_TIMEOUT","query_latency_s":None},
                  {**self.case,"status":"WAKE_TIMEOUT","query_latency_s":None}]
        with patch.object(run,"wait_terminal_ready"),patch.object(run,"run_attempt",side_effect=attempts):
            row=run.run_case(Mock(),Mock(),self.config,{k:v for k,v in self.case.items() if k!="attempt"})
        self.assertEqual(row["status"],"ERROR")
        self.assertEqual(row["error_attempts"],1)
        self.assertFalse(row["passed_with_errors"])


if __name__=="__main__":unittest.main()
