#ifndef __REG_AO__
#define __REG_AO__

typedef union ao_ctrl0 {
    uint32_t data;
    struct {
        uint32_t pwron_para          : 8;
        uint32_t dbg_en              : 1;
        uint32_t reserved0           : 3;
        uint32_t RG_VDD12SEL         : 2;
        uint32_t RG_LPLDOSEL         : 2;
        uint32_t osc32m_faststart_en : 1;
        uint32_t reserved1           : 3;
        uint32_t faststart_manual    : 1;
        uint32_t reserved2           : 11;
    } b;
} ao_ctrl0_u;

typedef union ao_ctrl1 {
    uint32_t data;
    struct {
        uint32_t chip_mode        : 1;
        uint32_t reserved0        : 3;
        uint32_t chip_mode_manual : 1;
        uint32_t reserved1        : 27;
    } b;
} ao_ctrl1_u;

typedef union ao_ctrl2 {
    uint32_t data;
    struct {
        uint32_t sleep_en  : 1;
        uint32_t reserved0 : 3;
        uint32_t filt_div  : 2;
        uint32_t reserved1 : 26;
    } b;
} ao_ctrl2_u;

typedef union ao_ctrl3 {
    uint32_t data;
    struct {
        uint32_t wakeup_src      : 8;
        uint32_t reserved0       : 4;
        uint32_t ext_wakeup_type : 1;
        uint32_t reserved1       : 3;
        uint32_t timer_en        : 1;
        uint32_t reserved2       : 3;
        uint32_t RG_PMU_REV      : 8;
        uint32_t reserved3       : 4;
    } b;
} ao_ctrl3_u;

typedef union ao_ctrl4 {
    uint32_t data;
    struct {
        uint32_t timer_len : 32;
    } b;
} ao_ctrl4_u;

typedef union ao_ctrl5 {
    uint32_t data;
    struct {
        uint32_t gpio_pu   : 8;
        uint32_t gpio_pd   : 8;
        uint32_t gpio_i    : 8;
        uint32_t reserved0 : 8;
    } b;
} ao_ctrl5_u;

typedef union ao_ctrl6 {
    uint32_t data;
    struct {
        uint32_t gpio_oe   : 8;
        uint32_t gpio_ie   : 8;
        uint32_t reserved0 : 16;
    } b;
} ao_ctrl6_u;

typedef union ao_ctrl7 {
    uint32_t data;
    struct {
        uint32_t gpio_keep      : 8;
        uint32_t qspi_keep      : 1;
        uint32_t reserved0      : 3;
        uint32_t rx32k_sel      : 1;
        uint32_t reserved1      : 3;
        uint32_t RG_EFUSE1V8_TR : 2;
        uint32_t reserved2      : 2;
        uint32_t CHIP_MODE_PU   : 1;
        uint32_t reserved3      : 11;
    } b;
} ao_ctrl7_u;

typedef union ao_ctrl8 {
    uint32_t data;
    struct {
        uint32_t qspi_pu   : 1;
        uint32_t qspi_pd   : 1;
        uint32_t reserved0 : 2;
        uint32_t qspi_oe   : 1;
        uint32_t reserved1 : 3;
        uint32_t qspi_i    : 1;
        uint32_t reserved2 : 23;
    } b;
} ao_ctrl8_u;

typedef union ao_ctrl9 {
    uint32_t data;
    struct {
        uint32_t DA_RCO32K_FINE_TRIM    : 8;
        uint32_t DA_RCO32K_COARSE_TRIM  : 4;
        uint32_t RG_OSD32K_CURRENT_CTRL : 8;
        uint32_t RG_OSC32K_BIAS_TRIM    : 4;
        uint32_t RG_OSC32K_ALC_EN       : 1;
        uint32_t reserved0              : 3;
        uint32_t RG_OSC32K_EN           : 1;
        uint32_t reserved1              : 3;
    } b;
} ao_ctrl9_u;

typedef union ao_ctrl10_u {
    uint32_t data;
    struct {
        uint32_t ao_rev0 : 32;
    } b;
} ao_ctrl10_u;

typedef union ao_ctrl11 {
    uint32_t data;
    struct {
        uint32_t ao_rev1 : 32;
    } b;
} ao_ctrl11_u;

typedef union ao_ctrl12 {
    uint32_t data;
    struct {
        uint32_t ao_rev2 : 32;
    } b;
} ao_ctrl12_u;

typedef union ao_ctrl13 {
    uint32_t data;
    struct {
        uint32_t ao_rev3 : 32;
    } b;
} ao_ctrl13_u;

typedef union ao_ctrl14 {
    uint32_t data;
    struct {
        uint32_t ao_rev4 : 32;
    } b;
} ao_ctrl14_u;

typedef union ao_ctrl15 {
    uint32_t data;
    struct {
        uint32_t ao_rev5 : 32;
    } b;
} ao_ctrl15_u;

typedef union io_mux0 {
    uint32_t data;
    struct {
        uint32_t SC_PMUX0 : 32;
    } b;
} io_mux0_u;

typedef union io_mux1_u {
    uint32_t data;
    struct {
        uint32_t SC_PMUX1 : 32;
    } b;
} io_mux1_u;

typedef union ao_ob {
    uint32_t data;
    struct {
        uint32_t wakeup_type : 2;
        uint32_t reserved0   : 30;
    } b;
} ao_ob_u;

typedef struct aoctrl_regs_s {
    volatile ao_ctrl0_u  ao_ctrl0;     // 0x0
    volatile ao_ctrl1_u  ao_ctrl1;     // 0x4
    volatile ao_ctrl2_u  ao_ctrl2;     // 0x8
    volatile ao_ctrl3_u  ao_ctrl3;     // 0xc
    volatile ao_ctrl4_u  ao_ctrl4;     // 0x10
    volatile ao_ctrl5_u  ao_ctrl5;     // 0x14
    volatile ao_ctrl6_u  ao_ctrl6;     // 0x18
    volatile ao_ctrl7_u  ao_ctrl7;     // 0x1c
    volatile ao_ctrl8_u  ao_ctrl8;     // 0x20
    volatile ao_ctrl9_u  ao_ctrl9;     // 0x24
    volatile ao_ctrl10_u ao_ctrl10;    // 0x28
    volatile ao_ctrl11_u ao_ctrl11;    // 0x2c
    volatile ao_ctrl12_u ao_ctrl12;    // 0x30
    volatile ao_ctrl13_u ao_ctrl13;    // 0x34
    volatile ao_ctrl14_u ao_ctrl14;    // 0x38
    volatile ao_ctrl15_u ao_ctrl15;    // 0x3c
    volatile uint32_t    reserved0[2]; // 0x40
    volatile io_mux0_u   io_mux0;      // 0x48
    volatile io_mux1_u   io_mux1;      // 0x4c
    volatile ao_ob_u     ao_ob;        // 0x50
} ao_module_t;
#endif                                 //__AO_FIELD__
