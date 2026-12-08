# 唤醒BCN随机多天线发送

更新：2026-12-04。仅作用于Driver唤醒流程，频率仍由外部Init配置。

## 使用

```c
/* 可选：设置同时发送根数，只支持2、4、6；不调用时默认为4。检查返回值。 */
int ret = TK8710SetWakeupAntennaCount(4);
if (ret == TK8710_OK) {
    ret = TK8710SendWakeup(TK8710_WAKEUP_MODE_3, 5000, 100);
}
```

根数配置跨Init和多次发送保留。发送、等待BCN停止、完成事件未派发及停止失败期间拒绝修改；
调用者仍按原异步完成机制获知发送结束，再由外部恢复正常业务。接口返回值必须检查。

## 选择及切换

- 默认4根初始为物理天线1、3、5、7，寄存器依次为0x0878、0x2878、0x4878、0x6878，掩码0x55。
- 配置2根初始为1、3；配置6根初始为1、3、5、7、2、4。
- 每16次S0/BCN结束中断重新选择组合：第1～15次不改天线，第16、32、48…次切换，供下一次BCN使用。
- 从8根中伪随机选出配置根数，组内无重复，连续组合不同；不同组合可以共享部分天线。
  使用本地xorshift32状态及启动时间种子，不调用libc rand、不在中断分配内存，无随机重试死循环。
- 中断只需调用`_wakeup_rotate_antennas()`，保持16次的判断在函数内；调用点位于c008=1后、延时及c008=0x80前。
- 所有路径先关闭BCN/DA，再开启选中路径；当前配置下选中写0x00060040，未选中写0。
  8个天线寄存器按0x1000递增，选中掩码bit0对应物理天线1。
- 保留原多天线MAC配置0xc02c=0x0ffffff，将初始天线准备移到0xc074触发之前。
  每根天线的唤醒ID/组/模式/频偏寄存器仍按已有流程配置；用户当前全零频偏表保持不变。
- 到期时优先按原S0边界停止，不执行本次切换；切换SPI失败进入原ERROR停止及完成通知流程。

日志示例：`SWITCH s0=16 prev_mask=0x55 active_mask=0xA6 count=4 ...`。
实际掩码按运行时随机状态变化。每次切换后在DEBUG可见8路寄存器读回，INFO保留选中掩码与不匹配提示。
中断切换含8次关闭写和N次开启写，原1 ms延时保留；SPI耗时及诊断读回/打印的实际时序需上板测量。

## 验证

主机寄存器模拟测试`test/DriverTest/support/test_wakeup_multi_antenna.c`通过：默认0x55，
无效参数/忙状态保护，3模式×2/4/6根×1024次S0，每次根数及16次保持/切换边界，全8路可选，
S1不切换、到期与切换同边界优先停止、完成事件待派发保护、关闭和开启写失败、空掩码错误。

```powershell
gcc -std=c99 -Wall -Wextra -Werror -Iinc -Iinc/driver -Iport test/DriverTest/support/test_wakeup_multi_antenna.c -o "$env:TEMP/test_wakeup_multi_antenna.exe"
& "$env:TEMP/test_wakeup_multi_antenna.exe"
```

RK3506 SDK交叉编译该Driver源文件通过，产物为ARM EABI5目标文件；未重新链接或覆盖build_rk3506中的
整套测试程序，未上传网关、未进行射频/唤醒接收实测。板测时应检查每16次掩码变化、各路BCN波形、
同时发送根数以及到期停止，不能用软件掩码直接替代射频仪器证据。

旧`test_wakeup_driver.c`/`test_wakeup_diagnostics.c`针对已停用的单天线轮换策略，
`test_wakeup_frequency.c`的非零频偏预期也与当前用户全零表不同；本次不以这些旧策略用例作为通过依据。
