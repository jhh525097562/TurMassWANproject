#ifndef __I2C_FIELD__
#define __I2C_FIELD__

typedef union i2c_prerlo {
    uint32_t data;
    struct {
        uint32_t prerlo     : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} i2c_prerlo_u;

typedef union i2c_perrhi {
    uint32_t data;
    struct {
        uint32_t prerhi     : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} i2c_perrhi_u;

typedef union i2c_ctrl {
    uint32_t data;
    struct {
        uint32_t RESERVED_0 : 6;
        uint32_t interen    : 1;
        uint32_t en         : 1;
        uint32_t RESERVED_1 : 24;
    } b;
} i2c_ctrl_u;

typedef union i2c_txr_rxr {
    uint32_t data;
    struct {
        uint32_t txr_rxr    : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} i2c_txr_rxr_u;

typedef union i2c_cr_sr {
    uint32_t data;
    struct
    {
        uint32_t cr_sr      : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} i2c_cr_sr_u;

typedef struct i2c_s {
    volatile i2c_prerlo_u  prerlo;  // 0x0
    volatile i2c_perrhi_u  perrhi;  // 0x4
    volatile i2c_ctrl_u    ctrl;    // 0x8
    volatile i2c_txr_rxr_u txr_rxr; // 0xc
    volatile i2c_cr_sr_u   cr_sr;   // 0x10
}i2c_module_t;

#endif //__BBU_FIELD__
