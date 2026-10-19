#ifndef __REG_SYSCTRL__
#define __REG_SYSCTRL__

typedef union sys_ctrl1 {
    uint32_t data;
    struct {
        uint32_t wakeup_clr : 1;
        uint32_t reserved0  : 31;
    } b;
} sys_ctrl1_u;

typedef union sys_ctrl2 {
    uint32_t data;
    struct {
        uint32_t dio_out   : 3;
        uint32_t reserved0 : 1;
        uint32_t SC_GPIOIM : 1;
        uint32_t reserved1 : 27;
    } b;
} sys_ctrl2_u;

typedef union sys_ctrl7 {
    uint32_t data;
    struct {
        uint32_t clk_sel_mclk : 4;
        uint32_t clk_sel_ckoa : 3;
        uint32_t reserved0    : 1;
        uint32_t clk_out_en   : 1;
        uint32_t reserved1    : 23;
    } b;
} sys_ctrl7_u;

typedef union sys_ctrl8 {
    uint32_t data;
    struct {
        uint32_t clk_div_bus : 8;
        uint32_t clk_div_bbu : 4;
        uint32_t clk_div_bcn : 4;
        uint32_t reserved0   : 16;
    } b;
} sys_ctrl8_u;

typedef union sys_ctrl9 {
    uint32_t data;
    struct {
        uint32_t clk_div_uart : 8;
        uint32_t clk_div_spi  : 8;
        uint32_t clk_div_qspi : 8;
        uint32_t reserved0    : 8;
    } b;
} sys_ctrl9_u;

typedef union sys_ctrl10 {
    uint32_t data;
    struct {
        uint32_t clk_div_rtc : 28;
        uint32_t dspi_en     : 1;
        uint32_t reserved0   : 3;
    } b;
} sys_ctrl10_u;

typedef union sys_ctrl11 {
    uint32_t data;
    struct {
        uint32_t uart_wup_en      : 1;
        uint32_t reserved0        : 3;
        uint32_t uart_wup_intr_en : 1;
        uint32_t reserved1        : 3;
        uint32_t cpu_rxev_en      : 1;
        uint32_t reserved2        : 3;
        uint32_t flash_type       : 1;
        uint32_t reserved3        : 3;
        uint32_t clk_div_lowp     : 12;
        uint32_t reserved4        : 4;
    } b;
} sys_ctrl11_u;

typedef union rst_ctrl {
    uint32_t data;
    struct {
        uint32_t bus_rst      : 1;
        uint32_t orom_rst     : 1;
        uint32_t oram_rst     : 1;
        uint32_t dma_rst      : 1;
        uint32_t sysctrl_rst  : 1;
        uint32_t timer_rst    : 1;
        uint32_t rtc_rst      : 1;
        uint32_t wdt_rst      : 1;
        uint32_t gpio_rst     : 1;
        uint32_t ptc_rst      : 1;
        uint32_t extint_rst   : 1;
        uint32_t spi_rst      : 1;
        uint32_t qspi_biu_rst : 1;
        uint32_t reserved0    : 2;
        uint32_t uart_rst     : 1;
        uint32_t i2c_rst      : 1;
        uint32_t efuse_rst    : 1;
        uint32_t bbu_rst      : 1;
        uint32_t ao_rst       : 1;
        uint32_t cap_rst      : 1;
        uint32_t reserved1    : 10;
        uint32_t rst_all      : 1;
    } b;
} rst_ctrl_u;

typedef union clk_ctrl {
    uint32_t data;
    struct {
        uint32_t bus_en      : 1;
        uint32_t orom_en     : 1;
        uint32_t oram_en     : 1;
        uint32_t dma_en      : 1;
        uint32_t sysctrl_en  : 1;
        uint32_t timer_en    : 1;
        uint32_t rtc_en      : 1;
        uint32_t wdt_en      : 1;
        uint32_t gpio_en     : 1;
        uint32_t ptc_en      : 1;
        uint32_t extint_en   : 1;
        uint32_t spi_en      : 1;
        uint32_t qspi_biu_en : 1;
        uint32_t reserved0   : 2;
        uint32_t uart_en     : 1;
        uint32_t i2c_en      : 1;
        uint32_t efuse_en    : 1;
        uint32_t bbu_en      : 1;
        uint32_t ao_en       : 1;
        uint32_t cap_en      : 1;
        uint32_t rfu_en      : 1;
        uint32_t reserved1   : 10;
    } b;
} clk_ctrl_u;

typedef union sys_ctrl14 {
    uint32_t data;
    struct {
        uint32_t bbu_enable : 1;
        uint32_t reserved0  : 31;
    } b;
} sys_ctrl14_u;

typedef union sys_ctrl15 {
    uint32_t data;
    struct {
        uint32_t rccal_timer : 20;
        uint32_t rccal_en    : 1;
        uint32_t reserved0   : 3;
        uint32_t dig_32m_sel : 1;
        uint32_t reserved1   : 3;
        uint32_t adc_clk_sel : 1;
        uint32_t reserved2   : 3;
    } b;
} sys_ctrl15_u;

typedef union sys_ob1 {
    uint32_t data;
    struct {
        uint32_t io_status     : 12;
        uint32_t bbu_intr_type : 8;
        uint32_t wakeup_intr   : 1;
        uint32_t reserved0     : 3;
        uint32_t rccal_done    : 1;
        uint32_t reserved1     : 7;
    } b;
} sys_ob1_u;

typedef union sys_ob2 {
    uint32_t data;
    struct {
        uint32_t cntval_32m : 32;
    } b;
} sys_ob2_u;

typedef union sys_ob3 {
    uint32_t data;
    struct {
        uint32_t spi_pwdata : 32;
    } b;
} sys_ob3_u;

typedef union sys_ob4 {
    uint32_t data;
    struct {
        uint32_t spi_paddr : 15;
        uint32_t reserved0 : 17;
    } b;
} sys_ob4_u;

typedef struct sysctrl_s {
    volatile uint32_t     reserved0[1];  // 0x0
    volatile sys_ctrl1_u  sys_ctrl1;     // 0x4
    volatile sys_ctrl2_u  sys_ctrl2;     // 0x8
    volatile uint32_t     reserved1[4];  // 0xc
    volatile sys_ctrl7_u  sys_ctrl7;     // 0x1c
    volatile sys_ctrl8_u  sys_ctrl8;     // 0x20
    volatile sys_ctrl9_u  sys_ctrl9;     // 0x24
    volatile sys_ctrl10_u sys_ctrl10;    // 0x28
    volatile sys_ctrl11_u sys_ctrl11;    // 0x2c
    volatile rst_ctrl_u   rst_ctrl;      // 0x30
    volatile clk_ctrl_u   clk_ctrl;      // 0x34
    volatile sys_ctrl14_u sys_ctrl14;    // 0x38
    volatile sys_ctrl15_u sys_ctrl15;    // 0x3c
    volatile uint32_t     reserved2[16]; // 0x40
    volatile sys_ob1_u    sys_ob1;       // 0x80
    volatile sys_ob2_u    sys_ob2;       // 0x84
    volatile sys_ob3_u    sys_ob3;       // 0x88
    volatile sys_ob4_u    sys_ob4;       // 0x8c
} sysctrl_module_t;

#endif //__REG_SYSCTRL__
