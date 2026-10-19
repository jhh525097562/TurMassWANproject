#ifndef __REG_EFUSE__
#define __REG_EFUSE__

typedef union efuse_ctrl0 {
    uint32_t data;
    struct {
        uint32_t adr_b     : 4;
        uint32_t adr_a     : 5;
        uint32_t reserved0 : 3;
        uint32_t adr_set   : 1;
        uint32_t reserved1 : 19;
    } b;
} efuse_ctrl0_u;

typedef union efuse_ctrl1 {
    uint32_t data;
    struct {
        uint32_t efuse_enb  : 1;
        uint32_t reserved0  : 3;
        uint32_t program_en : 1;
        uint32_t reserved1  : 3;
        uint32_t read_en    : 1;
        uint32_t reserved2  : 23;
    } b;
} efuse_ctrl1_u;

typedef union efuse_ctrl2 {
    uint32_t data;
    struct {
        uint32_t fsource_rdy : 1;
        uint32_t reserved0   : 31;
    } b;
} efuse_ctrl2_u;

typedef union efuse_ctrl3 {
    uint32_t data;
    struct {
        uint32_t fsource_setup : 8;
        uint32_t program_l_len : 8;
        uint32_t program_h_len : 12;
        uint32_t reserved0     : 4;
    } b;
} efuse_ctrl3_u;

typedef union efuse_ctrl4 {
    uint32_t data;
    struct {
        uint32_t read_l_len : 4;
        uint32_t read_h_len : 4;
        uint32_t reserved0  : 24;
    } b;
} efuse_ctrl4_u;

typedef union efuse_ob0 {
    uint32_t data;
    struct {
        uint32_t rd_dout   : 16;
        uint32_t fsm_st    : 3;
        uint32_t reserved0 : 13;
    } b;
} efuse_ob0_u;

typedef struct efuse_s {
    volatile efuse_ctrl0_u efuse_ctrl0;  // 0x0
    volatile efuse_ctrl1_u efuse_ctrl1;  // 0x4
    volatile efuse_ctrl2_u efuse_ctrl2;  // 0x8
    volatile efuse_ctrl3_u efuse_ctrl3;  // 0xc
    volatile efuse_ctrl4_u efuse_ctrl4;  // 0x10
    volatile uint32_t      reserved0[3]; // 0x14
    volatile efuse_ob0_u   efuse_ob0;    // 0x20
}efuse_module_t;

#endif //__EFUSE_FIELD__
