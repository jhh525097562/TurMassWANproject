/*
 * Copyright (c) 2019 Taolink Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
/******************************************************************************
 * \file     startup_gd32vf103.S
 * \brief    NMSIS Nuclei N/NX Class Core based Core Device Startup File for
 *  Device gd32vf103
 * \version  V1.00
 * \date     21 Nov 2019
 *
 *
 ******************************************************************************/

#include "riscv_encoding.h"

.macro DECLARE_INT_HANDLER  INT_HDL_NAME
#if defined(__riscv_xlen) && (__riscv_xlen == 32)
    .word \INT_HDL_NAME
#else
    .dword \INT_HDL_NAME
#endif
.endm

    /*
     * Put the interrupt vectors in this section according to the run mode:
     * FlashXIP: .vtable
     * ILM: .vtable
     * Flash: .vtable_ilm
     */
#if defined(DOWNLOAD_MODE) && (DOWNLOAD_MODE == DOWNLOAD_MODE_FLASH)
    .section .vtable_ilm
#else
    .section .vtable
#endif

    .weak  eclic_msip_handler
    .weak  systick_handler
    .weak  eclic_bwei_handler
    .weak  eclic_pmovi_handler
    .weak  wdt_irq_handler
    .weak  tim0_irq_handler
    .weak  tim1_irq_handler
    .weak  tim2_irq_handler
    .weak  tim3_irq_handler
    .weak  phy_irq_handler
    .weak  ptc0_irq_handler
    .weak  ptc1_irq_handler
    .weak  ptc2_irq_handler
    .weak  ptc3_irq_handler
    .weak  uart_irq_handler
    .weak  rtc_irq_handler


/* MTVT寄存器用于保存ECLIC中断向量表的基地址，此基地址至少为64byte对齐。通常可以将mtvt寄存器设置为整个代码段的起始位置。 */
/* 为了提升性能减少硬件门数，硬件根据实际实现的中断个数来决定MTVT的对齐方式。 */
/* 中断个数  MTVT对齐方式 */
/* 0~16     64byte */
/* 17~32    128byte */
/* 33~64    256byte */
/* 65~128   512byte */
    .globl vector_base
vector_base:
#if defined(DOWNLOAD_MODE) && (DOWNLOAD_MODE != DOWNLOAD_MODE_FLASH)
    // j _start                                                /* 0: Reserved, Jump to _start when reset for ILM/FlashXIP mode.*/
    addi x0,x0,0
    .align LOG_REGBYTES                                     /*    Need to align 4 byte for RV32, 8 Byte for RV64 */
#else
    DECLARE_INT_HANDLER     default_intexc_handler          /* 0: Reserved, default handler for Flash download mode */
#endif
    DECLARE_INT_HANDLER     default_intexc_handler          /* 1: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 2: Reserved */
    DECLARE_INT_HANDLER     eclic_msip_handler              /* 3: Machine software interrupt */

    DECLARE_INT_HANDLER     default_intexc_handler          /* 4: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 5: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 6: Reserved */
    DECLARE_INT_HANDLER     systick_handler                 /* 7: Machine timer interrupt */

    DECLARE_INT_HANDLER     default_intexc_handler          /* 8: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 9: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 10: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 11: Reserved */

    DECLARE_INT_HANDLER     default_intexc_handler          /* 12: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 13: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 14: Reserved */
    DECLARE_INT_HANDLER     default_intexc_handler          /* 15: Reserved */

    DECLARE_INT_HANDLER     default_intexc_handler          /* 16: Reserved */
    DECLARE_INT_HANDLER     eclic_bwei_handler              /* 17: Bus Error interrupt */
    DECLARE_INT_HANDLER     eclic_pmovi_handler             /* 18: Performance Monitor */

    DECLARE_INT_HANDLER     wdt_irq_handler
    DECLARE_INT_HANDLER     tim0_irq_handler                /* 20 */
    DECLARE_INT_HANDLER     tim1_irq_handler
    DECLARE_INT_HANDLER     tim2_irq_handler
    DECLARE_INT_HANDLER     tim3_irq_handler
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     ptc0_irq_handler                /* 25 */
    DECLARE_INT_HANDLER     ptc1_irq_handler
    DECLARE_INT_HANDLER     ptc2_irq_handler
    DECLARE_INT_HANDLER     ptc3_irq_handler
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     uart_irq_handler                /* 30 */
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     0 
    DECLARE_INT_HANDLER     0                               /* 35 */
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     rtc_irq_handler
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     exti0_irq_handler               /* 40 */
    DECLARE_INT_HANDLER     exti1_irq_handler
    DECLARE_INT_HANDLER     exti2_irq_handler
    DECLARE_INT_HANDLER     exti3_irq_handler
    DECLARE_INT_HANDLER     exti4_irq_handler
    DECLARE_INT_HANDLER     exti5_irq_handler               /* 45 */
    DECLARE_INT_HANDLER     exti6_irq_handler
    DECLARE_INT_HANDLER     exti7_irq_handler
    DECLARE_INT_HANDLER     phy_irq_handler
    DECLARE_INT_HANDLER     0
    DECLARE_INT_HANDLER     0                               /* 50 */

    .section .init

    .globl _start
    .type _start,@function

/**
 * Reset Handler called on controller reset
 */
_start:

    /* change QSPI clock to 16MHz, 0xc30b0000[22:19]: QSPI bandrate,0=16MHz
     * NOTE: have to put the following code at the first of the code
     */
    lui t0, 0xc30b0 // QSPI base address
    addi t0, t0, 0x0
    lw t1, 0(t0)
    li t2,0xff87ffff
    and t1, t1, t2
    sw t1, 0(t0)

    /* 延时，等待qspi稳定后，再运行 */
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop
    nop

    /* ===== Startup Stage 1 ===== */
    /* Disable Global Interrupt */
    csrc CSR_MSTATUS, MSTATUS_MIE
    /* Jump to logical address first to ensure correct operation of RAM region  */
    la      a0, _start
    li      a1, 1
    slli    a1, a1, 29
    bleu    a1, a0, _start0800
    srli    a1, a1, 2
    bleu    a1, a0, _start0800
    la      a0, _start0800
    //add     a0, a0, a1
    jr      a0

_start0800:
    /* Initialize GP and Stack Pointer SP */
    .option push
    .option norelax
    la gp, __global_pointer$

    .option pop
    la sp, _sp

    /*
     * Set the the NMI base mnvec to share
     * with mtvec by setting CSR_MMISC_CTL
     * bit 9 NMI_CAUSE_FFF to 1
     */
    li t0, MMISC_CTL_NMI_CAUSE_FFF
    csrs CSR_MMISC_CTL, t0

    /*
     * Intialize ECLIC vector interrupt
     * base address mtvt to vector_base
     */
    la t0, vector_base
    csrw CSR_MTVT, t0

    /*
     * Set ECLIC non-vector entry to be controlled
     * by mtvt2 CSR register.
     * Intialize ECLIC non-vector interrupt
     * base address mtvt2 to irq_entry.
     */
    la t0, irq_entry
    csrw CSR_MTVT2, t0
    csrs CSR_MTVT2, 0x1

    /*
     * Set Exception Entry MTVEC to exc_entry
     * Due to settings above, Exception and NMI
     * will share common entry.
     */
    la t0, exc_entry
    csrw CSR_MTVEC, t0

    /* Set the interrupt processing mode to ECLIC mode */
    li t0, 0x3f
    csrc CSR_MTVEC, t0
    csrs CSR_MTVEC, 0x3

    /* ===== Startup Stage 2 ===== */

#ifdef __riscv_flen
    /* Enable FPU */
    li t0, MSTATUS_FS
    csrs mstatus, t0
    csrw fcsr, x0
#endif
    /* Enable mcycle and minstret counter */
    csrci CSR_MCOUNTINHIBIT, 0x5

    /* Load ram_code section */
    la a0, _idata_lma
    la a1, _idata
    la a2, _eidata
    bgeu a1, a2, 2f
1:
    lw t0, (a0)
    sw t0, (a1)
    addi a0, a0, 4
    addi a1, a1, 4
    bltu a1, a2, 1b

2:
    //li a0, 4 // flash read type
    //li a1, 1 // flash write type
    //call flash_drv_enter_quad_mode
    /* Load data section */
    la a0, _data_lma
    la a1, _data
    la a2, _edata
    bgeu a1, a2, 2f
1:
    lw t0, (a0)
    sw t0, (a1)
    addi a0, a0, 4
    addi a1, a1, 4
    bltu a1, a2, 1b
2:
    /* Clear bss section */
    la a0, __bss_start
    la a1, _end
    bgeu a0, a1, 2f
1:
    sw zero, (a0)
    addi a0, a0, 4
    bltu a0, a1, 1b
2:
	/* init stack for stack usage check */
	la a0, _heap_end
	la a1, _sp
	bgeu a0, a1, 2f
	lui t0, 0x51525
	addi t0, t0, 0x251
1:
    sw t0, (a0)
    addi a0, a0, 4
    bltu a0, a1, 1b
2:
    /* do pre-init steps before main */
    call _premain_init
    /* ===== Call Main Function  ===== */
    /* argc = argv = 0 */
    li a0, 0
    li a1, 0

#ifdef RTOS_RTTHREAD
    // Call entry function when using RT-Thread
    call entry
#else
    call main
#endif
    /* do post-main steps after main */
    call _postmain_fini

1:
    j 1b
