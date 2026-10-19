/**
 * @file         tk8620.h
 * @brief        Device Peripheral Access Layer Header File.
 * @version      v0.1
 * @author       ping.li (ping.li@taolink-tech.com)
 * @date         2023-04-21
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * Change Logs:
 * Date           Author          Notes
 * 2023-04-21     ping.li         first implementation
 */

#ifndef __TK8620_H__
#define __TK8620_H__

/**
 * @brief TK8620 Interrupt Number Definition.
 *
 */
typedef enum IRQn {
    /* =======================================  Nuclei Core Specific Interrupt Numbers  ======================================== */

    Reserved0_IRQn  = 0,  /*!<  Internal reserved */
    Reserved1_IRQn  = 1,  /*!<  Internal reserved */
    Reserved2_IRQn  = 2,  /*!<  Internal reserved */
    SysTimerSW_IRQn = 3,  /*!<  System Timer SW interrupt */
    Reserved3_IRQn  = 4,  /*!<  Internal reserved */
    Reserved4_IRQn  = 5,  /*!<  Internal reserved */
    Reserved5_IRQn  = 6,  /*!<  Internal reserved */
    SysTimer_IRQn   = 7,  /*!<  System Timer Interrupt */
    Reserved6_IRQn  = 8,  /*!<  Internal reserved */
    Reserved7_IRQn  = 9,  /*!<  Internal reserved */
    Reserved8_IRQn  = 10, /*!<  Internal reserved */
    Reserved9_IRQn  = 11, /*!<  Internal reserved */
    Reserved10_IRQn = 12, /*!<  Internal reserved */
    Reserved11_IRQn = 13, /*!<  Internal reserved */
    Reserved12_IRQn = 14, /*!<  Internal reserved */
    Reserved13_IRQn = 15, /*!<  Internal reserved */
    Reserved14_IRQn = 16, /*!<  Internal reserved */
    BusError_IRQn   = 17, /*!<  Bus Error interrupt */
    PerfMon_IRQn    = 18, /*!<  Performance Monitor */
    /* =======================================  TK8620 specific Interrupt Numbers  ======================================== */
    WDT_IRQn         = 19, /* Watchdog Timer Interrupt */
    TIMER0_IRQn      = 20,
    TIMER1_IRQn      = 21,
    TIMER2_IRQn      = 22,
    TIMER3_IRQn      = 23,
    RSVED1_IRQn      = 24,
    PTC0_IRQn        = 25,
    PTC1_IRQn        = 26,
    PTC2_IRQn        = 27,
    PTC3_IRQn        = 28,
    RSVED2_IRQn      = 29,
    UART0_IRQn       = 30,
    RSVED3_IRQn      = 31,
    SPI0_IRQn        = 32,
    RSVED4_IRQn      = 33,
    UART_WAKEUP_IRQn = 34,
    QSPI_IRQn        = 35,
    I2C0_IRQn        = 36,
    RSVED5_IRQn      = 37,
    RTC_IRQn         = 38,
    GPIO_IRQn        = 39,
    EXTI0_IRQn       = 40,
    EXTI1_IRQn       = 41,
    EXTI2_IRQn       = 42,
    EXTI3_IRQn       = 43,
    EXTI4_IRQn       = 44,
    EXTI5_IRQn       = 45,
    EXTI6_IRQn       = 46,
    EXTI7_IRQn       = 47,
    BBU_IRQn         = 48,
    RSVED6_IRQn      = 50,
    SOC_INT_MAX,
} IRQn_Type;

/* =========================================================================================================================== */
/* ================                                  Exception Code Definition                                ================ */
/* =========================================================================================================================== */

typedef enum EXCn {
    /* =======================================  Nuclei N/NX Specific Exception Code  ======================================== */
    InsUnalign_EXCn    = 0,     /*!<  Instruction address misaligned */
    InsAccFault_EXCn   = 1,     /*!<  Instruction access fault */
    IlleIns_EXCn       = 2,     /*!<  Illegal instruction */
    Break_EXCn         = 3,     /*!<  Beakpoint */
    LdAddrUnalign_EXCn = 4,     /*!<  Load address misaligned */
    LdFault_EXCn       = 5,     /*!<  Load access fault */
    StAddrUnalign_EXCn = 6,     /*!<  Store or AMO address misaligned */
    StAccessFault_EXCn = 7,     /*!<  Store or AMO access fault */
    UmodeEcall_EXCn    = 8,     /*!<  Environment call from User mode */
    MmodeEcall_EXCn    = 11,    /*!<  Environment call from Machine mode */
    NMI_EXCn           = 0xfff, /*!<  NMI interrupt*/
} EXCn_Type;

#define __NOINLINE             __attribute__((noinline))
#define RAMCODE_SECTION        __attribute__((section(".ram_code")))
#define CODE_BACK_SECTION      __attribute__((section(".code_backup")))

/* =========================================================================================================================== */
/* ================                           Processor and Core Peripheral Section                           ================ */
/* =========================================================================================================================== */

/* ===========================  Configuration of the Nuclei N/NX Processor and Core Peripherals  =========================== */

/* 		 define the correct core revision
 *       __NUCLEI_N_REV if your device is a Nuclei-N Class device
 *       __NUCLEI_NX_REV if your device is a Nuclei-NX Class device
 */
#define __NUCLEI_N_REV         0x0100 /*!< Core Revision r1p0 */

/* ToDo: define the correct core features for the nuclei_soc */
#define __ECLIC_PRESENT        1            /*!< Set to 1 if ECLIC is present */
#define __ECLIC_BASEADDR       0xD2000000UL /*!< Set to ECLIC baseaddr of your device */

#define __ECLIC_INTCTLBITS     3            /*!< Set to 1 - 8, the number of hardware bits are actually implemented in the clicintctl registers. */
#define __ECLIC_INTNUM         86           /*!< Set to 1 - 1005, the external interrupt number of ECLIC Unit */
#define __SYSTIMER_PRESENT     1            /*!< Set to 1 if System Timer is present */
#define __SYSTIMER_BASEADDR    0xD1000000UL /*!< Set to SysTimer baseaddr of your device */

/*!< Set to 0, 1, or 2, 0 not present, 1 single floating point unit present, 2 double floating point unit present */
#define __FPU_PRESENT          0

#define __DSP_PRESENT          0 /*!< Set to 1 if DSP is present */
#define __PMP_PRESENT          1 /*!< Set to 1 if PMP is present */
#define __PMP_ENTRY_NUM        8 /*!< Set to 8 or 16, the number of PMP entries */
#define __ICACHE_PRESENT       0 /*!< Set to 1 if I-Cache is present */
#define __DCACHE_PRESENT       0 /*!< Set to 1 if D-Cache is present */
#define __Vendor_SysTickConfig 0 /*!< Set to 1 if different SysTick Config is used */
#define __Vendor_EXCEPTION     0 /*!< Set to 1 if vendor exception hander is present */
/**
 * @}
 */

#include "nmsis_core.h"
#include "system_tk8620.h" /*!< TK8620 System Initialization file */
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ========================================  Start of section using anonymous unions  ======================================== */
#if defined(__GNUC__)
/* anonymous unions are enabled by default */
#else
#warning Not supported compiler type
#endif

#include "reg_ao.h"
#include "reg_bbu.h"
#include "reg_efuse.h"
#include "reg_exti.h"
#include "reg_gpio.h"
#include "reg_ptc.h"
#include "reg_qspi.h"
#include "reg_rf.h"
#include "reg_i2c.h"
#include "reg_rtc.h"
#include "reg_spi.h"
#include "reg_sysctrl.h"
#include "reg_timer.h"
#include "reg_uart.h"
#include "reg_wdt.h"

/* register base address */
#define QSPI_DAC_BASE   (0xc2000000)
#define TIMER_BASE      (0xc3000000)
#define RTC_BASE        (0xc3010000)
#define WDT_BASE        (0xc3020000)
#define GPIO_BASE       (0xc3030000)
#define PTC_BASE        (0xc3040000)
#define SYSCTRL_BASE    (0xc3050000)
#define EXTI_BASE       (0xc3060000)
#define SPI_BASE        (0xc3070000)
#define UART_BASE       (0xc3090000)
#define I2C_BASE        (0xc30a0000)
#define QSPI_BASE       (0xc30b0000)
#define EFUSE_BASE      (0xc30c0000)
#define BBU_BASE        (0xc30d2000)
#define RF_BASE         (0xc30e0000)
#define AO_BASE         (0xc30f0000)

#define BBU_RX_TOP      (BBU_BASE + 0x000)
#define BBU_RX_AGC      (BBU_BASE + 0x400)
#define BBU_TX_TOP      (BBU_BASE + 0x800)
#define BBU_MAC_TOP     (BBU_BASE + 0xc00)

#define BBU_RXBUF0_BASE (BBU_MAC_TOP + 0x80) // 64 Bytes
#define BBU_RXBUF1_BASE (BBU_MAC_TOP + 0x100)
#define BBU_TXBUF0_BASE (BBU_MAC_TOP + 0x180)
#define BBU_TXBUF1_BASE (BBU_MAC_TOP + 0x200)

/*!< TIMER */
#define TIMER0_BASE     (TIMER_BASE + 0x0000U)
#define TIMER1_BASE     (TIMER_BASE + 0x0020U)
#define TIMER2_BASE     (TIMER_BASE + 0x0040U)
#define TIMER3_BASE     (TIMER_BASE + 0x0060U)

/*!< PTC */
#define PTC0_BASE       (PTC_BASE + 0x0000U)
#define PTC1_BASE       (PTC_BASE + 0x0010U)
#define PTC2_BASE       (PTC_BASE + 0x0020U)
#define PTC3_BASE       (PTC_BASE + 0x0030U)

/** @addtogroup Peripheral_declaration
 * @{
 */
#define TIMER0          ((timer_module_t *)TIMER0_BASE)
#define TIMER1          ((timer_module_t *)TIMER1_BASE)
#define TIMER2          ((timer_module_t *)TIMER2_BASE)
#define TIMER3          ((timer_module_t *)TIMER3_BASE)

#define PTC0            ((ptc_module_t *)PTC0_BASE)
#define PTC1            ((ptc_module_t *)PTC1_BASE)
#define PTC2            ((ptc_module_t *)PTC2_BASE)
#define PTC3            ((ptc_module_t *)PTC3_BASE)

#define RTC             ((rtc_module_t *)RTC_BASE)
#define WDT             ((wdt_module_t *)WDT_BASE)
#define GPIOA           ((gpio_module_t *)GPIO_BASE)
#define EXTI            ((exti_module_t *)EXTI_BASE)
#define SPI0            ((spi_module_t *)SPI_BASE)
#define UART0           ((uart_module_t *)UART_BASE)
#define I2C0            ((i2c_module_t *)I2C_BASE)
#define QSPI            ((qspi_module_t *)QSPI_BASE)

#define SYSCTRL         ((sysctrl_module_t *)SYSCTRL_BASE)
#define AO              ((ao_module_t *)AO_BASE)
#define EFUSE           ((efuse_module_t *)EFUSE_BASE)

#define RF              ((rf_module_t *)RF_BASE)
#define BBU_RXTOP       ((bbu_rxtop_module_t *)BBU_RX_TOP)
#define BBU_RXAGC       ((bbu_rxagc_module_t *)BBU_RX_AGC)
#define BBU_TXTOP       ((bbu_txtop_module_t *)BBU_TX_TOP)
#define BBU_MAC         ((bbu_mac_module_t *)BBU_MAC_TOP)

__STATIC_INLINE RAMCODE_SECTION void register_write(uint32_t addr, uint32_t data)
{
    *(volatile uint32_t *)(addr) = data;
}

__STATIC_INLINE RAMCODE_SECTION uint32_t register_read(uint32_t addr)
{
    return *(volatile uint32_t *)(addr);
}

#endif
