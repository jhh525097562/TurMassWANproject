import contextlib
import csv
import io
import json
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parent))
import gui
import run
from multi_terminal import Receivers, receiver_config, expected_wakeup


class MixedTests(unittest.TestCase):
    def setUp(self):
        self.config=json.loads(Path(__file__).with_name("config.example.json").read_text())
        self.config.update(test_type="mixed", modes=[3], ids=[31,32], serial_port="COM_FAKE_A")

    def test_plan_order_group_expansion_and_unique_ids(self):
        run.validate(self.config)
        plan=list(run.cases(self.config))
        self.assertEqual(len(plan),68)
        self.assertEqual(len({r["case"] for r in plan}),68)
        self.assertEqual([r["test_type"] for r in plan[:4]],["matching"]*2+["false_wakeup"]*2)
        self.assertEqual([r["group_receiver_id"] for r in plan[4:]],list(range(64)))
        self.assertEqual(self.config["ids"],[31,32])

    def test_full_sweep_is_2304_cases(self):
        cfg={**self.config,"modes":[1,2,3],"ids":list(range(256))}
        plan=list(run.cases(cfg));self.assertEqual(len(plan),2304)
        self.assertEqual([sum(r["test_type"]==k for r in plan) for k in run.TEST_LABELS],[768]*3)

    def test_mixed_false_config_validated_before_hardware(self):
        with self.assertRaises(ValueError):run.validate({**self.config,"receiver_id_offset":0})

    def test_gui_select_mixed_keeps_ids(self):
        app=gui.App.__new__(gui.App);app.status=Mock();app.test_type=Mock()
        app.test_type.get.return_value="混合测试";ids=Mock();ids.get.return_value="31,32"
        app.fields={"ids":ids};app.change_test_type()
        ids.set.assert_not_called()
        self.assertEqual(gui.TEST_TYPES["混合测试"],"mixed")
        self.assertIn("同配置→误唤醒→组内全唤醒",app.status.set.call_args.args[0])

    def campaign(self, stop=False):
        temp=tempfile.TemporaryDirectory();self.addCleanup(temp.cleanup)
        root=Path(temp.name);cfg={**self.config,"ids":[0]}
        cfg["local_bin"]=str(root/"fakeELF")
        output=root/"mixed";output.mkdir();path=output/"config.json"
        path.write_text(json.dumps(cfg),encoding="utf-8")
        visits=[];tx=Mock();halt=[stop]
        def one(transmitter,terminal,config,case):
            self.assertIsInstance(terminal,Receivers)
            kind=config["test_type"];visits.append(kind)
            if halt[0] and kind=="false_wakeup":raise KeyboardInterrupt("simulated stop")
            rx,target=receiver_config(config,case)
            self.assertEqual(expected_wakeup(case["id"],target["id"]),kind!="false_wakeup")
            # A negative outcome must not prevent the next stage.
            status="FALSE_WAKE" if kind=="false_wakeup" else "PASS"
            return {**case,"test_type":kind,"status":status,"attempt_count":3 if kind=="false_wakeup" else 1,
                    "terminals":[{"port":"COM_FAKE_A","status":status,"attempt_count":3 if kind=="false_wakeup" else 1,
                                  "receiver_id":target["id"],"receiver_mode":target["mode"],
                                  "receiver_frequency_hz":rx["frequency_hz"],"gateway_id":case["id"],
                                  "observed_attempts":3 if kind=="false_wakeup" else 1,
                                  "false_wake_count":1 if kind=="false_wakeup" else 0}]}
        def execute():
            with patch.object(run,"connect",return_value=(Mock(),"/remote")), \
                    patch.object(run,"WakeTerminal",return_value=Mock()), \
                    patch.object(run,"Transmitter",return_value=tx), \
                    patch.object(run,"run_case",side_effect=one),patch.object(run,"download_logs"), \
                    contextlib.redirect_stdout(io.StringIO()),contextlib.redirect_stderr(io.StringIO()):
                return run.main(["--config",str(path),"--resume",str(output)])
        execute.halt=halt
        return output,visits,tx,execute

    def test_cli_three_real_stages_separate_exports_and_resume(self):
        output,visits,tx,execute=self.campaign()
        self.assertEqual(execute(),1)
        self.assertEqual(visits,["matching","false_wakeup"]+["group_wakeup"]*32)
        self.assertEqual(tx.start.call_count,3);self.assertEqual(tx.stop.call_count,3)
        summary=json.loads((output/"summary.json").read_text())
        self.assertEqual(summary["planned"],34);self.assertEqual(summary["recorded"],34)
        self.assertFalse(summary["stopped"])
        for i,kind in enumerate(run.TEST_LABELS,1):
            self.assertTrue(summary["stages"][kind]["completed"])
            folder=output/f"{i:02d}_{kind}"
            with (folder/"terminal_results.csv").open(encoding="utf-8-sig",newline="") as f:
                rows=list(csv.DictReader(f))
            self.assertTrue(all(r["test_type"]==kind for r in rows))
            self.assertEqual(len(rows),32 if kind=="group_wakeup" else 1)
        visits.clear()
        self.assertEqual(execute(),1);self.assertEqual(visits,[])

    def test_interrupted_phase_resumes_without_repeating_completed_stage(self):
        output,visits,tx,execute=self.campaign(stop=True)
        self.assertEqual(execute(),2)
        summary=json.loads((output/"summary.json").read_text())
        self.assertTrue(summary["stopped"])
        self.assertTrue(summary["stages"]["matching"]["completed"])
        self.assertFalse(summary["stages"]["false_wakeup"]["completed"])
        self.assertFalse((output/"03_group_wakeup").exists())
        visits.clear();self.assertEqual(execute(),2)
        self.assertEqual(visits,["false_wakeup"])
        visits.clear();execute.halt[0]=False
        self.assertEqual(execute(),1)
        self.assertEqual(visits,["false_wakeup"]+["group_wakeup"]*32)

    def test_stop_between_stages_preserves_resume(self):
        cfg={**self.config,"ids":[0]}
        with tempfile.TemporaryDirectory() as directory:
            root=Path(directory);stop=root/"stop";output=root/"run"
            args=Mock(resume=None,stop_file=stop)
            def child(command):
                folder=Path(command[command.index("--resume")+1])
                (folder/"summary.json").write_text(json.dumps({"recorded":1,"planned":1}))
                stop.touch();return 0
            with patch.object(run,"main",side_effect=child) as action,contextlib.redirect_stdout(io.StringIO()),contextlib.redirect_stderr(io.StringIO()):
                args.resume=output;output.mkdir();(output/"config.json").write_text(json.dumps(cfg))
                self.assertEqual(run.run_mixed(cfg,args),2)
            self.assertEqual(action.call_count,1)
            self.assertTrue(json.loads((output/"summary.json").read_text())["stages"]["matching"]["completed"])


if __name__=="__main__":unittest.main()
