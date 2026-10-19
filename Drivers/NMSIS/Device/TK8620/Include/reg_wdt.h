#ifndef __REG_WDT__
#define __REG_WDT__

typedef union wdt_load {
    uint32_t data;
    struct {
        uint32_t load : 32;
    } b;
} wdt_load_u;

typedef union wdt_value {
    uint32_t data;
    struct {
        uint32_t value : 32;
    } b;
} wdt_value_u;

typedef union wdt_ctrl {
    uint32_t data;
    struct {
        uint32_t inten      : 1;
        uint32_t resen      : 1;
        uint32_t RESERVED_0 : 30;
    } b;
} wdt_ctrl_u;

typedef union wdt_intclr {
    uint32_t data;
    struct {
        uint32_t intclr     : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} wdt_intclr_u;

typedef union wdt_ris {
    uint32_t data;
    struct {
        uint32_t ris        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} wdt_ris_u;

typedef union wdt_mis {
    uint32_t data;
    struct {
        uint32_t mis        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} wdt_mis_u;

typedef union wdt_lock {
    uint32_t data;
    struct {
        uint32_t lock : 32;
    } b;
} wdt_lock_u;

typedef struct WDG {
    volatile wdt_load_u   load;            // 0x0 LOAD
    volatile wdt_value_u  value;           // 0x4 VALUE
    volatile wdt_ctrl_u   ctrl;            // 0x8 CR
    volatile wdt_intclr_u intclr;          // 0xc INTCLR
    volatile wdt_ris_u    ris;             // 0x10 LOCK
    volatile wdt_mis_u    mis;             // 0x14
    volatile uint32_t     reserved_0[762]; // 0x18
    volatile wdt_lock_u   lock;            // 0xc00
} wdt_module_t;

#endif //__WDT_FIELD__
