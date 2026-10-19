#ifndef __REG_PTC__
#define __REG_PTC__

typedef union ptc_cntr {
    uint32_t data;
    struct {
        uint32_t cntr : 32;
    } b;
} ptc_cntr_u;

typedef union ptc_hrc {
    uint32_t data;
    struct {
        uint32_t hrc : 32;
    } b;
} ptc_hrc_u;

typedef union ptc_lrc {
    uint32_t data;
    struct {
        uint32_t lrc : 32;
    } b;
} ptc_lrc_u;

typedef union ptc_ctrl {
    uint32_t data;
    struct {
        uint32_t en        : 1;
        uint32_t elck      : 1;
        uint32_t nec       : 1;
        uint32_t oe        : 1;
        uint32_t signe     : 1;
        uint32_t inte      : 1;
        uint32_t intt      : 1;
        uint32_t cntrrst   : 1;
        uint32_t capte     : 1;
        uint32_t reserved0 : 23;
    } b;
} ptc_ctrl_u;

typedef struct ptc_s {
    volatile ptc_cntr_u cntr; // 0x0
    volatile ptc_hrc_u  hrc;  // 0x4
    volatile ptc_lrc_u  lrc;  // 0x8
    volatile ptc_ctrl_u ctrl; // 0xc
} ptc_module_t;

#endif                        //__PWM_FIELD__
