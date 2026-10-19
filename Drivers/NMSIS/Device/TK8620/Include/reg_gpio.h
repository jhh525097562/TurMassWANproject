#ifndef __REG_GPIO__
#define __REG_GPIO__

typedef union gpio_data {
    uint32_t data;
    struct {
        uint32_t data      : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_data_u;

typedef union gpio_dir {
    uint32_t data;
    struct {
        uint32_t dir       : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_dir_u;

typedef union gpio_is {
    uint32_t data;
    struct {
        uint32_t is        : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_is_u;

typedef union gpio_ibe {
    uint32_t data;
    struct {
        uint32_t ibe       : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_ibe_u;

typedef union gpio_iev {
    uint32_t data;
    struct {
        uint32_t iev       : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_iev_u;

typedef union gpio_ie {
    uint32_t data;
    struct {
        uint32_t ie        : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_ie_u;

typedef union gpio_ris {
    uint32_t data;
    struct {
        uint32_t ris       : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_ris_u;

typedef union gpio_mis {
    uint32_t data;
    struct {
        uint32_t mis       : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_mis_u;

typedef union gpio_ic {
    uint32_t data;
    struct {
        uint32_t ic        : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_ic_u;

typedef union gpio_afsel {
    uint32_t data;
    struct {
        uint32_t afsel     : 8;
        uint32_t reserved0 : 24;
    } b;
} gpio_afsel_u;

typedef struct gpio_s {
    volatile uint32_t     reserved0[255]; // 0x0
    volatile gpio_data_u  data;           // 0x3fc
    volatile gpio_dir_u   dir;            // 0x400
    volatile gpio_is_u    is;             // 0x404
    volatile gpio_ibe_u   ibe;            // 0x408
    volatile gpio_iev_u   iev;            // 0x40c
    volatile gpio_ie_u    ie;             // 0x410
    volatile gpio_ris_u   ris;            // 0x414
    volatile gpio_mis_u   mis;            // 0x418
    volatile gpio_ic_u    ic;             // 0x41c
    volatile gpio_afsel_u afsel;          // 0x420
} gpio_module_t;
#endif
