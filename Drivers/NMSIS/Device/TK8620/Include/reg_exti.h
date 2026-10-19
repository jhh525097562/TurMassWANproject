#ifndef __REG_EXTI__
#define __REG_EXTI__

typedef union exti_ctrl {
    uint32_t data;
    struct {
        uint32_t en         : 8;
        uint32_t int0_type  : 2;
        uint32_t int1_type  : 2;
        uint32_t int2_type  : 2;
        uint32_t int3_type  : 2;
        uint32_t int4_type  : 2;
        uint32_t int5_type  : 2;
        uint32_t int6_type  : 2;
        uint32_t int7_type  : 2;
        uint32_t intctl_en  : 1;
        uint32_t RESERVED_0 : 7;
    } b;
} exti_ctrl_u;

typedef union exti_status {
    uint32_t data;
    struct {
        uint32_t int_status : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} exti_status_u;

typedef union exit_cnt {
    uint32_t data;
    struct {
        uint32_t cnt_val    : 4;
        uint32_t pre_val    : 16;
        uint32_t RESERVED_0 : 12;
    } b;
} exit_cnt_u;

typedef union exti_raw_status {
    uint32_t data;
    struct {
        uint32_t raw_status : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} exti_raw_status_u;

#define EXTI_CHANNEL_NUM (8)
typedef struct EXTI {
    volatile uint32_t          reserved_0[48];        // 0x0
    volatile exti_ctrl_u       ctrl;                  // 0xc0
    volatile exti_status_u     status;                // 0xc4
    volatile exit_cnt_u        cnt[EXTI_CHANNEL_NUM]; // 0xc8
    volatile exti_raw_status_u raw_status;            // 0xe8
} exti_module_t;

#endif
