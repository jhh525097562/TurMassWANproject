#ifndef __REG_TIMER__
#define __REG_TIMER__

typedef union timer_load {
    uint32_t data;
    struct {
        uint32_t load : 32;
    } b;
} timer_load_u;

typedef union timer_value {
    uint32_t data;
    struct {
        uint32_t timer1_value : 32;
    } b;
} timer_value_u;

typedef union timer_ctrl {
    uint32_t data;
    struct {
        uint32_t oneshot_cnt  : 1;
        uint32_t size         : 1;
        uint32_t pre          : 2;
        uint32_t RESERVED_0   : 1;
        uint32_t interrupt_en : 1;
        uint32_t mode         : 1;
        uint32_t enable       : 1;
        uint32_t RESERVED_1   : 24;
    } b;
} timer_ctrl_u;

typedef union timer_intclr {
    uint32_t data;
    struct {
        uint32_t intclr     : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} timer_intclr_u;

typedef union timer_ris {
    uint32_t data;
    struct {
        uint32_t ris        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} timer_ris_u;

typedef union timer_mis {
    uint32_t data;
    struct {
        uint32_t mis        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} timer_mis_u;

typedef union timer_bgload {
    uint32_t data;
    struct {
        uint32_t timer1_bgload : 32;
    } b;
} timer_bgload_u;

typedef struct TIMER {
    volatile timer_load_u   load;   // 0x0 //LOAD
    volatile timer_value_u  value;  // 0x4 //VALUE
    volatile timer_ctrl_u   ctrl;   // 0x8 //CONTROL
    volatile timer_intclr_u intclr; // 0xc //INTCLR
    volatile timer_ris_u    ris;    // 0x10 //RIS
    volatile timer_mis_u    mis;    // 0x14 //MIS
    volatile timer_bgload_u bgload; // 0x18 //BGLOAD
} timer_module_t;

#endif //__TIMER_FIELD__
