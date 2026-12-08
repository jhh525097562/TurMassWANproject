"""Parallel receiver orchestration; one gateway transmission per attempt."""
from concurrent.futures import ThreadPoolExecutor
import time
from collections import Counter


def result_text(row):
    text = row.get("status_text", row["status"])
    if row.get("error_attempts"):
        names = {"timer_recovery":"恢复", "awake_configuration":"配置", "enter_sleep":"休眠",
                 "radio_margin":"窗口", "observation":"观测", "transmitter_stop":"停发"}
        phases = "/".join(names.get(p, p) for p in row.get("error_phases", []))
        text += f" [异常{row['error_attempts']}次" + (f":{phases}" if phases else "") + "]"
    return text


def result_metadata(status, error_attempts, error_phases=()):
    """Keep the final verdict separate from errors seen during retries."""
    phases = sorted(set(error_phases))
    passed_with_errors = status == "PASS" and error_attempts > 0
    text = status
    if passed_with_errors:
        preparation = {"awake_configuration", "enter_sleep", "radio_margin", "preparation"}
        text = ("通过（曾有流程异常）" if any(p not in preparation for p in phases)
                else "通过（曾有准备异常）")
    return {"status": status, "status_text": text, "has_error": error_attempts > 0,
            "passed_with_errors": passed_with_errors, "error_attempts": error_attempts,
            "error_phases": phases}


def summarize_attempts(history, false_test=False):
    """A confirmed wake wins for positive tests; false-wake evidence never clears."""
    if false_test and any(r.get("wireless_awake", False) or r["status"] == "FALSE_WAKE"
                          for r in history):
        status = "FALSE_WAKE"
    elif not false_test and any(r["status"] == "PASS" for r in history):
        status = "PASS"
    elif any(r["status"] == "ERROR" for r in history):
        status = "ERROR"
    else:
        status = "PASS" if false_test else "WAKE_TIMEOUT"
    errors = [r for r in history if r["status"] == "ERROR"]
    return result_metadata(status, len(errors), (r.get("error_phase", "unspecified") for r in errors))


class PortJournal:
    def __init__(self, journal, port):
        self.journal, self.port = journal, port

    def emit(self, kind, **fields):
        return self.journal.emit(kind, port=self.port, **fields)


def expected_wakeup(sender_id, receiver_id):
    """Group-head ID broadcasts to its own 32-ID group; other IDs are unicast."""
    return sender_id == receiver_id or (sender_id % 32 == 0 and sender_id // 32 == receiver_id // 32)


def receiver_config(config, case):
    receiver = dict(config)
    target = dict(case)
    if config.get("test_type") == "group_wakeup":
        target["id"] = case["group_receiver_id"]
    if config.get("test_type", "matching") == "false_wakeup":
        target["id"] = (case["id"] + config.get("receiver_id_offset", 1)) % 256
        target["mode"] = config.get("receiver_mode", 0) or case["mode"]
        receiver["frequency_hz"] = config.get("receiver_frequency_hz", 0) or config["frequency_hz"]
        if (case["id"] % 32 == 0 and target["mode"] == case["mode"] and
                receiver["frequency_hz"] == config["frequency_hz"] and
                expected_wakeup(case["id"],target["id"])):
            # Do not mistake legitimate group broadcast for false wakeup.
            target["id"] = (((case["id"] // 32 + 1) % 8) * 32) + target["id"] % 32
    return receiver, target


def parallel(items, operation):
    with ThreadPoolExecutor(max_workers=max(1, len(items))) as pool:
        futures = [pool.submit(operation, item) for item in items]
        return [future.result() for future in futures]


class Receivers:
    def __init__(self, devices, journal, api):
        self.devices, self.journal, self.api = devices, journal, api

    def close(self):
        errors = []
        for port, device in self.devices.items():
            try:
                device.close()
            except Exception as exc:
                errors.append(f"{port}: {exc}")
        if errors:
            raise RuntimeError("; ".join(errors))

    def attempt(self, tx, config, case):
        api = self.api
        receiver, target = receiver_config(config, case)
        self.journal.emit("receiver_configuration",**case,receiver_id=target["id"],
                          receiver_mode=target["mode"],receiver_frequency_hz=receiver["frequency_hz"])
        prepared = [{"port":port,"test_type":config.get("test_type","matching"),
                     "receiver_id":target["id"],"receiver_mode":target["mode"],
                     "receiver_frequency_hz":receiver["frequency_hz"],"gateway_id":case["id"],
                     "group_start_id":case["id"]//32*32,
                     "expected_awake":target["mode"]==case["mode"] and
                         receiver["frequency_hz"]==config["frequency_hz"] and
                         expected_wakeup(case["id"],target["id"])} for port in self.devices]
        # Hard phase barriers: no configuration before all recovery checks finish;
        # no terminal goes to sleep while another is still being configured.
        def stage(name, operation):
            self.journal.emit("receiver_stage",**case,stage=name)
            def apply(row):
                if row.get("status")=="ERROR":return row
                terminal=self.devices[row["port"]]
                try:
                    operation(terminal,row)
                except Exception as exc:
                    row.update(status="ERROR",error=str(exc),error_phase=name)
                return row
            parallel(prepared,apply)
        stage("timer_recovery",lambda terminal,row:api.wait_terminal_ready(terminal,receiver))
        stage("awake_configuration",lambda terminal,row:api.configure_terminal(terminal,receiver,target))
        def sleep(terminal,row):
            try:
                row["sleep_started"]=api.enter_sleep(terminal,receiver,target)
                row["deadline"]=row["sleep_started"]+(config["timer_wakeup_ms"]-config["timer_guard_ms"])/1000
            finally:
                # A missing ENTERSLEEP ACK must not lose the recovery anchor.
                if terminal.last_sleep_started is not None:
                    row.setdefault("sleep_started",terminal.last_sleep_started)
        stage("enter_sleep",sleep)
        valid = [row for row in prepared if row.get("status") != "ERROR"]
        started = None
        # Every valid receiver must still have an observation window before RF.
        if valid:
            api.check_cancel()
            if min(row["deadline"] for row in valid) - time.monotonic() < config.get("min_radio_window_ms",2000)/1000:
                for row in valid:
                    row.update(status="ERROR", error="剩余无线窗口低于保留裕量，未发射；先等待定时恢复后重试",error_phase="radio_margin")
                valid = []
        if valid:
            started = tx.send(case)
            send_end = started + config["duration_ms"] / 1000
            def observe(row):
                terminal = self.devices[row["port"]]
                cutoff = min(row["deadline"], send_end + config["wake_grace"])
                latency = None
                try:
                    if row["deadline"]-started < config.get("min_radio_window_ms",2000)/1000:
                        row.update(status="ERROR",error="SSH启动后剩余无线窗口低于裕量，本次不可判定，请增加定时周期",error_phase="radio_margin")
                        return row
                    while time.monotonic() < cutoff:
                        api.check_cancel()
                        response = terminal.awake(min(config["serial_timeout"], max(.01, cutoff-time.monotonic())))
                        observed = time.monotonic()
                        if response and observed < cutoff:
                            latency = observed - started
                            break
                        time.sleep(min(config["poll_interval"], max(0, cutoff-time.monotonic())))
                    if latency is not None:
                        terminal.recovery_not_before=0.0
                    false_test = config.get("test_type") == "false_wakeup"
                    row.update(wireless_awake=latency is not None, query_latency_s=latency,
                               status=("FALSE_WAKE" if latency is not None else "PASS") if false_test else
                                      ("PASS" if latency is not None else "WAKE_TIMEOUT"))
                except Exception as exc:
                    row.update(status="ERROR", error=str(exc),error_phase="observation")
                return row
            # Coordinator alone controls SSH. Receiver workers never stop shared TX.
            with ThreadPoolExecutor(max_workers=len(valid)) as pool:
                futures = [pool.submit(observe, row) for row in valid]
                while not all(f.done() for f in futures):
                    api.check_cancel()
                    time.sleep(.01)
                for future in futures:
                    future.result()
            if config.get("test_type") == "false_wakeup" or any(row["status"] != "PASS" for row in valid):
                if time.monotonic() < send_end:
                    tx.stop_signal()
                else:
                    tx.finish_signal()
            else:
                while time.monotonic() < send_end:
                    api.check_cancel()
                    time.sleep(min(.1, send_end-time.monotonic()))
                tx.finish_signal()
        # Persist detection before waiting for timer recovery, independently per port.
        for row in prepared:
            self.journal.emit("terminal_observation", **{**case, **row})
        def recover(row):
            if "sleep_started" in row:
                try:
                    api.wait_terminal_ready(self.devices[row["port"]], receiver,
                        max(row["sleep_started"] + config["timer_wakeup_ms"] / 1000,
                            time.monotonic()) + config["recovery_timeout"])
                except Exception as exc:
                    row.update(status="ERROR", error=str(exc),error_phase="timer_recovery")
            return row
        rows = parallel(prepared, recover)
        for row in rows:
            self.journal.emit("terminal_attempt_result", **{**case, **row})
        counts = Counter(r["status"] for r in rows)
        errors = [r["port"] for r in rows if r["status"] == "ERROR"]
        print(f"{case['case']} attempt={case['attempt']}: "
              + " ".join(f"{s}={n}" for s, n in counts.items())
              + (f"；异常端口={','.join(errors)}" if errors else ""), flush=True)
        return rows

    def run_case(self, tx, config, case):
        attempts = []
        false_test = config.get("test_type") == "false_wakeup"
        for number in range(1, 4):
            self.api.check_cancel()
            rows = self.attempt(tx, config, {**case, "attempt": number})
            attempt = {**case, "attempt": number, "terminals": rows,
                       "all_terminals_passed":all(r["status"]=="PASS" for r in rows)}
            attempts.append(attempt)
            self.journal.emit("attempt_result", **attempt)
            if not false_test and all(any(r["port"] == port and r["status"] == "PASS"
                                         for a in attempts for r in a["terminals"])
                                      for port in self.devices):
                break
        results = []
        for port in self.devices:
            history = [r for a in attempts for r in a["terminals"] if r["port"] == port]
            false_wakes = sum(r.get("wireless_awake", False) for r in history) if false_test else 0
            results.append({"port": port, **summarize_attempts(history, false_test),
                            "attempt_count": len(history),
                            "false_wake_count": false_wakes, "observed_attempts": sum("wireless_awake" in r for r in history),
                            "wireless_wake_count":sum(r.get("wireless_awake",False) for r in history),
                            "receiver_id": history[-1]["receiver_id"], "receiver_mode": history[-1]["receiver_mode"],
                            "gateway_id":case["id"],"group_start_id":case["id"] // 32 * 32,
                            "receiver_frequency_hz": history[-1]["receiver_frequency_hz"]})
            result = results[-1]
            if result["status"] != "PASS" or result["has_error"]:
                print(f"{case['case']} {port} 最终: {result_text(result)}", flush=True)
        clean = [r["port"] for r in results if r["status"] == "PASS" and not r["has_error"]]
        if clean:
            print(f"{case['case']} 正常通过{len(clean)}台: {','.join(clean)}", flush=True)
        statuses = [r["status"] for r in results]
        status = next((s for s in ("FALSE_WAKE", "ERROR", "WAKE_TIMEOUT") if s in statuses), "PASS")
        metadata = result_metadata(status, sum(r["error_attempts"] for r in results),
                                   (p for r in results for p in r["error_phases"]))
        return {**case, **metadata, "test_type": config.get("test_type", "matching"),
                "attempt_count": len(attempts), "timer_wakeup_ms": config["timer_wakeup_ms"],
                "same_attempt_all_pass":any(a["all_terminals_passed"] for a in attempts),
                "terminals": results, "attempts": attempts}
