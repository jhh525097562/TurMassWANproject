/**
 * @file tk8620_conf.h
 * @version v1.0.0
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 */
#ifndef __TK8620_CONF_H__
#define __TK8620_CONF_H__

/* ---------------------------- Module Selection ---------------------------- */


#define	DRIVER_MODULE_ENABLED_EXTI
#define	DRIVER_MODULE_ENABLED_GPIO
#define	DRIVER_MODULE_ENABLED_I2C
#define	DRIVER_MODULE_ENABLED_RTC
#define	DRIVER_MODULE_ENABLED_SPI
#define	DRIVER_MODULE_ENABLED_TIMER
#define DRIVER_MODULE_ENABLED_PTC
#define	DRIVER_MODULE_ENABLED_UART
#define DRIVER_MODULE_ENABLED_WDT
#define DRIVER_MODULE_ENABLED_MISC
#define DRIVER_MODULE_ENABLED_AO_RETENTION
#define DRIVER_MODULE_ENABLED_EFUSE

/* -------------------------- Module's Header File -------------------------- */
#include "eclic_hal.h"
#include "flash_hal.h"
#include "sysctrl_hal.h"

#ifdef	DRIVER_MODULE_ENABLED_EXTI
	#include "exti_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_EXTI */

#ifdef	DRIVER_MODULE_ENABLED_GPIO
	#include "gpio_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_GPIO */

#ifdef	DRIVER_MODULE_ENABLED_I2C
	#include "i2c_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_I2C */

#ifdef	DRIVER_MODULE_ENABLED_RTC
	#include "rtc_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_RTC */

#ifdef	DRIVER_MODULE_ENABLED_SPI
	#include "spi_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_SPI */

#ifdef	DRIVER_MODULE_ENABLED_TIMER
	#include "timer_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_TIMER */

#ifdef	DRIVER_MODULE_ENABLED_PTC
	#include "pwm_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_PTC */

#ifdef	DRIVER_MODULE_ENABLED_UART
	#include "uart_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_UART */

#ifdef	DRIVER_MODULE_ENABLED_WDT
	#include "wdt_hal.h"
#endif	/* DRIVER_MODULE_ENABLED_WDT */

#ifdef   DRIVER_MODULE_ENABLED_MISC
	#include "misc.h"
#endif /* DRIVER_MODULE_ENABLED_MISC */

#ifdef   DRIVER_MODULE_ENABLED_AO_RETENTION
	#include "ao_retention.h"
#endif /* DRIVER_MODULE_ENABLED_AO_RETENTION */

#ifdef   DRIVER_MODULE_ENABLED_EFUSE
	#include "efuse_hal.h"
#endif /* DRIVER_MODULE_ENABLED_EFUSE */

/* Uncomment the line below to expanse the "assert_param" macro in the
   Standard Peripheral Library drivers code */
#define USE_FULL_ASSERT    1

#ifdef USE_FULL_ASSERT

/**
 * @brief  The assert_param macro is used for function's parameters check.
 * @param expr If expr is false, it calls assert_failed function which reports
 *         the name of the source file and the source line number of the call
 *         that failed. If expr is true, it returns no value.
 */
#define assert_param(expr) ((expr) ? (void)0 : assert_failed((const uint8_t*)#expr, (const uint8_t*)__FILE__, __LINE__))

void assert_failed(const uint8_t* expr, const uint8_t* file, uint32_t line);
#else
#define assert_param(expr) ((void) 0)
#endif /* USE_FULL_ASSERT */

#define __get_PRIMASK()                                                     \
        rv_csr_t __mcause = __RV_CSR_READ(CSR_MCAUSE);                      \
        rv_csr_t __mepc = __RV_CSR_READ(CSR_MEPC);                          \
        rv_csr_t __msubm = __RV_CSR_READ(CSR_MSUBM);                        \
        rv_csr_t __mstatus = __RV_CSR_READ(CSR_MSTATUS);

#define __set_PRIMASK()                                                     \
        __RV_CSR_WRITE(CSR_MSUBM, __msubm);                                 \
        __RV_CSR_WRITE(CSR_MEPC, __mepc);                                   \
        __RV_CSR_WRITE(CSR_MCAUSE, __mcause);                               \
        __RV_CSR_WRITE(CSR_MSTATUS, __mstatus);

#define BACKUP_PRIMASK() __get_PRIMASK()
#define DISABLE_IRQ() __disable_irq()
#define ENABLE_IRQ() __enable_irq()
#define RESTORE_PRIMASK() __set_PRIMASK()


#define CRITICAL_SECTION_BEGIN()   __get_PRIMASK();\
                                    __disable_irq()
#define CRITICAL_SECTION_END() __set_PRIMASK()

#endif /* __CM32M4xxR_CONF_H__ */
