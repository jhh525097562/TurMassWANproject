import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock,patch

sys.path.insert(0,str(Path(__file__).resolve().parent))
import run
import gui
from multi_terminal import Receivers,expected_wakeup,receiver_config


class GroupWakeupTests(unittest.TestCase):
    def setUp(self):
        self.config=json.loads(Path(__file__).with_name("config.example.json").read_text())
        self.config.update(modes=[3],ids=[32],test_type="group_wakeup")

    def test_all_256_sender_ids_by_all_256_receivers(self):
        for sender in range(256):
            actual=[receiver for receiver in range(256) if expected_wakeup(sender,receiver)]
            self.assertEqual(actual,list(range(sender,sender+32)) if sender%32==0 else [sender])

    def test_false_default_never_uses_expected_group_member(self):
        config={**self.config,"test_type":"false_wakeup","ids":list(range(256))}
        run.validate(config)
        for sender in range(256):
            receiver,target=receiver_config(config,{"mode":3,"id":sender})
            self.assertFalse(expected_wakeup(sender,target["id"]))
        self.assertEqual(receiver_config(config,{"mode":3,"id":0})[1]["id"],33)
        self.assertEqual(receiver_config(config,{"mode":3,"id":224})[1]["id"],1)

    def test_false_different_mode_or_frequency_can_remain_inside_group(self):
        config={**self.config,"test_type":"false_wakeup","receiver_mode":2}
        self.assertEqual(receiver_config(config,{"mode":3,"id":32})[1]["id"],33)
        run.validate(config)
        config.update(receiver_mode=0,receiver_frequency_hz=500000000)
        self.assertEqual(receiver_config(config,{"mode":3,"id":32})[1]["id"],33)
        run.validate(config)

    def test_eight_groups_cover_every_receiver_exactly_once(self):
        config={**self.config,"ids":list(range(0,256,32))}
        run.validate(config)
        plan=list(run.cases(config))
        self.assertEqual(len(plan),256)
        self.assertEqual(len({c["case"] for c in plan}),256)
        self.assertEqual(sorted(c["group_receiver_id"] for c in plan),list(range(256)))
        for group in range(0,256,32):
            rows=[c for c in plan if c["id"]==group]
            self.assertEqual([c["group_receiver_id"] for c in rows],list(range(group,group+32)))
            for c in rows:
                receiver,target=receiver_config(config,c)
                self.assertEqual(target["id"],c["group_receiver_id"])
                self.assertEqual(c["id"],group)
                self.assertTrue(expected_wakeup(c["id"],target["id"]))

    def test_repeats_and_modes_produce_unique_cases(self):
        config={**self.config,"ids":[0,224],"modes":[1,2,3],"repeats":2}
        plan=list(run.cases(config))
        self.assertEqual(len(plan),384)
        self.assertEqual(len({c["case"] for c in plan}),384)
        with self.assertRaises(ValueError):run.validate({**config,"ids":[31]})

    def test_group_pass_is_expected_wake_not_false_wake(self):
        group_case=list(run.cases(self.config))[15]  # Gateway32, receiver47.
        api=SimpleNamespace(check_cancel=Mock())
        receivers=Receivers({"FAKE_A":Mock(),"FAKE_B":Mock()},Mock(),api)
        def attempt(tx,cfg,case):
            return [{"port":p,"status":"PASS","wireless_awake":True,
                     "receiver_id":47,"receiver_mode":3,"receiver_frequency_hz":492300000}
                    for p in receivers.devices]
        with patch.object(receivers,"attempt",side_effect=attempt) as action:
            row=receivers.run_case(Mock(),self.config,group_case)
        action.assert_called_once()
        self.assertEqual(row["id"],32)
        self.assertEqual(row["group_receiver_id"],47)
        self.assertEqual(row["status"],"PASS")
        self.assertTrue(all(r["false_wake_count"]==0 for r in row["terminals"]))

    def test_group_cli_exports_both_ids_and_group_summary(self):
        config={**self.config,"serial_port":"COM_FAKE","multi_terminal":False}
        device,tx=Mock(),Mock()
        def run_case(transmitter,receiver,cfg,case):
            self.assertIsInstance(receiver,Receivers)  # Also works with one terminal.
            return {**case,"status":"PASS","attempt_count":1,"test_type":"group_wakeup",
                    "terminals":[{"port":"COM_FAKE","status":"PASS","attempt_count":1,
                                  "receiver_id":case["group_receiver_id"],"gateway_id":case["id"],
                                  "group_start_id":32,"observed_attempts":1,"wireless_wake_count":1}]}
        with tempfile.TemporaryDirectory() as directory:
            path=Path(directory)/"config.json";path.write_text(json.dumps(config))
            output=Path(directory)/"result";output.mkdir()
            snapshot={**config,"local_bin":str((path.parent/config["local_bin"]).resolve())}
            (output/"config.json").write_text(json.dumps(snapshot))
            with patch.object(run,"connect",return_value=(Mock(),"/remote")), \
                    patch.object(run,"WakeTerminal",return_value=device), \
                    patch.object(run,"Transmitter",return_value=tx), \
                    patch.object(run,"run_case",side_effect=run_case) as cases,patch.object(run,"download_logs"):
                self.assertEqual(run.main(["--config",str(path),"--resume",str(output)]),0)
            self.assertEqual(cases.call_count,32)
            tx.start.assert_called_once();tx.stop.assert_called_once()
            summary=json.loads((output/"summary.json").read_text())
            stats=summary["per_group"]["m3_group32"]["COM_FAKE"]
            self.assertEqual(stats["PASS"],32)
            self.assertEqual(stats["receiver_ids"],list(range(32,64)))
            import csv
            with (output/"results.csv").open(encoding="utf-8-sig") as file:rows=list(csv.DictReader(file))
            self.assertEqual({r["id"] for r in rows},{"32"})
            self.assertEqual([int(r["group_receiver_id"]) for r in rows],list(range(32,64)))

    def test_gui_group_selection_fills_group_heads(self):
        app=object.__new__(gui.App)
        ids=Mock();ids.get.return_value="0-255"
        app.fields={"ids":ids};app.status=Mock();app.test_type=Mock()
        app.test_type.get.return_value="组内全部唤醒"
        app.change_test_type()
        ids.set.assert_called_once_with("0,32,64,96,128,160,192,224")

    def test_attempt_configures_receiver47_but_transmits_group32(self):
        import time
        cfg={**self.config,"duration_ms":1}
        case=list(run.cases(cfg))[15]
        api=SimpleNamespace(check_cancel=Mock(),wait_terminal_ready=Mock(),
                            configure_terminal=Mock(),enter_sleep=Mock(side_effect=lambda *args:time.monotonic()))
        device=Mock(last_sleep_started=None);device.awake.return_value=True
        tx=Mock();tx.send.side_effect=lambda case:time.monotonic()
        rows=Receivers({"FAKE_A":device},Mock(),api).attempt(tx,cfg,{**case,"attempt":1})
        self.assertEqual(api.enter_sleep.call_args.args[2]["id"],47)
        self.assertEqual(tx.send.call_args.args[0]["id"],32)
        self.assertTrue(rows[0]["expected_awake"])
        self.assertEqual(rows[0]["status"],"PASS")


if __name__=="__main__":unittest.main()
