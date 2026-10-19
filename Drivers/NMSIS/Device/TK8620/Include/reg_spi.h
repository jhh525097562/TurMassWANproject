#ifndef __REG_SPI__
#define __REG_SPI__

typedef union spi_sspcr0 {
    uint32_t data;
    struct {
        uint32_t dss      : 4; // data size select
        uint32_t frf      : 2; // frame format
        uint32_t sp0      : 1; // SSPCLKOUT polarity
        uint32_t spH      : 1; // SSPCLKOUT phase
        uint32_t scr      : 8; // Serial clock rate
        uint32_t reserved : 16;
    } b;
} spi_sspcr0_u;

typedef union spi_sspcr1 {
    uint32_t data;
    struct {
        uint32_t lbm      : 1; //  loop back mode
        uint32_t sse      : 1; //  sunchonous serail port enable
        uint32_t ms       : 1; // master or slave mode slect
        uint32_t sod      : 1; // master or slave mode slect
        uint32_t reserved : 28;
    } b;
} spi_sspcr1_u;

typedef union spi_sspdr /*data and receive register*/
{
    uint32_t data;
    struct {
        uint32_t data     : 16;
        uint32_t reserved : 16;
    } b;
} spi_sspdr_u;

typedef union spi_sspsr {
    uint32_t data;
    struct {
        uint32_t tfe      : 1; /*transmit fifo empty*/
        uint32_t tnf      : 1; /*transmit fifo not full*/
        uint32_t rne      : 1;
        uint32_t rfe      : 1;
        uint32_t bsy      : 1;
        uint32_t reserved : 27;
    } b;
} spi_sspsr_u;

typedef union spi_sspcpsr /*clock prescale register*/
{
    uint32_t data;
    struct {
        uint32_t cpcdvsr  : 8;
        uint32_t reserved : 24;
    } b;
} spi_sspcpsr_u;

typedef union spi_sspimsc {
    uint32_t data;
    struct {
        /* receive overrun interrupt mask */
        uint32_t rorim    : 1;
        /* receive timeout interrupt mask */
        uint32_t rtim     : 1;
        /* receive FIFO interrupt mask */
        uint32_t rxim     : 1;
        /* transmit FIFO interrupt mask */
        uint32_t txim     : 1;
        uint32_t reserved : 28;
    } b;
} spi_sspimsc_u;

typedef union spi_sspris {
    uint32_t data;
    struct {
        uint32_t rorris   : 1;
        uint32_t rtris    : 1;
        uint32_t rxris    : 1;
        uint32_t txris    : 1;
        uint32_t reserved : 28;
    } b;
} spi_sspris_u;

typedef union spi_sspmis {
    uint32_t data;
    struct {
        uint32_t rormis   : 1;
        uint32_t rtmis    : 1;
        uint32_t rxmis    : 1;
        uint32_t txmis    : 1;
        uint32_t reserved : 28;
    } b;
} spi_sspmis_u;

typedef union spi_sspicr {
    uint32_t data;
    struct {
        uint32_t roric    : 1;
        uint32_t rtic     : 1;
        uint32_t reserved : 30;
    } b;
} spi_sspicr_u;

typedef union spi_sspdmacr {
    uint32_t data;
    struct {
        uint32_t txdmae   : 1;
        uint32_t rxdmae   : 1;
        uint32_t reserved : 30;
    } b;
} spi_sspdmacr_u;

typedef struct spi_regs_t {
    volatile spi_sspcr0_u   sspcr0;   // 0x0
    volatile spi_sspcr1_u   sspcr1;   // 0x4
    volatile spi_sspdr_u    sspdr;    // 0x8
    volatile spi_sspsr_u    sspsr;    // 0xc
    volatile spi_sspcpsr_u  sspcpsr;  // 0x10
    volatile spi_sspimsc_u  sspimsc;  // 0x14
    volatile spi_sspris_u   sspris;   // 0x18
    volatile spi_sspmis_u   sspmis;   // 0x1c
    volatile spi_sspicr_u   sspicr;   // 0x20
    volatile spi_sspdmacr_u sspdmacr; // 0x24
} spi_module_t;

#endif
