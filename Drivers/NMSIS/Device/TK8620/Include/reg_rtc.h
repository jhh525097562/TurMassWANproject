#ifndef __REG_RTC__
#define __REG_RTC__

typedef union rtc_data {
    uint32_t data;
    struct {
        uint32_t data : 32;
    } b;
} rtc_data_u;

typedef union rtc_match {
    uint32_t data;
    struct {
        uint32_t match : 32;
    } b;
} rtc_match_u;

typedef union rtc_load {
    uint32_t data;
    struct {
        uint32_t load       : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} rtc_load_u;

typedef union rtc_ctrl {
    uint32_t data;
    struct {
        uint32_t ctrl       : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} rtc_ctrl_u;

typedef union rtc_imsc {
    uint32_t data;
    struct {
        uint32_t imsc       : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} rtc_imsc_u;

typedef union rtc_ris {
    uint32_t data;
    struct {
        uint32_t ris        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} rtc_ris_u;

typedef union rtc_mis {
    uint32_t data;
    struct {
        uint32_t mis        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} rtc_mis_u;

typedef union rtc_icr {
    uint32_t data;
    struct {
        uint32_t icr        : 1;
        uint32_t RESERVED_0 : 31;
    } b;
} rtc_icr_u;

typedef struct rtc {
    volatile rtc_data_u  data;  // 0x0 CNTR
    volatile rtc_match_u match; // 0x4 MATCH
    volatile rtc_load_u  load;  // 0x8 LOAD
    volatile rtc_ctrl_u  ctrl;  // 0xc CTRL
    volatile rtc_imsc_u  imsc;  // 0x10 IMSC
    volatile rtc_ris_u   ris;   // 0x14 RIS
    volatile rtc_mis_u   mis;   // 0x18 MIS
    volatile rtc_icr_u   icr;   // 0x1c ICR
} rtc_module_t;

#endif //__RTC_FIELD__
