#ifndef __CLOCK_H__
#define __CLOCK_H__

#include <stdint.h>

#define CRYSTAL_CLOCK	(32000000)

enum clk_sel_e {
	CLK_RC32K,
	CLK_XOSC32K,
	AO_CLK_MAX
};

uint32_t sysclk_get(void);
void sysclk_set(uint32_t sysclk_mhz);
int rc32k_cal(uint32_t rc_count, uint32_t *clk32m_cnt, uint32_t *rccnt_per_sec);
int xosc32k_cfg(uint32_t xosc_count, uint32_t *clk32m_cnt, uint32_t *xosccnt_per_sec);

#endif
