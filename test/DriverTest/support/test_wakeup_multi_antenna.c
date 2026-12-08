/* Host-only frequency-offset regression against current wakeup configuration. */
#include "../../../src/driver/tk8710_wakeup.c"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t regs[65536];
static uint32_t writes[65536];
static int fail_address = -1;
static int fail_enable;
static unsigned int depth;
static uint64_t now_us = 1000000;
void TK8710EnterCritical(void) { assert(depth == 0); depth++; }
void TK8710ExitCritical(void) { assert(depth == 1); depth--; }
uint64_t TK8710GetMonotonicTimeUs(void) { return now_us; }
void TK8710DelayMs(uint32_t ms) { (void)ms; }
int TK8710SpiReset(uint8_t type) { assert(type == TK8710_RST_STATE_MACHINE); return 0; }
int TK8710WriteReg(uint8_t type, uint16_t address, uint32_t value)
{
    assert(type == TK8710_REG_TYPE_GLOBAL);
    if (address == fail_address) return -7;
    if (fail_enable && address >= 0x0878 && (address - 0x0878) % 0x1000 == 0 && value == 0x60040) return -7;
    if (address == 0xc074) assert(g_antennas_prepared && g_active_antenna_mask);
    regs[address] = value;
    writes[address]++;
    return 0;
}
int TK8710ReadReg(uint8_t type, uint16_t address, uint32_t* value)
{
    (void)type;
    *value = regs[address];
    return 0;
}
TK8710LogLevel TK8710LogGetLevel(void) { return TK8710_LOG_NONE; }
uint32_t TK8710LogGetModuleMask(void) { return 0; }
void TK8710LogOutput(TK8710LogLevel level, TK8710LogModule module,
                     const char* file, int line, const char* func, const char* fmt, ...)
{
    (void)level; (void)module; (void)file; (void)line; (void)func; (void)fmt;
}


static unsigned int popcount(uint8_t mask)
{
    unsigned int count = 0;
    for (unsigned int ant = 0; ant < 8; ant++) count += (mask >> ant) & 1u;
    return count;
}
static uint8_t active(void)
{
    uint8_t mask = 0;
    for (unsigned int ant = 0; ant < 8; ant++) {
        uint32_t value = regs[0x0878 + ant * 0x1000];
        assert(value == 0 || value == 0x00060040);
        if (value) mask |= 1u << ant;
    }
    return mask;
}
static void irq(unsigned int bit)
{
    regs[MAC_BASE + offsetof(struct mac, irq_res)] = 1u << bit;
    assert(TK8710WakeupProcessIrq() == 1);
}
static void finish(void)
{
    assert(TK8710CancelWakeup() == 0);
}
int main(void)
{
    TK8710WakeupStatus status;
    assert(TK8710SetWakeupAntennaCount(0) == TK8710_ERR_PARAM);
    assert(TK8710SetWakeupAntennaCount(1) == TK8710_ERR_PARAM);
    assert(TK8710SetWakeupAntennaCount(3) == TK8710_ERR_PARAM);
    assert(TK8710SetWakeupAntennaCount(8) == TK8710_ERR_PARAM);
    assert(TK8710WakeupPrepareInit() == 0);
    TK8710WakeupInitComplete();
    assert(TK8710SendWakeup(3, 5000, 100) == 0);
    assert(active() == 0x55); /* Default: physical antennas 1/3/5/7. */
    assert(TK8710SetWakeupAntennaCount(2) != 0);
    finish();
    for (unsigned int count = 2; count <= 6; count += 2) {
        assert(TK8710SetWakeupAntennaCount((uint8_t)count) == 0);
        for (unsigned int mode = 1; mode <= 3; mode++) {
            uint8_t seen = 0;
            assert(TK8710SendWakeup((wakeUpMode_e)mode, 5000, 255) == 0);
            uint8_t previous = active();
            assert(popcount(previous) == count);
            for (unsigned int step = 1; step <= 1024; step++) {
                uint32_t before = 0, after = 0;
                for (unsigned int ant = 0; ant < 8; ant++) before += writes[0x0878 + ant * 0x1000];
                irq(TK8710_IRQ_S0);
                uint8_t mask = active();
                assert(popcount(mask) == count);
                assert(mask == g_active_antenna_mask);
                for (unsigned int ant = 0; ant < 8; ant++) after += writes[0x0878 + ant * 0x1000];
                if (step % 16 == 0) {
                    assert(mask != previous);
                    assert(after - before == 8 + count);
                } else {
                    assert(mask == previous);
                    assert(after == before);
                }
                seen |= mask;
                previous = mask;
            }
            assert(seen == 0xff); /* All eight paths are reachable. */
            irq(TK8710_IRQ_S1);
            assert(active() == previous);
            finish();
        }
    }
    assert(TK8710SetWakeupAntennaCount(4) == 0);
    assert(TK8710SendWakeup(3, 5000, 0) == 0);
    g_s0_count = 15;
    now_us += 5000000;
    irq(TK8710_IRQ_S0);
    assert(active() == 0x55); /* Deadline wins over rotation at same boundary. */
    assert(TK8710SetWakeupAntennaCount(2) != 0); /* Completion not dispatched. */
    TK8710WakeupDispatchCompletion();
    assert(TK8710GetWakeupStatus(&status) == 0);
    assert(status.state == TK8710_WAKEUP_DONE && status.stopped);
    /* Every disable/enable write failure is propagated and transmission stops. */
    for (unsigned int ant = 0; ant < 8; ant++) {
        assert(TK8710SendWakeup(3, 5000, 0) == 0);
        g_s0_count = 15;
        fail_address = 0x0878 + ant * 0x1000;
        irq(TK8710_IRQ_S0);
        assert(TK8710GetWakeupStatus(&status) == 0);
        assert(status.state == TK8710_WAKEUP_ERROR && status.result == -7 && status.stopped);
        fail_address = -1;
        TK8710WakeupDispatchCompletion();
    }
    assert(TK8710SendWakeup(3, 5000, 0) == 0);
    g_s0_count = 15;
    fail_enable = 1;
    irq(TK8710_IRQ_S0);
    assert(TK8710GetWakeupStatus(&status) == 0);
    assert(status.state == TK8710_WAKEUP_ERROR && status.result == -7 && status.stopped);
    fail_enable = 0;
    TK8710WakeupDispatchCompletion();
    assert(TK8710SendWakeup(3, 5000, 0) == 0);
    g_antenna_mask = 0;
    g_s0_count = 15;
    irq(TK8710_IRQ_S0);
    assert(TK8710GetWakeupStatus(&status) == 0 && status.state == TK8710_WAKEUP_ERROR);
    TK8710WakeupDispatchCompletion();
    puts("PASS: default 4, configurable 2/4/6, 16-S0 boundaries, masks, completion and SPI faults");
    return 0;
}
