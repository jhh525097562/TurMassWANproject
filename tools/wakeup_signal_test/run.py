"""SSH transmitter + TK8620 serial wakeup campaign. No hardware access on import."""
from __future__ import annotations

import argparse
import csv
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import sys
import threading
import time
import uuid
from types import SimpleNamespace
from datetime import datetime

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from bcn_frequency_test.serial_device import Journal, Terminal
from multi_terminal import Receivers, PortJournal, summarize_attempts, result_metadata, result_text

STOP_FILE = None
TEST_LABELS = {"matching":"同配置唤醒", "false_wakeup":"误唤醒", "group_wakeup":"组内全唤醒"}


def mixed_configs(config):
    """Keep user-selected IDs for unicast tests; expand their groups only for broadcast."""
    for kind in TEST_LABELS:
        child = {**config, "test_type":kind}
        if kind == "group_wakeup":
            child["ids"] = sorted({wid // 32 * 32 for wid in config["ids"]})
        yield kind, child


def check_cancel():
    if STOP_FILE is not None and STOP_FILE.exists():
        raise KeyboardInterrupt("用户点击停止")


class WakeTerminal(Terminal):
    # Set before ENTERSLEEP is written, including when its ACK later times out.
    last_sleep_started = None
    recovery_not_before = 0.0

    def awake(self, timeout):
        """Require both a FREQ payload and command completion after this query."""
        self.check()
        with self.condition:
            cursor = self.sequence
        self.journal.emit("command", text="AT+FREQ?")
        self.device.write(b"AT+FREQ?\r\n")
        self.device.flush()
        try:
            lines = self.wait(cursor, lambda line: line.strip() == "AT_OK" or
                              "ERROR" in line, timeout)
        except TimeoutError:
            return False
        return any(re.fullmatch(r"\+FREQ:\s*\d+(?:\s*,\s*\d+)*\s*", line.strip())
                   for line in lines) and lines[-1].strip() == "AT_OK"


def validate(config):
    for key in ("host", "serial_port", "local_bin"):
        if not isinstance(config.get(key), str) or not config[key]:
            raise ValueError(f"需要配置 {key}")
    for key in ("username", "password_env"):
        if not isinstance(config.get(key), str) or not config[key]:
            raise ValueError(f"需要配置 {key}")
    for key, low, high in (("frequency_hz", 1, 0xffffffff), ("duration_ms", 1, 0xffffff),
                           ("receiver_duration_ms", 1, 0xffffff), ("repeats", 1, 10000),
                           ("baudrate", 1, 4000000), ("rate_mode", 5, 18),
                           ("tx_gain", 0, 255), ("ssh_port", 1, 65535),
                           ("wakeup_cfg_first", 0, 0xffffffff)):
        value = config.get(key)
        if type(value) is not int or not low <= value <= high:
            raise ValueError(f"{key} 必须为 {low}~{high} 的整数")
    if config["rate_mode"] not in (5, 6, 7, 8, 9, 10, 11, 18):
        raise ValueError("不支持的 rate_mode")
    for key, low, high in (("modes", 1, 3), ("ids", 0, 255)):
        values = config.get(key)
        if not isinstance(values, list) or not values or any(
                type(v) is not int or not low <= v <= high for v in values):
            raise ValueError(f"{key} 必须为 {low}~{high} 的非空整数列表")
        if len(set(values)) != len(values):
            raise ValueError(f"{key} 不允许重复，重复测量请使用 repeats")
    for key in ("serial_timeout", "poll_interval", "sleep_settle", "wake_grace",
                "startup_timeout", "stop_timeout"):
        if type(config.get(key)) not in (int, float) or not 0 < config[key] <= 300:
            raise ValueError(f"{key} 必须大于0且不超过300秒")
    if type(config.get("timer_wakeup_ms")) is not int or not 1000 <= config["timer_wakeup_ms"] <= 0xffffff:
        raise ValueError("timer_wakeup_ms 必须为1000～16777215毫秒；旧配置请补充定时唤醒周期")
    if type(config.get("timer_guard_ms")) is not int or not 0 <= config["timer_guard_ms"] < config["timer_wakeup_ms"]:
        raise ValueError("timer_guard_ms 必须非负且小于定时唤醒周期")
    if type(config.get("recovery_timeout")) not in (int, float) or not 0 < config["recovery_timeout"] <= 300:
        raise ValueError("recovery_timeout 必须大于0且不超过300秒")
    for key, default in (("recovery_margin_ms",1000),("ready_guard_ms",500),
                         ("sleep_ack_timeout_ms",500),("min_radio_window_ms",2000)):
        value=config.get(key,default)
        if type(value) is not int or not 1 <= value <= 60000:
            raise ValueError(f"{key} 必须为1～60000毫秒")
    window = (config["timer_wakeup_ms"] - config["timer_guard_ms"]) / 1000
    if window <= config["sleep_settle"] + 2 * min(.2, config["serial_timeout"]) + .5:
        raise ValueError("定时唤醒周期过短，无法完成休眠确认和无线测试；请增大周期或减少等待/保护时间")
    if window <= (config.get("sleep_ack_timeout_ms",500)+config.get("min_radio_window_ms",2000))/1000 + config["sleep_settle"] + 2*min(.2,config["serial_timeout"]):
        raise ValueError("定时唤醒周期不足以保留最小无线窗口；请增加定时周期")
    if type(config.get("multi_terminal", False)) is not bool:
        raise ValueError("multi_terminal 必须为布尔值")
    if config.get("test_type", "matching") not in (*TEST_LABELS, "mixed"):
        raise ValueError("test_type 需要为matching、false_wakeup、group_wakeup或mixed")
    if config.get("test_type") == "mixed":
        for _, child in mixed_configs(config):
            validate(child)
    if config.get("test_type") == "group_wakeup" and any(i % 32 != 0 for i in config["ids"]):
        raise ValueError("组内全部唤醒模式的ID必须是组首：0,32,64,96,128,160,192,224")
    for key, maximum in (("receiver_id_offset",255),("receiver_mode",3),("receiver_frequency_hz",0xffffffff)):
        value = config.get(key, 1 if key == "receiver_id_offset" else 0)
        if type(value) is not int or not 0 <= value <= maximum:
            raise ValueError(f"{key} 需要为0～{maximum}整数")
    if config.get("test_type") == "false_wakeup":
        from multi_terminal import receiver_config, expected_wakeup
        for case in cases(config):
            receiver, target = receiver_config(config, case)
            if (target["mode"] == case["mode"] and receiver["frequency_hz"] == config["frequency_hz"]
                    and expected_wakeup(case["id"],target["id"])):
                raise ValueError("误唤醒终端不能属于网关预期唤醒范围，包括组首ID的整组广播")


def cases(config):
    if config.get("test_type") == "mixed":
        for kind, child in mixed_configs(config):
            for row in cases(child):
                yield {**row, "test_type":kind, "case":kind + "__" + row["case"]}
        return
    for mode in config["modes"]:
        for wid in config["ids"]:
            receivers = range(wid,wid+32) if config.get("test_type") == "group_wakeup" else [None]
            for receiver_id in receivers:
                for repeat in range(1, config["repeats"] + 1):
                    row = {"case": f"m{mode}_id{wid}_r{repeat}", "mode": mode,
                           "id": wid, "repeat": repeat}
                    if receiver_id is not None:
                        row.update(case=f"m{mode}_group{wid}_rx{receiver_id}_r{repeat}",
                                   group_receiver_id=receiver_id,group_start_id=wid)
                    yield row


def interruptible_until(deadline):
    while time.monotonic() < deadline:
        check_cancel()
        time.sleep(min(.1,max(0,deadline-time.monotonic())))


def wait_terminal_ready(terminal, config, deadline=None):
    not_before=terminal.recovery_not_before
    now=time.monotonic()
    if deadline is None:
        deadline = max(now+config["timer_wakeup_ms"]/1000,not_before) + config["recovery_timeout"]
    else:
        deadline=max(deadline,not_before+config["recovery_timeout"])
    if now < not_before:
        terminal.journal.emit("timer_recovery_wait",not_before=not_before,wait_ms=(not_before-now)*1000)
        interruptible_until(not_before)
    successes=0
    stable_since=None
    while time.monotonic() < deadline:
        check_cancel()
        if terminal.awake(min(config["serial_timeout"], max(.01, deadline-time.monotonic()))):
            successes+=1
            if stable_since is None: stable_since=time.monotonic()
            if successes>=2 and time.monotonic()-stable_since >= config.get("ready_guard_ms",500)/1000:
                terminal.recovery_not_before=0.0
                terminal.journal.emit("terminal_ready",confirmations=successes,stable_ms=(time.monotonic()-stable_since)*1000)
                return
        else:
            successes=0
            stable_since=None
        time.sleep(min(config["poll_interval"], max(0, deadline-time.monotonic())))
    raise RuntimeError("定时唤醒等待结束后终端仍无有效AT响应，已保存并停止；请检查终端/串口/固件")


def configure_terminal(terminal, config, case):
    terminal.command("AT+WORKMODE=21")
    terminal.command(f"AT+WAKEUPCFG=8,{config['timer_wakeup_ms']};{config['wakeup_cfg_first']},{case['id']},"
                     f"{config['receiver_duration_ms']},{config['frequency_hz']},{case['mode']}")
    if not terminal.awake(config["serial_timeout"]):
        raise RuntimeError("休眠前 AT+FREQ? 无有效响应，不能开始测试")


def enter_sleep(terminal, config, case):
    # Anchor before sending ENTERSLEEP: conservatively include ACK latency.
    sleep_started = time.monotonic()
    terminal.last_sleep_started=sleep_started
    terminal.recovery_not_before=sleep_started+config["timer_wakeup_ms"]/1000+config.get("recovery_margin_ms",1000)/1000
    terminal.journal.emit("sleep_requested",sleep_started=sleep_started,
                          recovery_not_before=terminal.recovery_not_before)
    try:
        terminal.command("AT+ENTERSLEEP",timeout=config.get("sleep_ack_timeout_ms",500)/1000)
    except TimeoutError as exc:
        raise RuntimeError("ENTERSLEEP应答超时：本次不可判定，先等待定时唤醒及裕量，禁止立即重新配置") from exc
    time.sleep(config["sleep_settle"])
    # Two negative probes distinguish a continuously responsive terminal from sleep.
    for _ in range(2):
        if terminal.awake(min(.2, config["serial_timeout"])):
            raise RuntimeError("AT+ENTERSLEEP 后仍能查询，不能判为有效休眠测试")
    return sleep_started


def prepare_sleep(terminal, config, case):
    configure_terminal(terminal,config,case)
    return enter_sleep(terminal,config,case)


class Transmitter:
    def __init__(self, client, remote_dir, config, journal):
        self.client, self.remote_dir, self.config, self.journal = client, remote_dir, config, journal
        self.channel = None
        self.thread = None
        self.condition = threading.Condition()
        self.buffer = ""
        self.base = 0
        self.closed = False
        self.error = None
        self.transmitting = False

    def _read(self):
        import codecs
        decoder = codecs.getincrementaldecoder("utf-8")("replace")
        try:
            while True:
                data = self.channel.recv(16384)
                if not data:
                    break
                text = decoder.decode(data)
                self.journal.emit("ssh_output", text=text)
                with self.condition:
                    self.buffer += text
                    if len(self.buffer) > 1024 * 1024:
                        remove = len(self.buffer) - 1024 * 1024
                        self.base += remove
                        self.buffer = self.buffer[remove:]
                    self.condition.notify_all()
        except Exception as exc:
            self.error = exc
        finally:
            with self.condition:
                self.closed = True
                self.condition.notify_all()

    def mark(self):
        with self.condition:
            return self.base + len(self.buffer)

    def wait(self, marker, start, timeout):
        deadline = time.monotonic() + timeout
        with self.condition:
            while True:
                check_cancel()
                if start < self.base:
                    raise RuntimeError("SSH 等待窗口超出缓存，请检查日志")
                text = self.buffer[start - self.base:]
                if marker in text:
                    return text
                if self.error or self.closed:
                    raise RuntimeError("SSH 进程意外结束") from self.error
                remaining = deadline - time.monotonic()
                if remaining <= 0:
                    raise TimeoutError(f"SSH 等待 {marker!r} 超时")
                self.condition.wait(min(remaining, .2))

    def start(self):
        args = [self.remote_dir + "/Test8710RFTxTone", str(self.config["rate_mode"]),
                str(self.config["frequency_hz"]), str(self.config["tx_gain"])]
        command = "cd " + shlex.quote(self.remote_dir) + " && exec " + shlex.join(args)
        self.journal.emit("ssh_start", command=command)
        self.channel = self.client.get_transport().open_session(timeout=15)
        self.channel.get_pty()
        self.channel.exec_command(command)
        self.thread = threading.Thread(target=self._read, daemon=True)
        self.thread.start()
        self.wait("TK8710> ", 0, self.config["startup_timeout"])
        self.wait("WAKEUP_SESSION_V2:", 0, 1)

    def send(self, case):
        if self.transmitting:
            raise RuntimeError("上一项发射尚未停止")
        start = self.mark()
        self.channel.sendall(b"u\n")
        self.wait("Enter wakeup mode", start, 5)
        start = self.mark()
        self.completion_start = start
        self.transmitting = True
        self.channel.sendall(f"{case['mode']} {self.config['duration_ms']} {case['id']}\n".encode())
        started = time.monotonic()
        self.wait("WAKEUP_STARTED ", start, 10)
        self.journal.emit("tx_configured", **case)
        return started

    def _completion(self, require_done):
        if not self.transmitting:
            return
        text = self.wait("WAKEUP_FINISHED ", self.completion_start, self.config["stop_timeout"])
        offset = self.completion_start + text.index("WAKEUP_FINISHED ")
        text = self.wait("\n", offset, self.config["stop_timeout"])
        match = re.search(r"WAKEUP_FINISHED state=(\d+) result=(-?\d+) stopped=(\d+) elapsed_us=(\d+)", text)
        if not match or int(match[2]) != 0 or int(match[3]) != 1 or int(match[1]) not in (3, 4):
            raise RuntimeError(f"Driver唤醒停止失败: {text}")
        if require_done and int(match[1]) != 3:
            raise RuntimeError(f"Driver唤醒未正常完成: {text}")
        self.transmitting = False
        self.journal.emit("tx_stopped", state=int(match[1]), elapsed_us=int(match[4]))

    def finish_signal(self):
        """Driver stops on the first S0 at/after the deadline; never send p here."""
        self._completion(require_done=True)

    def stop_signal(self):
        if self.transmitting:
            self.channel.sendall(b"p\n")
            self._completion(require_done=False)

    def stop(self):
        if self.channel is None:
            return
        try:
            if not self.channel.exit_status_ready():
                self.channel.sendall(b"q\n")
                deadline = time.monotonic() + self.config["stop_timeout"]
                while not self.channel.exit_status_ready() and time.monotonic() < deadline:
                    time.sleep(.1)
            if not self.channel.exit_status_ready():
                raise RuntimeError("发射进程未正常退出，停止整个测试，请人工确认发射已停止")
            code = self.channel.recv_exit_status()
            if code != 0:
                raise RuntimeError(f"发射进程退出码 {code}")
            self.journal.emit("ssh_exit", code=code)
        finally:
            self.channel.close()
            if self.thread:
                self.thread.join(timeout=3)
            self.channel = None


def run_attempt(tx, terminal, config, case):
    sleep_started = prepare_sleep(terminal, config, case)
    timer_deadline = sleep_started + config["timer_wakeup_ms"] / 1000
    radio_deadline = timer_deadline - config["timer_guard_ms"] / 1000
    if radio_deadline-time.monotonic() < config.get("min_radio_window_ms",2000)/1000:
        raise RuntimeError("休眠确认后剩余无线窗口不足，未启动发射；先等待定时恢复，请增加定时周期")
    started = tx.send(case)
    if radio_deadline-started < config.get("min_radio_window_ms",2000)/1000:
        tx.stop_signal()
        raise RuntimeError("SSH发送后剩余无线窗口不足，本次不可判定，等待定时恢复")
    send_end = started + config["duration_ms"] / 1000
    deadline = min(radio_deadline, send_end + config["wake_grace"])
    latency = None
    while time.monotonic() < deadline:
        check_cancel()
        # A query that starts before but completes at/after the cutoff is NOT PASS.
        response = terminal.awake(min(config["serial_timeout"], max(.01, deadline-time.monotonic())))
        observed = time.monotonic()
        if response and observed < deadline:
            terminal.recovery_not_before=0.0  # Fresh response in radio window.
            latency = observed - started
            break
        if observed >= send_end:
            tx.finish_signal()
        time.sleep(min(config["poll_interval"], max(0, deadline-time.monotonic())))
    if latency is not None:
        while time.monotonic() < send_end:
            check_cancel()
            terminal.check()
            time.sleep(min(.2, send_end-time.monotonic()))
        tx.finish_signal()
    else:
        # Finish/abort TX before waiting for the timer or sending any next config.
        if time.monotonic() < send_end:
            tx.stop_signal()
        else:
            tx.finish_signal()
    wait_terminal_ready(terminal, config,
                        max(timer_deadline, time.monotonic()) + config["recovery_timeout"])
    return {**case, "status": "PASS" if latency is not None else "WAKE_TIMEOUT",
            "query_latency_s": latency, "timer_wakeup_ms": config["timer_wakeup_ms"],
            "reason": "response_before_timer_guard" if latency is not None else
                      "no_wireless_response_before_timer_guard",
            "sleep_started_monotonic": sleep_started, "radio_deadline_monotonic": radio_deadline}


def run_case(tx, terminal, config, case):
    if isinstance(terminal, Receivers):
        return terminal.run_case(tx, config, case)
    attempts = []
    for attempt in range(1, 4):
        wait_terminal_ready(terminal, config)
        print(f"{case['case']}: 尝试 {attempt}/3，定时唤醒 {config['timer_wakeup_ms']} ms", flush=True)
        tx.journal.emit("attempt_start", **case, attempt=attempt)
        try:
            row = run_attempt(tx, terminal, config, {**case, "attempt": attempt})
        except Exception as exc:
            tx.stop_signal()
            terminal.journal.emit("attempt_prepare_failed",error=str(exc))
            wait_terminal_ready(terminal,config)
            row={**case,"attempt":attempt,"status":"ERROR","error":str(exc),"query_latency_s":None}
        attempts.append(row)
        tx.journal.emit("attempt_result", **row)
        print(f"{case['case']}: 尝试 {attempt}/3 -> {row['status']}", flush=True)
        if row["status"] == "PASS":
            break
    return {**case, **summarize_attempts(attempts),
            "query_latency_s": attempts[-1]["query_latency_s"],
            "timer_wakeup_ms": config["timer_wakeup_ms"],
            "attempt_count": len(attempts), "attempts": attempts}



def remote_exec(client, command):
    _, out, err = client.exec_command(command, timeout=15)
    text, errors = out.read().decode(), err.read().decode()
    if out.channel.recv_exit_status() != 0:
        raise RuntimeError(errors or text or "远端命令失败")
    return text


def connect(config, output, journal):
    import paramiko
    from ssh_hosts import configure, fingerprint
    binary = Path(config["local_bin"]).resolve()
    if binary.read_bytes()[:4] != b"\x7fELF":
        raise ValueError("local_bin 需要是编译好的 RK3506 ELF 程序，不能是 .c")
    client = paramiko.SSHClient()
    stage = "SSH连接"
    def progress(name):
        nonlocal stage
        stage = name
        journal.emit("prepare_stage", stage=stage, host=config["host"], port=config["ssh_port"])
        print(f"准备：{stage} [{config['host']}:{config['ssh_port']}]", flush=True)
    try:
        progress("SSH连接")
        host_file = config.get("known_hosts") or Path(__file__).with_name("known_hosts.local")
        configure(client, host_file, journal, log=lambda text: print(text, flush=True))
        try:
            client.connect(config["host"], port=config["ssh_port"], username=config["username"],
                           password=os.getenv(config["password_env"]), timeout=15,
                           auth_timeout=15, banner_timeout=15)
        except paramiko.BadHostKeyException as exc:
            journal.emit("ssh_host_key_changed", host=config["host"], port=config["ssh_port"],
                         expected=fingerprint(exc.expected_key), received=fingerprint(exc.key))
            raise RuntimeError(f"SSH主机指纹变化：{config['host']}:{config['ssh_port']}，"
                               f"已登记 {fingerprint(exc.expected_key)}，"
                               f"当前 {fingerprint(exc.key)}。请确认是否更换/重刷网关；"
                               "工具未覆盖原记录。") from exc
        check_cancel()
        progress("检查网关硬件占用")
        remote_exec(client, "for n in Test8710RFTxTone Test8710RFTest Test8710Wakeup "
                    "TestTRMmain tk8710_gw tk8710_gw_slave tk8710_gw_freq_test; do "
                    "if pidof \"$n\" >/dev/null; then echo \"Hardware busy: $n\" >&2; "
                    "exit 1; fi; done")
        directory = "/userdata/wakeup_test_" + uuid.uuid4().hex
        progress("创建运行目录及复制校准文件")
        remote_exec(client, "mkdir " + shlex.quote(directory))
        # Driver resolves TxDC/txadc.txt from cwd. Preserve this board's own
        # calibration when running from an isolated directory.
        txadc_source = config.get("remote_txadc", "/userdata/TxDC/txadc.txt")
        if not isinstance(txadc_source, str) or not txadc_source.startswith("/"):
            raise ValueError("remote_txadc 必须是板端校准文件的绝对路径")
        remote_exec(client, "test -r " + shlex.quote(txadc_source)
                    + " && mkdir " + shlex.quote(directory + "/TxDC")
                    + " && cp " + shlex.quote(txadc_source) + " "
                    + shlex.quote(directory + "/TxDC/txadc.txt"))
        txadc_hash = remote_exec(client, "sha256sum "
                                + shlex.quote(directory + "/TxDC/txadc.txt")).split()[0]
        journal.emit("calibration_copied", source=txadc_source,
                     remote=directory + "/TxDC/txadc.txt", sha256=txadc_hash)
        progress("SFTP上传测试程序")
        with client.open_sftp() as sftp:
            sftp.put(str(binary), directory + "/Test8710RFTxTone")
            sftp.chmod(directory + "/Test8710RFTxTone", 0o755)
        digest = hashlib.sha256(binary.read_bytes()).hexdigest()
        progress("核对远端程序SHA256")
        actual = remote_exec(client, "sha256sum " + shlex.quote(directory + "/Test8710RFTxTone"))
        if actual.split()[0] != digest:
            raise RuntimeError("远端二进制 SHA256 校验失败")
        journal.emit("binary_uploaded", local=str(binary), remote_dir=directory, sha256=digest)
        print(f"上传：{directory}/Test8710RFTxTone\nSHA256：{digest}")
        return client, directory
    except BaseException as exc:
        client.close()
        journal.emit("prepare_failed", stage=stage, host=config["host"], port=config["ssh_port"],
                     exception=type(exc).__name__, error=str(exc))
        if isinstance(exc, TimeoutError):
            raise RuntimeError(f"{stage}超时：{config['host']}:{config['ssh_port']}。"
                               "请检查界面SSH地址、网关IP/电源、网络连接及SSH服务。") from exc
        raise


def download_logs(client, remote, output):
    with client.open_sftp() as sftp:
        def walk(source, target):
            import stat
            target.mkdir(parents=True, exist_ok=True)
            for item in sftp.listdir_attr(source):
                if item.filename in (".", "..") or "/" in item.filename or "\\" in item.filename:
                    raise RuntimeError("无效远端文件名")
                if stat.S_ISDIR(item.st_mode):
                    walk(source + "/" + item.filename, target / item.filename)
                elif stat.S_ISREG(item.st_mode) and item.filename != "Test8710RFTxTone":
                    sftp.get(source + "/" + item.filename, str(target / item.filename))
        walk(remote, output / "remote_logs" / remote.rsplit("/", 1)[-1])


def run_mixed(config, args):
    """Reuse each standalone campaign's lifecycle, verdicts and resume rules."""
    global STOP_FILE
    output = args.resume or Path(__file__).parent / "results" / (
        datetime.now().strftime("%Y%m%d_%H%M%S_") + uuid.uuid4().hex[:8])
    if args.resume:
        if json.loads((output/"config.json").read_text(encoding="utf-8")) != config:
            raise ValueError("恢复运行的配置与原混合测试不一致")
    else:
        output.mkdir(parents=True, exist_ok=False)
        (output/"config.json").write_text(json.dumps(config, indent=2), encoding="utf-8")
    summary_path = output/"summary.json"
    previous = json.loads(summary_path.read_text(encoding="utf-8")) if args.resume and summary_path.exists() else {}
    stages = previous.get("stages", {})
    stopped = False
    reason = None
    baseline = None
    def save_summary():
        summary = {"test_type":"mixed", "output":str(output),
                   "planned":len(list(cases(config))),
                   "recorded":sum(s["summary"].get("recorded",0) for s in stages.values()),
                   "stages":stages, "stopped":stopped, "reason":reason}
        summary_path.write_text(json.dumps(summary, indent=2), encoding="utf-8")
    try:
        for index, (kind, child) in enumerate(mixed_configs(config), 1):
            STOP_FILE = args.stop_file
            check_cancel()
            folder = output/f"{index:02d}_{kind}"
            if stages.get(kind, {}).get("completed"):
                print(f"混合测试 {index}/3：{TEST_LABELS[kind]} 已完成，跳过", flush=True)
            else:
                folder.mkdir(exist_ok=True)
                path = folder/"config.json"
                if not path.exists():
                    path.write_text(json.dumps(child, indent=2), encoding="utf-8")
                command = ["--config", str(path), "--resume", str(folder)]
                if args.stop_file:
                    command += ["--stop-file", str(args.stop_file)]
                print(f"混合测试 {index}/3：{TEST_LABELS[kind]}；计划{len(list(cases(child)))}项", flush=True)
                code = main(command)
                result = json.loads((folder/"summary.json").read_text(encoding="utf-8"))
                stages[kind] = {"completed":code in (0,1), "exit_code":code,
                                "output":str(folder), "summary":result}
                if code == 2:
                    stopped = True
                    break
                save_summary()
            inventory = folder/"terminal_inventory.json"
            if inventory.exists():
                ports = json.loads(inventory.read_text(encoding="utf-8"))
                if baseline is not None and ports != baseline:
                    raise RuntimeError("混合测试阶段间串口集合发生变化，已停止；请检查设备连接")
                baseline = ports
    except (Exception, KeyboardInterrupt) as exc:
        stopped = True
        reason = str(exc) or "KeyboardInterrupt"
        print(f"混合测试已停止：{reason}", file=sys.stderr)
    finally:
        save_summary()
        STOP_FILE = None
        print(f"混合测试结果：{output}", flush=True)
        if stopped:
            print(f"恢复命令：python run.py --config {output/'config.json'} --resume {output}", flush=True)
    return 2 if stopped else (1 if any(s["exit_code"] == 1 for s in stages.values()) else 0)


def main(argv=None):
    global STOP_FILE
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--config", type=Path, required=True)
    parser.add_argument("--plan", action="store_true", help="校验并打印计划，不连接硬件")
    parser.add_argument("--resume", type=Path, help="原结果目录，跳过已完成的 PASS/WAKE_TIMEOUT 项")
    parser.add_argument("--stop-file", type=Path, help="GUI停止请求文件")
    args = parser.parse_args(argv)
    STOP_FILE = args.stop_file
    config = json.loads(args.config.read_text(encoding="utf-8-sig"))
    if config.get("ids") == "all":
        config["ids"] = list(range(256))
    validate(config)
    binary = Path(config["local_bin"])
    if not binary.is_absolute():
        config["local_bin"] = str((args.config.resolve().parent / binary).resolve())
    plan = list(cases(config))
    if args.plan:
        preview = {**config, "ids": {"count": len(config["ids"]),
                                     "first": config["ids"][0], "last": config["ids"][-1]}}
        print(json.dumps({"count": len(plan), "first": plan[0], "last": plan[-1],
                          "config": preview}, ensure_ascii=False, indent=2))
        return 0
    if config.get("test_type") == "mixed":
        return run_mixed(config, args)
    output = args.resume or Path(__file__).parent / "results" / (
        datetime.now().strftime("%Y%m%d_%H%M%S_") + uuid.uuid4().hex[:8])
    if not args.resume:
        output.mkdir(parents=True, exist_ok=False)
        (output / "config.json").write_text(json.dumps(config, indent=2), encoding="utf-8")
    elif json.loads((output / "config.json").read_text(encoding="utf-8")) != config:
        raise ValueError("恢复运行的配置与原运行不一致")
    done = set()
    results = output / "results.jsonl"
    if results.exists():
        if (args.resume and config.get("test_type")=="false_wakeup" and results.stat().st_size and
                (not (output/"summary.json").exists() or
                 json.loads((output/"summary.json").read_text(encoding="utf-8")).get("id_rule")!="group_head_broadcast_v1")):
            raise ValueError("原误唤醒结果未应用组首广播规则，请新建运行重测，不与旧结果混合")
        for line in results.read_text(encoding="utf-8").splitlines():
            row = json.loads(line)
            if row["status"] in ("PASS", "WAKE_TIMEOUT", "FALSE_WAKE"):
                done.add(row["case"])
    journal = Journal(output / ("journal_" + uuid.uuid4().hex[:8] + ".jsonl"))
    client = terminal = tx = None
    remote = None
    failed = False
    try:
        client, remote = connect(config, output, journal)
        port = config["serial_port"]
        if port == "auto":
            from serial_probe import detect
            matches, evidence = detect(config["baudrate"], log=lambda text: print(text, flush=True),
                cancelled=lambda: STOP_FILE is not None and STOP_FILE.exists())
            journal.emit("serial_probe", evidence=evidence)
            check_cancel()
            if not matches or (len(matches) != 1 and not config.get("multi_terminal", False)):
                raise RuntimeError(f"自动检测得到 {matches}，请在界面选择唯一终端串口")
            port = ",".join(matches) if config.get("multi_terminal",False) else matches[0]
        journal.emit("terminal_selected", port=port, baudrate=config["baudrate"])
        if config.get("multi_terminal", False) or config.get("test_type") in ("false_wakeup","group_wakeup"):
            ports = [p.strip() for p in port.replace("，",",").split(",") if p.strip()]
            if not ports:
                raise ValueError("未指定任何终端串口")
            if len(set(p.upper() for p in ports)) != len(ports):
                raise ValueError("串口列表不能重复")
            inventory = output / "terminal_inventory.json"
            if inventory.exists() and json.loads(inventory.read_text()) != sorted(ports):
                raise ValueError("本次串口集合与原运行不同，请新建测试，不混合统计")
            inventory.write_text(json.dumps(sorted(ports)),encoding="utf-8")
            devices = {}
            terminal = Receivers(devices, journal, SimpleNamespace(
                check_cancel=check_cancel, wait_terminal_ready=wait_terminal_ready,
                configure_terminal=configure_terminal,enter_sleep=enter_sleep))
            for selected in ports:
                devices[selected] = WakeTerminal(selected,config["baudrate"],PortJournal(journal,selected))
            print(f"测试终端：{', '.join(ports)}，类型：{config.get('test_type','matching')}",flush=True)
        else:
            terminal = WakeTerminal(port, config["baudrate"], journal)
        active_ports = list(terminal.devices) if isinstance(terminal, Receivers) else [port]
        journal.emit("test_devices", count=len(active_ports), ports=active_ports)
        print("TEST_DEVICES " + json.dumps({"count":len(active_ports),"ports":active_ports}),flush=True)
        for case in plan:
            check_cancel()
            if case["case"] in done:
                continue
            print(f"开始 {case['case']}")
            journal.emit("case_start", **case)
            row = {**case, "status": "ERROR"}
            try:
                if tx is None:
                    tx = Transmitter(client, remote, config, journal)
                    tx.start()
                row = run_case(tx, terminal, config, case)
            except BaseException as exc:
                row["error"] = str(exc) or type(exc).__name__
                raise
            finally:
                try:
                    if tx is not None:
                        tx.stop_signal()
                except Exception as exc:
                    row.update(result_metadata("ERROR", row.get("error_attempts", 0),
                                               [*row.get("error_phases", []), "transmitter_stop"]))
                    row["has_error"] = True
                    row["error"] = str(exc)
                    raise
                finally:
                    row["time"] = datetime.now().astimezone().isoformat()
                    with results.open("a", encoding="utf-8") as file:
                        file.write(json.dumps(row, ensure_ascii=False) + "\n")
                    journal.emit("case_result", **row)
                    print(f"{case['case']}: {result_text(row)}", flush=True)
    except (Exception, KeyboardInterrupt) as exc:
        failed = True
        journal.emit("run_stopped", reason=str(exc) or "KeyboardInterrupt")
        print(f"已停止：{exc}\n恢复命令：python {Path(__file__).name} "
              f"--config {args.config} --resume {output}", file=sys.stderr)
    finally:
        for action in ([lambda: tx.stop()] if tx is not None else []) + (
                [lambda: terminal.close()] if terminal else []) + (
                [lambda: download_logs(client, remote, output)] if client and remote else []):
            try:
                action()
            except Exception as exc:
                failed = True
                journal.emit("cleanup_error", error=str(exc))
                print(f"收尾失败：{exc}", file=sys.stderr)
        if client:
            client.close()
        journal.close()
        STOP_FILE = None
        rows = [json.loads(line) for line in results.read_text(encoding="utf-8").splitlines()] if results.exists() else []
        with (output / "results.csv").open("w", encoding="utf-8-sig", newline="") as file:
            writer = csv.DictWriter(file, ["case", "mode", "id", "repeat", "status",
                                           "status_text", "has_error", "passed_with_errors", "error_attempts", "error_phases",
                                           "query_latency_s", "attempt_count", "timer_wakeup_ms", "test_type",
                                           "same_attempt_all_pass", "group_start_id", "group_receiver_id", "error", "time"],
                                    extrasaction="ignore")
            writer.writeheader()
            writer.writerows({**r, "error_phases": ";".join(r.get("error_phases", []))} for r in rows)
        attempt_rows = []
        for path in sorted(output.glob("journal_*.jsonl"), key=lambda p: p.stat().st_mtime):
            for line in path.read_text(encoding="utf-8").splitlines():
                record = json.loads(line)
                if record["kind"] == "attempt_result":
                    attempt_rows.append(record)
        with (output / "attempts.csv").open("w", encoding="utf-8-sig", newline="") as file:
            writer = csv.DictWriter(file, ["case", "mode", "id", "repeat", "attempt", "status",
                                           "query_latency_s", "timer_wakeup_ms", "group_start_id", "group_receiver_id", "reason", "utc"],
                                    extrasaction="ignore")
            writer.writeheader()
            writer.writerows(attempt_rows)
        latest = {row["case"]: row for row in rows}
        terminal_results = [{**r, "case":row["case"],"mode":row["mode"],"id":row["id"],
                             "repeat":row["repeat"],"test_type":row.get("test_type","matching")}
                            for row in latest.values() for r in row.get("terminals",[])]
        with (output/"terminal_results.csv").open("w",encoding="utf-8-sig",newline="") as file:
            writer = csv.DictWriter(file,["case","mode","id","repeat","test_type","port","status",
                "status_text","has_error","passed_with_errors","error_phases",
                "attempt_count","false_wake_count","wireless_wake_count","observed_attempts","error_attempts","receiver_id","receiver_mode",
                "receiver_frequency_hz","gateway_id","group_start_id"],extrasaction="ignore")
            writer.writeheader()
            writer.writerows({**r, "error_phases":";".join(r.get("error_phases", []))} for r in terminal_results)
        terminal_stats = {}
        for row in terminal_results:
            stat = terminal_stats.setdefault(row["port"],{s:0 for s in
                ("PASS","WAKE_TIMEOUT","FALSE_WAKE","ERROR","attempts","observed_attempts","false_wake_count","wireless_wake_count","error_attempts",
                 "passed_with_errors","items_with_errors")})
            stat[row["status"]] += 1
            stat["passed_with_errors"] += int(row.get("passed_with_errors", False))
            stat["items_with_errors"] += int(row.get("has_error", row.get("error_attempts", 0) > 0))
            for field in ("observed_attempts","false_wake_count","wireless_wake_count","error_attempts"):
                stat[field] += row.get(field,0)
            stat["attempts"] += row["attempt_count"]
        for stat in terminal_stats.values():
            observed=stat["observed_attempts"]
            stat["wireless_wake_rate"]=stat["wireless_wake_count"]/observed if observed else None
            stat["false_wake_rate"]=stat["false_wake_count"]/observed if observed and config.get("test_type")=="false_wakeup" else None
        group_stats = {}
        for row in terminal_results:
            start=row["id"]//32*32
            ports=group_stats.setdefault(f"m{row['mode']}_group{start}",{})
            stat=ports.setdefault(row["port"],{**{s:0 for s in ("PASS","WAKE_TIMEOUT","FALSE_WAKE","ERROR")},
                                               "passed_with_errors":0,"error_attempts":0,"receiver_ids":[]})
            stat[row["status"]]+=1
            stat["passed_with_errors"] += int(row.get("passed_with_errors", False))
            stat["error_attempts"] += row.get("error_attempts", 0)
            if row.get("receiver_id") is not None and row["receiver_id"] not in stat["receiver_ids"]:
                stat["receiver_ids"].append(row["receiver_id"])
        terminal_attempts = [{**r, "case":a["case"],"mode":a["mode"],"id":a["id"],
                              "repeat":a["repeat"],"attempt":a["attempt"]}
                             for a in attempt_rows for r in a.get("terminals",[])]
        with (output/"terminal_attempts.csv").open("w",encoding="utf-8-sig",newline="") as file:
            writer=csv.DictWriter(file,["case","mode","id","repeat","attempt","test_type","port","status",
                "wireless_awake","query_latency_s","receiver_id","receiver_mode","receiver_frequency_hz",
                "gateway_id","group_start_id","expected_awake","sleep_started","deadline","error_phase","error"],extrasaction="ignore")
            writer.writeheader();writer.writerows(terminal_attempts)
        summary = {"planned": len(plan), "recorded": len(latest), "output": str(output),
                   "id_rule":"group_head_broadcast_v1",
                   "counts": {status: sum(r["status"] == status for r in latest.values())
                              for status in ("PASS", "WAKE_TIMEOUT", "FALSE_WAKE", "ERROR")},
                   "passed_with_errors":sum(bool(r.get("passed_with_errors")) for r in latest.values()),
                   "error_attempts":sum(r.get("error_attempts", 0) for r in latest.values()),
                   "per_terminal":terminal_stats,"per_group":group_stats,
                   "stopped": failed, "attempts": sum(r.get("attempt_count", 1) for r in latest.values())}
        (output / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
        print(json.dumps({k:v for k,v in summary.items() if k not in ("per_terminal", "per_group")},
                         ensure_ascii=False))
    return 2 if failed else (1 if any(summary["counts"][s] for s in ("WAKE_TIMEOUT","FALSE_WAKE","ERROR")) else 0)


if __name__ == "__main__":
    raise SystemExit(main())
