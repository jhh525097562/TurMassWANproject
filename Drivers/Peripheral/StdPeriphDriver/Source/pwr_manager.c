#include "clock.h"
#include "flash_hal.h"
#include "pwr_manager.h"
#include "tk8620_soc.h"

void pwr_manager_exti_wakeup_enable(uint8_t type, uint8_t ext_gpio)
{
    ao_ctrl3_u ao_ctrl3 = {.data = 0};

    ao_ctrl3.data              = register_read((uint32_t)&AO->ao_ctrl3);
    ao_ctrl3.b.ext_wakeup_type = type;
    ao_ctrl3.b.wakeup_src |= ext_gpio;
    register_write((uint32_t)&AO->ao_ctrl3, ao_ctrl3.data);
}

void pwr_manager_exti_wakeup_disable(uint8_t ext_gpio)
{
    ao_ctrl3_u ao_ctrl3 = {.data = 0};

    ao_ctrl3.data = register_read((uint32_t)&AO->ao_ctrl3);
    ao_ctrl3.b.wakeup_src &= (~ext_gpio);
    register_write((uint32_t)&AO->ao_ctrl3, ao_ctrl3.data);
}

void pwr_manager_timer_wakeup_disable(void)
{
    ao_ctrl3_u ao_ctrl3 = {.data = 0};
    ao_ctrl4_u ao_ctrl4 = {.data = 0};

    ao_ctrl3.data = register_read((uint32_t)&AO->ao_ctrl3);
    ao_ctrl4.data = register_read((uint32_t)&AO->ao_ctrl4);

    ao_ctrl4.b.timer_len = 1;
    ao_ctrl3.b.timer_en  = 0;

    register_write((uint32_t)&AO->ao_ctrl3, ao_ctrl3.data);
    register_write((uint32_t)&AO->ao_ctrl4, ao_ctrl4.data);
}

uint8_t pwr_manager_exti_vol_get(void)
{
    ao_ctrl3_u ao_ctrl3 = {.data = 0};

    ao_ctrl3.data = register_read((uint32_t)&AO->ao_ctrl3);

    return ao_ctrl3.b.ext_wakeup_type;
}

uint32_t pwr_manager_wakeup_source_get(void)
{
    wakeup_source_e     src      = WAKEUP_SOURCE_NONE;
    volatile ao_ctrl3_u ao_ctrl3 = {.data = 0};

    if (pwr_manager_wireless_mode_get()) {
        src |= WAKEUP_SOURCE_WIRELESS;
    }

    if (pwr_manager_timer_time_get()) {
        src |= WAKEUP_SOURCE_TIMER;
    }

    ao_ctrl3.data = register_read((uint32_t)&AO->ao_ctrl3);
    src |= ao_ctrl3.b.wakeup_src;

    return src;
}

uint32_t pwr_manager_timer_config(uint32_t time_ms)
{
    ao_ctrl3_u ao_ctrl3      = {.data = 0};
    uint32_t   clk32m_cnt    = 0;
    uint32_t   rccnt_per_sec = 0;
    uint32_t   timer_cnt     = 0;

    if (0 != rc32k_cal(100, &clk32m_cnt, &rccnt_per_sec)) {
        timer_cnt = 32768;
        return timer_cnt;
        // printf("rc32k cal fail\n");
    } else {
        // printf("timer_cnt:%lu\n", rccnt_per_sec);
    }

    // ao_ctrl3.b.timer_en = 0;
    timer_cnt           = (time_ms * rccnt_per_sec) / 1000;
    ao_ctrl3.data       = register_read((uint32_t)&AO->ao_ctrl3);
    ao_ctrl3.b.timer_en = 1; // must config to 1 because it's be read by "enter_sleep cmd" to confirm timer source
    register_write((uint32_t)&AO->ao_ctrl3, ao_ctrl3.data);

    return timer_cnt;
}

/**
 * @brief 设置定时时长，timer_len位宽32bit，1秒大约对应计数38400次，故最大定时时长约111848秒
 *
 * @param timer_cnt
 */
void pwr_manager_timer_enable(uint32_t timer_cnt)
{
    ao_ctrl3_u ao_ctrl3 = {.data = 0};
    ao_ctrl4_u ao_ctrl4 = {.data = 0};

    ao_ctrl3.data        = register_read((uint32_t)&AO->ao_ctrl3);
    ao_ctrl4.data        = register_read((uint32_t)&AO->ao_ctrl4);
    ao_ctrl4.b.timer_len = timer_cnt;
    ao_ctrl3.b.timer_en  = 1;
    register_write((uint32_t)&AO->ao_ctrl3, ao_ctrl3.data);
    register_write((uint32_t)&AO->ao_ctrl4, ao_ctrl4.data);
}

// ao_ctrl10 bit 0
void pwr_manager_start_mode_set(uint8_t enable)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    enable &= 0x01;
    register_write((uint32_t)&AO->ao_ctrl10, (ao_ctrl10.data & ~0x01) | enable);
}

// ao_ctrl10 bit[31:26] ao_ctrl11 bit[31:30]
void pwr_manager_wakeup_id_set(uint8_t id)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};
    ao_ctrl11_u ao_ctrl11 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);

    register_write((uint32_t)&AO->ao_ctrl10, ((ao_ctrl10.data & 0x03ffffff) | ((id & 0x3f) << 26)));
    register_write((uint32_t)&AO->ao_ctrl11, ((ao_ctrl11.data & 0x3fffffff) | (((id >> 6) & 0x03) << 30)));
}

// ao_ctrl10 bit[31:26] ao_ctrl11 bit[31:30]
uint8_t pwr_manager_wakeup_id_get(void)
{
    uint8_t     wakeup_id = 0;
    ao_ctrl10_u ao_ctrl10 = {.data = 0};
    ao_ctrl11_u ao_ctrl11 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);

    wakeup_id = (((ao_ctrl11.data >> 30) & 0x03) << 6) | ((ao_ctrl10.data >> 26) & 0x3f);

    return wakeup_id;
}

// ao_ctrl10 bit 4-24
void pwr_manager_wakeup_freq_set(uint32_t freq)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};

    freq /= 1000;
    freq &= 0x1FFFFF;
    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);

    ao_ctrl10.data &= ~0x1FFFFF0;
    ao_ctrl10.data |= (freq << 4);
    register_write((uint32_t)&AO->ao_ctrl10, ao_ctrl10.data);
}

// ao_ctrl10 bit 4-24
uint32_t pwr_manager_wakeup_freq_get(void)
{
    volatile union ao_ctrl10_u ao_ctrl10 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    return ((ao_ctrl10.data >> 4) & 0x1FFFFF) * 1000;
}

// ao_ctrl11 bit[26:0]
void pwr_manager_cadperiod_set(uint32_t period_ms)
{
    volatile ao_ctrl11_u ao_ctrl11 = {.data = 0};

    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);
    register_write((uint32_t)&AO->ao_ctrl11, ((ao_ctrl11.data & 0xf8000000) | (period_ms & 0x07ffffff)));
}

// ao_ctrl11 bit[26:0]
uint32_t pwr_manager_cadperiod_get(void)
{
    ao_ctrl11_u ao_ctrl11 = {.data = 0};

    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);

    return (ao_ctrl11.data & 0x07ffffff);
}

// ao_ctrl13 bit[31:0]
void pwr_manager_timer_time_set(uint32_t time_ms)
{
    volatile ao_ctrl13_u ao_ctrl13 = {.data = 0};

    ao_ctrl13.data = register_read((uint32_t)&AO->ao_ctrl13);
    ao_ctrl13.data = time_ms;
    register_write((uint32_t)&AO->ao_ctrl13, ao_ctrl13.data);
}

// ao_ctrl13 bit[31:0]
uint32_t pwr_manager_timer_time_get(void)
{
    ao_ctrl13_u ao_ctrl13 = {.data = 0};

    ao_ctrl13.data = register_read((uint32_t)&AO->ao_ctrl13);

    return ao_ctrl13.data;
}

void pwr_manager_wireless_mode_set(uint8_t mode)
{
    volatile ao_ctrl10_u ao_ctrl10 = {.data = 0};

    mode &= 0x07;

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    // [3:1]
    ao_ctrl10.data &= ~0x0E;
    ao_ctrl10.data |= (mode << 1);
    register_write((uint32_t)&AO->ao_ctrl10, ao_ctrl10.data);
}

uint8_t pwr_manager_wireless_mode_get(void)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);

    return (ao_ctrl10.data >> 1) & 0x07;
}

void pwr_manager_wakeup_vco_param_set(uint32_t tcode, uint32_t p_code, uint32_t aac)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);
    ao_ctrl12.data &= ~0xffff;
    ao_ctrl12.data |= tcode & 0x1F;
    ao_ctrl12.data |= (p_code & 0x7F) << 5;
    ao_ctrl12.data |= (aac & 0xf) << 12;
    register_write((uint32_t)&AO->ao_ctrl12, ao_ctrl12.data);
}

void pwr_manager_wakeup_bg_param_set(uint8_t ptat, uint8_t zt)
{
    ao_ctrl14_u ao_ctrl14 = {.data = 0};

    ao_ctrl14.data = register_read((uint32_t)&AO->ao_ctrl14);
    ao_ctrl14.data &= ~0x3FFF;            // Clear bits 0-13
    ao_ctrl14.data |= (ptat & 0x7F);      // Set bits 0-6 for ptat
    ao_ctrl14.data |= ((zt & 0x7F) << 7); // Set bits 7-13 for zt
    register_write((uint32_t)&AO->ao_ctrl14, ao_ctrl14.data);
}

void pwr_manager_wakeup_rf_cal_mode_set(uint32_t cal_mode)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    ao_ctrl10.data &= ~0x2000000;
    ao_ctrl10.data |= (cal_mode & 0x1) << 25;
    register_write((uint32_t)&AO->ao_ctrl10, ao_ctrl10.data);
}

uint32_t pwr_manager_wakeup_vco_tcode_get(void)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);
    return ao_ctrl12.data & 0x1F;
}

uint32_t pwr_manager_wakeup_vco_pcode_get(void)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);

    return (ao_ctrl12.data >> 5) & 0x7F;
}

uint32_t pwr_manager_wakeup_vco_aac_get(void)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);
    return (ao_ctrl12.data >> 12) & 0xF;
}

RAMCODE_SECTION uint32_t pwr_manager_wakeup_rf_cal_mode_get(void)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);

    return (ao_ctrl10.data >> 25) & 0x1;
}

void pwr_manager_wakeup_rc32k_count_set(uint32_t count)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);
    ao_ctrl12.data &= ~0xffff0000;
    ao_ctrl12.data |= (count & 0xFFFF) << 16;
    register_write((uint32_t)&AO->ao_ctrl12, ao_ctrl12.data);
}

uint32_t pwr_manager_wakeup_rc32k_count_get(void)
{
    ao_ctrl12_u ao_ctrl12 = {.data = 0};

    ao_ctrl12.data = register_read((uint32_t)&AO->ao_ctrl12);

    return (ao_ctrl12.data >> 16) & 0xFFFF;
}

/* it's about 20us after execute all the code */
void pwr_manager_sx_ldo_shutdown(void)
{
    volatile union s_RG_SX_EN_CTRL RG_SX_EN_CTRL = {.data = 0};

    RG_SX_EN_CTRL.data              = register_read((uint32_t)&RF->RG_SX_EN_CTRL);
    RG_SX_EN_CTRL.b.DA_SX_HF_LDO_EN = 0;
    RG_SX_EN_CTRL.b.DA_SX_LF_LDO_EN = 0;
    register_write((uint32_t)&RF->RG_SX_EN_CTRL, RG_SX_EN_CTRL.data);
    register_write((uint32_t)&RF->RG_TOP_CTRL, 0x00);
}

void pwr_manager_standby_mode(void)
{
    pwr_manager_sx_ldo_shutdown();
}

void pwr_manager_faststart_ctrl(faststart_ctrl_e ctrl)
{
    ao_ctrl0_u ao_ctrl0 = {.data = 0};

    if (FASTSTART_DIS_AO_1V2 == ctrl) {
        ao_ctrl0.data = 0x100166; // disable faststart + 1.2v
    } else if (FASTSTART_DIS_AO_1V0 == ctrl) {
        ao_ctrl0.data = 0x108166; // disable faststart + 1.0v
    } else if (FASTSTART_EN_AO_1V0 == ctrl) {
        ao_ctrl0.data = 0x1181A0; // enable faststart + 1.0v
    } else if (FASTSTART_EN_AO_1V2 == ctrl) {
        ao_ctrl0.data = 0x110130; // enable faststart + 1.2v
    }
    register_write((uint32_t)&AO->ao_ctrl0, ao_ctrl0.data);
}

/*
 * The complete sleep-entry tail must execute from SRAM. Once Flash enters deep
 * power-down, fetching code or a return address from XIP Flash is unsafe.
 */
static __NOINLINE RAMCODE_SECTION __attribute__((naked, noreturn)) void
pwr_manager_sleep_enter(void)
{
    /* Basic asm is required in a naked function so no compiler prologue is emitted. */
    __asm__ volatile(
        "csrci mstatus, 8\n"
        "call flash_deep_power_down\n"
        "li t0, 0xc30f0008\n"
        "lw t1, 0(t0)\n"
        "ori t1, t1, 1\n"
        "sw t1, 0(t0)\n"
        "li t0, 0xc30f0000\n"
        "li t1, 0x1181a0\n"
        "sw t1, 0(t0)\n"
        "li t0, 0xc3050034\n"
        "sw zero, 0(t0)\n"
        "1:\n"
        "nop\n"
        "j 1b\n");
}

void pwr_manager_sleep(uint32_t time_ms)
{
    uint32_t    time_sec          = 0;
    uint32_t    timer_cnt         = 0;
    uint32_t    timer_cnt_per_sec = 0;
    ao_ctrl11_u ao_ctrl11         = {.data = 0};

    if (time_ms) {
        timer_cnt_per_sec = pwr_manager_wakeup_rc32k_count_get();

        // 秒部分，对应的cnt
        time_sec = time_ms / 1000;
        if (time_sec) {
            timer_cnt = time_sec * timer_cnt_per_sec;
        }

        // 毫秒部分，对应的cnt
        time_ms = (time_ms - time_sec * 1000) % 1000;
        if (time_ms) {
            timer_cnt += (time_ms * timer_cnt_per_sec) / 1000;
        }
        pwr_manager_timer_enable(timer_cnt);
    }

    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);
    register_write((uint32_t)&AO->ao_ctrl11, (ao_ctrl11.data & (~(1 << 27)))); // 清除软复位操作记录，以便休眠醒来后能查询到正确的启动模式

    pwr_manager_sleep_enter();
}

void ao_wakeup_param_get(wakeup_config_t *wakeup_param)
{
    wakeup_param->wakeup_source = (wakeup_source_e)pwr_manager_wakeup_source_get();
    wakeup_param->wireless_mode = pwr_manager_wireless_mode_get();
    wakeup_param->period        = pwr_manager_cadperiod_get();
    wakeup_param->freq          = pwr_manager_wakeup_freq_get();
    wakeup_param->wakeup_id     = pwr_manager_wakeup_id_get();
    wakeup_param->timer_time    = pwr_manager_timer_time_get();
    wakeup_param->io_level      = (exti_io_level_e)pwr_manager_exti_vol_get();
}

void ao_wakeup_param_set(wakeup_config_t *wakeup_param)
{
    pwr_manager_cadperiod_set(0);
    pwr_manager_wireless_mode_set(0);
    pwr_manager_exti_wakeup_disable(0xff);
    pwr_manager_timer_wakeup_disable();
    pwr_manager_start_mode_set(0);

    if (wakeup_param->wakeup_source & 0xff) { // EXTI 0~7
        pwr_manager_exti_wakeup_enable(wakeup_param->io_level, wakeup_param->wakeup_source & 0xff);
    }

    if (wakeup_param->wakeup_source & WAKEUP_SOURCE_TIMER) {
        pwr_manager_cadperiod_set(wakeup_param->timer_time);
    } else if (wakeup_param->wakeup_source & WAKEUP_SOURCE_WIRELESS) {
        pwr_manager_wakeup_freq_set(wakeup_param->freq);
        pwr_manager_wakeup_id_set(wakeup_param->wakeup_id);
        pwr_manager_wireless_mode_set(wakeup_param->wireless_mode);
        pwr_manager_cadperiod_set(wakeup_param->period);
        pwr_manager_start_mode_set(1);
    }
}
