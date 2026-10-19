
#include "clock.h"
#include "tk8620_soc.h"

uint32_t sysclk_get(void)
{
    sys_ctrl8_u sys_ctrl8 = {.data = 0};

    sys_ctrl8.data = register_read((uint32_t)&SYSCTRL->sys_ctrl8);

    /* 32M / (clk_div_bus + 1) */
    return CRYSTAL_CLOCK / (sys_ctrl8.b.clk_div_bus + 1);
}

/* sysclk = 32M / (clk_div_bus + 1) */
void sysclk_set(uint32_t sysclk_mhz)
{
    sys_ctrl8_u sys_ctrl8 = {.data = 0};
    uint8_t     div       = 0;

    div                     = (32 / sysclk_mhz) - 1;
    sys_ctrl8.data          = register_read((uint32_t)&SYSCTRL->sys_ctrl8);
    sys_ctrl8.b.clk_div_bus = div;
    register_write((uint32_t)&SYSCTRL->sys_ctrl8, sys_ctrl8.data);
}

int rc32k_cal(uint32_t rc_count, uint32_t *clk32m_cnt, uint32_t *rccnt_per_sec)
{
    ao_ctrl7_u   ao_ctrl7     = {.data = 0};
    ao_ctrl9_u   ao_ctrl9     = {.data = 0};
    sys_ctrl7_u  sys_ctrl7    = {.data = 0};
    sys_ctrl15_u sys_ctrl15   = {.data = 0};
    sys_ob1_u    sys_ob1      = {.data = 0};
    float        rc_cal_ratio = 1.0;

    if (!clk32m_cnt || !rccnt_per_sec) {
        return -1;
    }

    ao_ctrl7.data        = register_read((uint32_t)&AO->ao_ctrl7);
    ao_ctrl7.b.rx32k_sel = CLK_RC32K; // 0: rc32k,   1: xosc32k
    register_write((uint32_t)&AO->ao_ctrl7, ao_ctrl7.data);

    ao_ctrl9.data                    = register_read((uint32_t)&AO->ao_ctrl9);
    ao_ctrl9.b.DA_RCO32K_FINE_TRIM   = 0x10;
    ao_ctrl9.b.DA_RCO32K_COARSE_TRIM = 0x8;
    register_write((uint32_t)&AO->ao_ctrl9, ao_ctrl9.data);

    /* measure RC 32k by io 6 */
    sys_ctrl7.data           = register_read((uint32_t)&SYSCTRL->sys_ctrl7);
    sys_ctrl7.b.clk_sel_ckoa = 2;
    sys_ctrl7.b.clk_sel_mclk = 0;
    sys_ctrl7.b.clk_out_en   = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl7, sys_ctrl7.data);
    // iomux_set(REG_TYPE_SOC, PIN_A6, IOMUX_JTAG_OR_CLKOUT); // cannot use io 6 to monitor transceiver waveforms

    sys_ctrl15.data          = register_read((uint32_t)&SYSCTRL->sys_ctrl15);
    sys_ctrl15.b.rccal_timer = rc_count & 0xfffff;
    sys_ctrl15.b.rccal_en    = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl15, sys_ctrl15.data);
    delay_us(10); // due to sys_ob1.b.rccal_done default vaue is 1
    do {
        sys_ob1.data = register_read((uint32_t)&SYSCTRL->sys_ob1);
    } while (!sys_ob1.b.rccal_done);
    sys_ctrl15.b.rccal_en = 0;
    register_write((uint32_t)&SYSCTRL->sys_ctrl15, sys_ctrl15.data);

    /* always count crystal clock(32M) no matter what bus div is */
    *clk32m_cnt = register_read((uint32_t)&SYSCTRL->sys_ob2);

    if (*clk32m_cnt) {
        rc_cal_ratio = (float)*clk32m_cnt / rc_count;
    }

    *rccnt_per_sec = CRYSTAL_CLOCK / rc_cal_ratio;
    return 0;
}

int xosc32k_cfg(uint32_t xosc_count, uint32_t *clk32m_cnt, uint32_t *xosccnt_per_sec)
{
    sys_ctrl7_u  sys_ctrl7      = {.data = 0};
    sys_ctrl15_u sys_ctrl15     = {.data = 0};
    ao_ctrl7_u   ao_ctrl7       = {.data = 0};
    ao_ctrl9_u   ao_ctrl9       = {.data = 0};
    sys_ob1_u    sys_ob1        = {.data = 0};
    float        xosc_cal_ratio = 1.0f;

    if (!clk32m_cnt || !xosccnt_per_sec) {
        return -1;
    }

    /* measure RC 32k by io 6 */
    sys_ctrl7.data           = register_read((uint32_t)&SYSCTRL->sys_ctrl7);
    sys_ctrl7.b.clk_sel_ckoa = 2;
    sys_ctrl7.b.clk_sel_mclk = 0;
    sys_ctrl7.b.clk_out_en   = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl7, sys_ctrl7.data);
    iomux_set(GPIO_PIN_A6, IOMUX_JTAG_OR_CLKOUT);

    ao_ctrl7.data        = register_read((uint32_t)&AO->ao_ctrl7);
    ao_ctrl7.b.rx32k_sel = CLK_XOSC32K;
    register_write((uint32_t)&AO->ao_ctrl7, ao_ctrl7.data);

    ao_ctrl9.data                  = register_read((uint32_t)&AO->ao_ctrl9);
    ao_ctrl9.b.RG_OSC32K_BIAS_TRIM = 7;
    /* duty cycle */
    ao_ctrl9.b.RG_OSD32K_CURRENT_CTRL = 0x80;
    ao_ctrl9.b.RG_OSC32K_EN           = 1;
    register_write((uint32_t)&AO->ao_ctrl9, ao_ctrl9.data);

    sys_ctrl15.data          = register_read((uint32_t)&SYSCTRL->sys_ctrl15);
    sys_ctrl15.b.rccal_timer = xosc_count & 0xfffff;
    sys_ctrl15.b.rccal_en    = 1;
    register_write((uint32_t)&SYSCTRL->sys_ctrl15, sys_ctrl15.data);
    delay_ms(10); // due to sys_ob1.b.rccal_done default vaue is 1
    do {
        sys_ob1.data = register_read((uint32_t)&SYSCTRL->sys_ob1);
    } while (!sys_ob1.b.rccal_done);
    sys_ctrl15.b.rccal_en = 0;
    register_write((uint32_t)&SYSCTRL->sys_ctrl15, sys_ctrl15.data);

    /* always count crystal clock(32M) no matter what bus div is */
    *clk32m_cnt = register_read((uint32_t)&SYSCTRL->sys_ob2);
    if (*clk32m_cnt) {
        xosc_cal_ratio = (float)*clk32m_cnt / xosc_count;
    }

    *xosccnt_per_sec = CRYSTAL_CLOCK / xosc_cal_ratio;

    return 0;
}
