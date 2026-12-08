# 唤醒信号遍历测试工具

状态栏旁显示“参与测试设备：N台”，以本次已成功打开的终端串口数量为准。
开始前手工选择串口显示“已选择N台（运行时确认）”，auto显示待检测；实际打开后更新。
测试结束保留本轮数量，便于核对。日志test_devices记录同一端口集合与数量。

## 定时恢复与裕量保护（2026-12-02）

按用户补充，持续j/没有完整AT响应时按“终端尚未唤醒、定时恢复尚未确认”处理，
不再据此直接下发下一轮WORKMODE/WAKEUPCFG。准备阶段超时也不能丢失ENTER定时锚点。

未检测到无线唤醒或ENTER应答超时时：

1. 先结束当前RF发送，按每个端口各自的ENTER发送时间，等到“定时唤醒周期＋恢复裕量”。
2. 之后查询AT+FREQ?，至少连续两次有效+FREQ/AT_OK，并保持配置的稳定等待时间。
   单个j、启动文字、一次AT_OK都不能作为允许重新配置的依据。
3. 到期及额外等待后仍无响应，不配置该端，记录timer_recovery异常；其他端记录保留。
4. 多终端使用分阶段屏障：全员恢复检查完成→清醒配置完成→一起进入休眠→共享发射。
   准备失败端不参与本次RF判定；余下终端也必须保留最小无线窗口，否则不发射，先恢复再重试。

界面新增：

| 字段 | 默认值 | 用途 |
|---|---:|---|
| 恢复裕量 ms | 1000 | 未醒端的定时周期后额外等待，再开始恢复查询 |
| 稳定等待 ms | 500 | 连续有效AT响应需稳定达到此时间，再允许配置 |
| 最小窗口 ms | 2000 | 发射前及SSH返回发射起点时检查剩余保护窗口 |

定时周期仍默认5000ms。例如ENTER在t=0发送且未检测到无线唤醒，至少等到t=6秒
才开始恢复查询；稳定确认后再配置，不能把t=5秒前后不稳定的日志当作配置就绪。
已在有效无线窗口检测到新+FREQ/AT_OK响应的端口可提前解除定时等待，但仍需稳定确认。
恢复等待可通过停止按钮中断，不会因此强制发送配置或手工复位。

JSON新增sleep_ack_timeout_ms（默认500ms），用于ENTER应答独立短等待，避免缺ACK时
所有端口都被3秒长等待拖住。超时不是“休眠成功”：本次端口记enter_sleep ERROR，
保持定时恢复锚点，等待定时裕量及稳定响应后再试。可按真实固件应答延迟调大，
同时要增加定时周期或调整最小窗口，确保窗口预算满足条件。
recovery_timeout默认8秒，从定时恢复裕量到达后保留额外响应等待，不替代恢复裕量。
本次只是控制流程修正，尚未证明能消除终端/USB/固件导致的未恢复或缺ACK。

日志新增sleep_requested、timer_recovery_wait、receiver_stage；terminal_attempts.csv增加
error_phase（timer_recovery/awake_configuration/enter_sleep/radio_margin/observation）。
不同阶段的ERROR不计成无线未唤醒；历史原始数据和最终状态聚合口径本次不改写。
新版采用不同等待参数，建议新建运行，旧结果只保留作对照。

通过SSH运行RK3506发射程序，通过电脑串口配置TK8620。当前流程为定时唤醒自动恢复，
支持单终端/多终端、同配置唤醒/误唤醒测试，不再等待人工复位。
频率默认492300000 Hz，可在界面修改。

## 多终端及误唤醒（2026-12-01）

### 唤醒ID组规则与组内遍历

ID分为8组，每组32个：0～31、32～63、…、224～255。
**发送组首ID（0、32、64、96、128、160、192、224）会唤醒该组全部32个ID。**
其他发送ID只针对相同ID。终端ID等于组首时不额外视为“接收全部”，此规则描述发送端组唤醒。
模式和频率也必须匹配，才视为本工具的预期唤醒范围。

误唤醒测试已按该规则修正。默认偏移1时，若网关组首ID发送后候选终端仍在同组，
工具会自动移到下一组、保留组内编号；第8组后回到第1组：

| 网关ID | 初始候选终端ID | 最终终端ID | 原因 |
|---|---|---|---|
| 0 | 1 | 33 | ID1本来就在组唤醒范围，改到下一组 |
| 32 | 33 | 65 | ID33为预期组内唤醒，不能统计为误唤醒 |
| 224 | 225 | 1 | 下一组回绕到0～31 |
| 47 | 48 | 48 | 非组首ID按原偏移配置 |

如果接收模式或频率明确不同，则无需移动候选ID，因为已不满足预期唤醒条件。
实际下发配置记录在receiver_configuration、AT指令和终端结果中。
旧版误唤醒结果可能把组首ID的合法组内唤醒误判，旧结果保留但需要新建运行重测；
工具拒绝把未标注 `group_head_broadcast_v1` 规则的旧误唤醒结果直接断点续入。

界面新增第三种类型 **“组内全部唤醒”**（JSON：`group_wakeup`）：

1. “网关ID/组首”填写0、32等组首；例如只填32。
2. 网关始终发送32，终端按32、33、…、63逐项配置，每个ID流程与正常唤醒相同。
3. 多终端时，各终端同步遍历相同组内ID，每次尝试共用一次网关发射。
4. 每个组内ID最多3次；保留每个端口、网关ID、终端ID及具体尝试结果。
5. 可以填写多个组首，例如 `0,32,64,96,128,160,192,224`，自动遍历全部8组。

选择该类型时，原ID栏若为0～255会自动替换为8个组首；手工输入非组首会提示错误。
组内模式始终使用与网关相同的模式/频率，忽略误唤醒的接收偏移和接收覆盖参数。
单终端也可运行此模式，无需勾选多终端。
一个模式、一个组=32项；一个模式、8组=256项；3个模式、8组=768项，
每项再乘“重复次数”，最多3次尝试不算作新的独立组内ID。

```json
{
  "test_type": "group_wakeup",
  "modes": [3],
  "ids": [32],
  "multi_terminal": true
}
```

结果字段：`id`/`gateway_id`为网关发送ID，`receiver_id`/`group_receiver_id`为终端ID，
`group_start_id`为组首。示例case名 `m3_group32_rx47_r1` 表示网关32、终端47。
results.csv和逐终端CSV均保留两端配置；summary.per_group按模式/组/端口汇总
PASS、WAKE_TIMEOUT、FALSE_WAKE、ERROR及实际测试过的receiver_ids。
组内被唤醒是PASS，不是FALSE_WAKE；仅有定时恢复仍不能算无线成功。

默认勾选“多终端”。点击自动检测后，对全部可打开的串口逐个发送AT+RST并采集日志，
识别到的所有候选会填入串口栏，例如 `COM14,COM15,COM16`；也可以保留auto，开始时检测全部。
可以手工修改逗号分隔列表，选择本次参与的终端。取消多终端勾选即恢复原单终端使用方式。
探测有输出只表示候选，正式测试仍逐个验证AT查询、配置应答及休眠状态。
占用、无日志等串口保留探测记录，不计入已参与终端，更不会当作“未唤醒”。

网关发射参数与原流程一致，整轮只启动一次程序。每次尝试并行配置各终端、确认休眠，
全部可测终端准备后仅触发一次网关发射；每个终端独立按自己的ENTERSLEEP时间计算
定时保护边界、并行查询响应，不会把串行轮询的等待叠加到最后一个终端。
若准备/SSH控制耗尽某终端的判定窗口，记录ERROR并提示增加定时周期，不当作无线失败。
串口日志及原始字节均带port标签；每个终端独立配置WORKMODE、组合WAKEUPCFG、ENTERSLEEP。

界面“测试类型”分为：

| 类型 | 配置与判定 | 尝试策略 |
|---|---|---|
| 同配置唤醒 | 全部终端的模式/ID/频率与网关一致；有效窗口响应为PASS，否则WAKE_TIMEOUT | 最多3次，所有终端都曾通过即可结束该项 |
| 误唤醒 | 终端配置在网关预期唤醒范围外，避开组首广播；响应为FALSE_WAKE，否则预期PASS | 固定观察3次，任一次误唤醒永久保留 |
| 组内全部唤醒 | 网关固定发组首，终端遍历该组32个ID；响应为PASS | 每个组内ID最多3次 |

误唤醒默认候选ID偏移1：`candidate_id=(gateway_id+1)%256`，再按前述组广播规则避让；例如网关47→终端48，
网关255→终端0。所有参与终端使用同一组不匹配配置。可修改：

- 接收ID偏移：0～255，按模256计算；仅误唤醒类型生效。
- 接收模式：0表示与网关模式相同，1～3指定不同模式。
- 接收频率：0表示与网关频率相同，其他正整数指定终端接收频率Hz。

选择误唤醒但最终仍在网关预期唤醒范围时，工具拒绝启动。
“不相同”是明确的测试配置条件，不表示固件必定按这三个字段完全隔离，实际误唤醒需据实记录。
定时醒来仍只作为恢复证据，不能记为FALSE_WAKE。当前依靠时间保护区及AT响应区分，
尚无固件唤醒原因字段；需要严格原因判定时应结合终端专用日志/仪表。

正常多终端测试如果第1次A通过、第2次B通过，该项可以PASS，但并不表示某一次全部终端
同时通过。results.csv中的same_attempt_all_pass明确记录是否曾在同一次发射全部通过。
后续尝试仍配置并观察全部终端，所有逐次结果都保留。误唤醒测试三次全部观察，不提前结束。
单端配置/查询/恢复异常在逐次明细中保留ERROR，其他终端有效结果保留。
同配置唤醒和组内全唤醒按每个终端最多三次尝试汇总：只要有一次确认无线唤醒成功，
最终为PASS；若还发生过准备异常，界面日志显示“通过（曾有准备异常）”。
若异常阶段为观测、定时恢复或无法细分阶段，则显示“通过（曾有流程异常）”，避免误标。
没有一次成功且出现异常时，最终仍为ERROR；无异常且均未唤醒时为WAKE_TIMEOUT。
整项只有全部终端各自通过才为PASS，不表示同一次发射全部成功。
误唤醒测试仍完整观察三次：出现一次误唤醒即FALSE_WAKE；无误唤醒但有异常则ERROR，
不能用其他尝试未唤醒来覆盖缺失观测。最终通过的项保留异常标记，不能当作全程无异常。
网关启动/发送/停止失败则停止整个运行。按既有停止按钮请求，会先退出共享发射进程并关闭串口。

界面日志采用简洁输出：每次尝试一行PASS/ERROR/FALSE_WAKE数量；正常通过端口合并一行，
异常端口仅显示“ERROR [异常3次:恢复]”等简短说明，不重复输出零异常及完整英文阶段名。
整轮结束只显示总体汇总，逐端/逐组统计保存在summary.json，逐次详细原因仍保存在journal及CSV。
误唤醒测试的PASS表示本次有效窗口内未观察到误唤醒，不代表同配置唤醒成功。

新增配置示例：

```json
{
  "multi_terminal": true,
  "serial_port": "auto",
  "test_type": "false_wakeup",
  "receiver_id_offset": 1,
  "receiver_mode": 0,
  "receiver_frequency_hz": 0
}
```

### 混合测试

测试类型选择“混合测试”（JSON为`test_type: "mixed"`），自动依次执行：同配置唤醒 →
误唤醒 → 组内全唤醒。三阶段共用模式、频率、发送/接收时长、增益、重复次数和恢复参数；
接收ID偏移/接收模式/接收频率仅用于误唤醒阶段。

同配置和误唤醒按所填网关ID逐项运行；组内全唤醒取这些ID涉及的组首、去重后遍历每组
全部32个接收ID。例如填写31,32，则前两阶段各测2个ID，第三阶段测试0组和32组共64个接收ID；
填写0-255、模式1,2,3、重复1，则三个阶段各768项，共2304项（不含项内重试）。
混合测试不会把ID输入框自动改成组首列表；如只填0,32，前两阶段也只测试这两个网关ID。

结果保存在同一混合目录，根目录config.json/summary.json记录总计划及各阶段进度；
01_matching、02_false_wakeup、03_group_wakeup子目录分别保留各自完整配置、日志、CSV和汇总。
各阶段独立建立SSH会话并检测/打开终端，阶段内按原流程复用网关进程；阶段结束关闭连接。
自动检测仍会发送AT+RST，端口身份应保持一致。各类统计分别查看，不把未误唤醒与唤醒成功混合。

某项未唤醒/误唤醒/终端ERROR会记录结果并继续后续阶段；用户停止或SSH/发射等运行故障
中止整个混合测试。用“从结果目录继续”选择混合根目录，可跳过已完整执行的阶段，从中断阶段
按原规则续测。完整执行的阶段即使有最终ERROR也不会整段重跑；需复测时另建测试。

默认test_type为matching；旧JSON没有multi_terminal时继续按旧单终端流程运行。
误唤醒类型即使只选一个串口，也使用相同误唤醒判据。
恢复旧多终端运行时检查本次端口集合与terminal_inventory.json一致，变化则新建运行，
不混合统计。端口号是日志身份标识，更换同一端口背后的设备也应新建运行。

新增结果文件：

- terminal_results.csv：每个模式/ID/重复次数/终端的最终状态、尝试次数和接收配置。
  与results.csv均新增status_text（显示文字）、has_error（曾有异常）、passed_with_errors
  （通过且曾有异常）、error_attempts（异常尝试数）、error_phases（异常阶段，以分号分隔）。
  status继续使用PASS/WAKE_TIMEOUT/FALSE_WAKE/ERROR，保持程序读取及断点续测兼容。
- terminal_attempts.csv：逐次、逐终端的状态、是否无线响应、响应时间和错误原因。
- summary.json的per_terminal：各终端PASS/WAKE_TIMEOUT/FALSE_WAKE/ERROR计数，
  实际观测次数、异常尝试数、无线响应数、误唤醒数及相应比率；新增passed_with_errors
  （通过且曾有异常的终端项数）和items_with_errors（曾有异常的终端项数）。
  顶层passed_with_errors为整项通过且曾有异常的项数，error_attempts为异常终端尝试总数；
  per_group也保留通过且曾有异常的项数和异常尝试数。这些数不与最终ERROR项数混用。

wireless_wake_rate=无线响应次数/有效观察次数；false_wake_rate仅误唤醒测试有值，
为误唤醒次数/有效观察次数。无有效观察时为null，不填0。配置失败不算有效观察。
误唤醒事件与异常可能出现在同一终端历史中，error_attempts独立保留；不能只看最终项状态。
网关“项数”和“逐终端样本数”是不同维度，不相加。旧单终端结果文件保持兼容。
新汇总规则用于更新后产生的结果，不会自动改写旧批次文件或已生成的报告。

本次仅离线测试与界面检查，未探测真实串口或连接SSH；板级测试待用户准备环境后进行。

## 界面启动

双击本目录 `start.cmd`，或在仓库根目录执行：

```powershell
python -m pip install -r tools/wakeup_signal_test/requirements.txt
python tools/wakeup_signal_test/gui.py
```

界面可设置SSH地址/端口/用户名/密码、终端串口/波特率、模式、ID、频率、
发射时长、接收时长、TX增益、重复次数和“定时唤醒 ms”。默认定时周期5000 ms。
ID可填 `0-255` 或 `0,31,32,47,128`，模式可填 `3` 或 `1,2,3`。
“重复次数”表示独立重复测量次数；每一次独立测量内部仍最多尝试3次。

点击开始后会把SSH地址/端口/用户名及串口/波特率保存到settings.local.json，
重开界面自动恢复，避免修改IP后又回到示例地址。此文件Git忽略，不保存密码。
日志会显示SSH连接、占用检查、校准准备、上传和SHA256核对阶段；超时提示包含阶段及目标地址。

密码框隐藏显示；初始值可从环境变量TK8710_SSH_PASSWORD或本机password.local.json读取。
password.local.json被Git忽略，密码不写入运行配置、结果或命令行。
新SSH地址首次连接自动登记指纹到known_hosts.local，记录地址、算法、SHA256；
已有地址指纹变化时停止，不覆盖原记录。不同端口作为独立SSH身份。

自动串口检测会逐个打开串口发送一次 `AT+RST\r\n`，等待默认3秒复位日志。
多终端时全部候选自动选择；单终端时多个候选需选择。占用端口跳过，探测记录保存到results/serial_probe_*.json。
这是开始测试前的端口识别，重试过程中只用定时唤醒恢复，不发送AT+RST。
仅有命令回显或乱码不算候选；“有日志”不单独证明设备型号，测试前仍需有效AT查询。

## 新的终端配置指令

ID47、模式3、定时周期5000ms、接收时长1000ms、492.3MHz的配置为：

```text
AT+WORKMODE=21
AT+WAKEUPCFG=8,5000;9,47,1000,492300000,3
AT+ENTERSLEEP
```

`8,<timer_wakeup_ms>` 设置定时唤醒周期，单位ms。
分号后为 `<wakeup_cfg_first>,<ID>,<receiver_duration_ms>,<frequency_hz>,<mode>`，
第一项默认9，其余来自界面。每次尝试都重新发送完整指令并检查AT_OK。

## 每项测试如何执行

1. 查询AT+FREQ?，确认终端已可操作；没有响应时自动等待定时恢复。
2. 整轮首次启动 `Test8710RFTxTone 6 <frequency_hz> 46`，保持同一进程跨ID复用。
3. 发WORKMODE、组合WAKEUPCFG，确认查询可用，再发ENTERSLEEP。
4. 以发送ENTERSLEEP前的单调时间为定时起点，短暂稳定后查询两次确认无响应。
5. SSH输入u和 `<mode> <duration_ms> <id>`，开始对应的无线唤醒信号发送。
6. 在定时截止前的有效窗口内轮询AT+FREQ?，收到+FREQ和AT_OK才判本次PASS。
7. 成功后等待Driver完成；失败到达判定边界后停止发射，自动等待定时唤醒及有效AT响应。
8. 未通过则重新配置同一ID再试，最多3次；任一次通过即结束该项，3次均未通过则记录
   WAKE_TIMEOUT并继续下一ID。整轮结束才q退出。

默认保护时间timer_guard_ms=200。5000ms定时周期下，**从ENTERSLEEP起4800ms后**的响应
不计为无线成功。查询开始在窗口内但返回时跨过截止点，同样不计PASS。
截图中的P2P AT CMD!/compile time等启动文字和定时周期之后的AT响应只作为恢复证据，
不能作为无线成功。原始字节和启动行仍完整记录。

终端没有提供明确唤醒原因字段，所以这里采用保守时间窗口判据，不能仅凭串口日志
证明唤醒的物理原因。接近定时边界的真实无线唤醒也可能被归为未检测到成功。
如需更长的无线判断窗口，增加定时周期；不沿用旧流程1.5秒稳定加长间隔预检。

默认发送时长也为5000ms，休眠确认和SSH输入会消耗部分定时周期。因此失败项的实际
发射窗口可能短于配置时长：工具会在保护边界主动p取消，避免定时恢复后仍把它算作无线唤醒。
成功项按Driver自身计时，在到期后的第一个S0正常完成。停止按钮或错误也会尝试取消再q退出。
定时截止后再等待recovery_timeout（默认8秒）仍无有效查询响应，视为终端/串口/固件异常，
保存并停止整个测试；不会在终端尚未恢复时盲目配置下一个ID，也不弹人工复位继续按钮。

## ARM程序和校准

需使用支持WAKEUP_SESSION_V2的ARM程序。WSL在仓库根目录编译：

```bash
source ~/arm-buildroot-linux-gnueabihf_sdk-buildroot/environment-setup
./cmake/build_rk3506.sh Test8710RFTxTone
```

local_bin指向build_rk3506/Test8710RFTxTone，不能选择.c源码。
工具自动上传、核对SHA256，将该板 `/userdata/TxDC/txadc.txt` 复制到独立运行目录，
保持Driver相对路径校准加载条件。可用remote_txadc指定板端其他绝对路径；缺少则停止。
不会自动关闭其他网关进程/守护服务；若硬件被占用会停止并提示。
Driver接口说明见 `../../Document/Driver唤醒发送接口说明.md`。

## 命令行

```powershell
Copy-Item tools/wakeup_signal_test/config.example.json tools/wakeup_signal_test/config.json
python tools/wakeup_signal_test/run.py --config tools/wakeup_signal_test/config.json --plan
python tools/wakeup_signal_test/run.py --config tools/wakeup_signal_test/config.json
```

SSH密码可提前设置到环境变量。PowerShell 7：

```powershell
$env:TK8710_SSH_PASSWORD = Read-Host 'SSH 密码' -MaskInput
```

Windows PowerShell 5.1：

```powershell
$secret = Read-Host 'SSH 密码' -AsSecureString
$env:TK8710_SSH_PASSWORD = [System.Net.NetworkCredential]::new('', $secret).Password
```

新增/重要配置：

| 配置项 | 含义 |
|---|---|
| timer_wakeup_ms | 定时唤醒周期，默认5000ms，界面可修改 |
| timer_guard_ms | 定时判定保护区，默认200ms，JSON可修改 |
| recovery_timeout | 定时周期之后等待串口恢复的额外秒数，默认8 |
| frequency_hz | 同时用于终端接收和网关发送，默认492300000 |
| duration_ms | 网关请求发射时长，默认5000ms |
| receiver_duration_ms | 组合指令分号后接收时长，默认1000ms |
| wakeup_cfg_first | 分号后第一参数，默认9 |
| sleep_settle | 休眠后的稳定等待，默认0.2秒 |
| serial_timeout / poll_interval | 查询超时/间隔，默认0.7/0.2秒 |
| wake_grace | 发送窗口后的额外判定时间，始终受定时保护边界限制 |
| startup_timeout / stop_timeout | SSH程序启动及Driver完成/退出超时，默认60/30秒 |
| repeats | 独立重复测量次数，每次最多3次尝试 |

已取消旧recovery人工恢复选项及interactive-stdin参数。
旧配置需补充timer_wakeup_ms、timer_guard_ms、recovery_timeout，并将sleep_settle改为0.2。
旧运行目录与新指令/判据不同，建议新建运行；不直接把旧结果混入新测试。

## 结果和断点继续

结果在本目录results/时间_随机号/：

- results.jsonl：每项最终结果，嵌套保存各次attempts及attempt_count。
- results.csv：每个模式/ID/独立重复一次的最终结果和尝试次数。
- attempts.csv：逐次尝试的明细，包含尝试序号、结果及定时周期。
- journal_*.jsonl：每次attempt_start/attempt_result、SSH输出、串口原始字节Base64及解析行。
- config.json / summary.json：配置快照/最终项数统计；不含密码。
- remote_logs/：收集本次板端日志，不删除板端文件。

一次PASS表示3次内至少一次在有效窗口收到响应；WAKE_TIMEOUT表示3次均未通过。
不能把123/129等旧单次测量结果与新最多三次的通过比例直接比较。
未完成项和软件/串口错误与无线未唤醒分开记录，不能当作RF丢包率。
query_latency_s包含查询周期、命令处理及SSH延时，不是精确芯片唤醒延时。

```powershell
python tools/wakeup_signal_test/run.py --config tools/wakeup_signal_test/config.json --resume tools/wakeup_signal_test/results/原运行目录
```

恢复时配置须一致，已完成PASS或三次失败项跳过，ERROR/未完成项重测。
界面“从结果目录继续”会加载原参数，使用当前密码框的密码。
每次尝试一结束立即写入journal，程序意外中断也可查到已完成尝试的证据。
退出码0=全项通过，1=完成但有三次失败项，2=异常/停止。

## 离线验证

```powershell
python -m unittest discover -s tools/wakeup_signal_test -p 'test_*.py' -v
```

本次定时唤醒改造通过离线流程测试和GUI检查，尚未进行新版AT指令的板端联合测试。
