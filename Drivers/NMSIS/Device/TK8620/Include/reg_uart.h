#ifndef __REG_UART_H__
#define __REG_UART_H__

typedef union uart_dr {
    uint32_t data;
    struct {
        uint32_t data       : 8;
        uint32_t fe         : 1;
        uint32_t pe         : 1;
        uint32_t be         : 1;
        uint32_t oe         : 1;
        uint32_t RESERVED_0 : 20;
    } b_r;

    struct {
        uint32_t dr         : 8;
        uint32_t RESERVED_0 : 24;
    } b_w;
} uart_dr_u;

typedef union uart_rsr_ecr {
    uint32_t data;
    struct {
        uint32_t rsr_fe     : 1;
        uint32_t rsr_pe     : 1;
        uint32_t rsr_be     : 1;
        uint32_t rsr_oe     : 1;
        uint32_t RESERVED_0 : 28;
    } b_r;

    struct {
        uint32_t ecr        : 8;
        uint32_t RESERVED_0 : 24;
    } b_w;
} uart_rsr_ecr_u;

typedef union uart_fr {
    uint32_t data;
    struct {
        uint32_t cts        : 1;
        uint32_t dsr        : 1;
        uint32_t dcd        : 1;
        uint32_t busy       : 1;
        uint32_t rxfe       : 1;
        uint32_t txff       : 1;
        uint32_t rxff       : 1;
        uint32_t txfe       : 1;
        uint32_t ri         : 1;
        uint32_t RESERVED_0 : 23;
    } b;
} uart_fr_u;

typedef union uart_ilpr {
    uint32_t data;
    struct {
        uint32_t ilpr       : 8;
        uint32_t RESERVED_0 : 24;
    } b;
} uart_ilpr_u;

typedef union uart_ibrd {
    uint32_t data;
    struct {
        uint32_t ibrd       : 16;
        uint32_t RESERVED_0 : 16;
    } b;
} uart_ibrd_u;

typedef union uart_fbrd {
    uint32_t data;
    struct {
        uint32_t fbrd       : 6;
        uint32_t RESERVED_0 : 26;
    } b;
} uart_fbrd_u;

typedef union uart_lcr {
    uint32_t data;
    struct {
        uint32_t bbk        : 1;
        uint32_t pen        : 1;
        uint32_t eps        : 1;
        uint32_t stp2       : 1;
        uint32_t fen        : 1;
        uint32_t wlen       : 2;
        uint32_t sps        : 1;
        uint32_t RESERVED_0 : 24;
    } b;
} uart_lcr_u;

typedef union uart_cr {
    uint32_t data;
    struct {
        uint32_t uarten     : 1;
        uint32_t siren      : 1;
        uint32_t sirlp      : 1;
        uint32_t RESERVED_0 : 4;
        uint32_t lbe        : 1;
        uint32_t txe        : 1;
        uint32_t rxe        : 1;
        uint32_t dtr        : 1;
        uint32_t rts        : 1;
        uint32_t out1       : 1;
        uint32_t out2       : 1;
        uint32_t rtsen      : 1;
        uint32_t ctsen      : 1;
        uint32_t RESERVED_1 : 16;
    } b;
} uart_cr_u;

typedef union uart_ifls {
    uint32_t data;
    struct {
        uint32_t txiflsel   : 3;
        uint32_t rxifsel    : 3;
        uint32_t RESERVED_0 : 26;
    } b;
} uart_ifls_u;

typedef union uart_imsc {
    uint32_t data;
    struct {
        uint32_t rimim      : 1;
        uint32_t ctsmim     : 1;
        uint32_t dcdmim     : 1;
        uint32_t dsrmim     : 1;
        uint32_t rxim       : 1;
        uint32_t txim       : 1;
        uint32_t rtim       : 1;
        uint32_t feim       : 1;
        uint32_t peim       : 1;
        uint32_t beim       : 1;
        uint32_t oeim       : 1;
        uint32_t RESERVED_0 : 21;
    } b;
} uart_imsc_u;

typedef union uart_ris {
    uint32_t data;
    struct {
        uint32_t rirmis     : 1;
        uint32_t ctsrmis    : 1;
        uint32_t dcdrmmis   : 1;
        uint32_t dsrrmmis   : 1;
        uint32_t rxris      : 1;
        uint32_t txris      : 1;
        uint32_t rtris      : 1;
        uint32_t feris      : 1;
        uint32_t peris      : 1;
        uint32_t beris      : 1;
        uint32_t oeris      : 1;
        uint32_t RESERVED_0 : 21;
    } b;
} uart_ris_u;

typedef union uart_mis {
    uint32_t data;
    struct {
        uint32_t rimmis     : 1;
        uint32_t ctsmmis    : 1;
        uint32_t dcdmmis    : 1;
        uint32_t dsrmmis    : 1;
        uint32_t rxmis      : 1;
        uint32_t txmis      : 1;
        uint32_t rtmis      : 1;
        uint32_t femis      : 1;
        uint32_t pemis      : 1;
        uint32_t bemis      : 1;
        uint32_t oemis      : 1;
        uint32_t RESERVED_0 : 21;
    } b;
} uart_mis_u;

typedef union uart_icr {
    uint32_t data;
    struct {
        uint32_t rimic      : 1;
        uint32_t ctsmic     : 1;
        uint32_t dcdmic     : 1;
        uint32_t dsrmic     : 1;
        uint32_t rxic       : 1;
        uint32_t txic       : 1;
        uint32_t rtic       : 1;
        uint32_t feic       : 1;
        uint32_t peic       : 1;
        uint32_t beic       : 1;
        uint32_t oeic       : 1;
        uint32_t RESERVED_0 : 21;
    } b;
} uart_icr_u;

typedef union uart_dmacr {
    uint32_t data;
    struct {
        uint32_t rxdmae     : 1;
        uint32_t txdmae     : 1;
        uint32_t dmaonerr   : 1;
        uint32_t RESERVED_0 : 29;
    } b;
} uart_dmacr_u;

typedef struct uart_regs_s {
    volatile uart_dr_u      dr;            // 0x0 DATA
    volatile uart_rsr_ecr_u rsr_ecr;       // 0x4 RSR_ECR
    volatile uint32_t       reserved_0[4]; // 0x8
    volatile uart_fr_u      fr;            // 0x18 FR
    volatile uint32_t       reserved_1[1]; // 0x1c
    volatile uart_ilpr_u    ilpr;          // 0x20 LPR
    volatile uart_ibrd_u    ibrd;          // 0x24 IBRD
    volatile uart_fbrd_u    fbrd;          // 0x28 FBRD
    volatile uart_lcr_u     lcr;           // 0x2c LCR
    volatile uart_cr_u      cr;            // 0x30 CR
    volatile uart_ifls_u    ifls;          // 0x34 IFLS
    volatile uart_imsc_u    imsc;          // 0x38 IMSC
    volatile uart_ris_u     ris;           // 0x3c RIS
    volatile uart_mis_u     mis;           // 0x40 MIS
    volatile uart_icr_u     icr;           // 0x44 ICR
    volatile uart_dmacr_u   dmacr;         // 0x48 DMACR
} uart_module_t;

#endif //__UART_FIELD__
