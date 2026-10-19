#ifndef __REG_QSPI__
#define __REG_QSPI__

union qspi_config_reg_u { //@0x00
    uint32_t data;
    struct {
        uint32_t enable : 1;
        uint32_t cpol : 1;
        uint32_t cpha : 1;
        uint32_t reserved0 : 1;
        uint32_t hold_pin : 1;
        uint32_t reset_pin : 1;
        uint32_t reset_pin_conf : 1;
        uint32_t enable_DAC : 1; // direct access controller
        uint32_t enable_legacy : 1;
        uint32_t peri_sel : 1;
        uint32_t peri_sel_line : 4; // ��peri_sel���ʹ��
        uint32_t write_en_pin : 1;
        uint32_t enable_DMA : 1;
        uint32_t enable_AHB_remap : 1;
        uint32_t enable_XIP_next_R : 1; // enter XIP Mode on next READ
        uint32_t enalbe_XIP : 1;        // enter XIP Mode immediately
        uint32_t baud_rate : 4;
        uint32_t enable_AHB_decoder : 1;
        uint32_t enable_DRT_prot : 1;
        uint32_t reserved1 : 6;
        uint32_t qspi_idle : 1;
    } b;
};

union qspi_read_ins_reg_u { //@0x04
    uint32_t data;
    struct {
        uint32_t opcode_no_XIP : 8;
        uint32_t instruction_type : 2;
        uint32_t enable_DDR : 1;
        uint32_t reserved0 : 1;
        uint32_t addr_type : 2;
        uint32_t reserved1 : 2;
        uint32_t data_type : 2;
        uint32_t reserved2 : 2;
        uint32_t enable_mode : 1;
        uint32_t reserved3 : 3;
        uint32_t dummy_cycles : 5;
        uint32_t reserved4 : 3;
    } b;
};

union qspi_write_ins_reg_u { //@0x08
    uint32_t data;
    struct {
        uint32_t opcode : 8;
        uint32_t disable_WEL : 1;
        uint32_t reserved0 : 3;
        uint32_t addr_type : 2;
        uint32_t reserved1 : 2;
        uint32_t data_type : 2;
        uint32_t reserved2 : 6;
        uint32_t dummy_cycles : 5;
        uint32_t reserved3 : 3;
    } b;
};

union qspi_device_delay_reg_u { //@0x0c
    uint32_t data;
    struct {
        uint32_t sel_start_offset : 8;
        uint32_t sel_end_offset : 8;
        uint32_t sel_dessert_diff : 8;
        uint32_t sel_dessert : 8;
    } b;
};

struct qspi_read_cap_reg_t { //@0x10
    uint32_t enable_loopback_clk : 1;
    uint32_t delay_capture : 4;
    uint32_t sample_edge : 1;
    uint32_t reserved0 : 10;
    uint32_t delay_trans : 4;
    uint32_t reserved1 : 12;
};

struct qspi_device_size_cfg_t { //@0x14
    uint32_t addr_bytes : 4;    // number of address bytes. 0=1byte
    uint32_t page_bytes : 12;   // number of bytes per device page
    uint32_t block_bytes : 5;   // number of bytes per block. bytes = 2^block_bytes
    uint32_t CS0_size : 2;
    uint32_t CS1_size : 2;
    uint32_t CS2_size : 2;
    uint32_t CS3_size : 2;
    uint32_t reserved0 : 3;
};

struct qspi_dma_peri_cfg_t {      //@0x20
    uint32_t bytes_per_req : 4;   // 2^bytes_per_req
    uint32_t reserved0 : 4;
    uint32_t bytes_per_burst : 4; // 2^bytes_per_burst
    uint32_t reserved1 : 20;
};

struct qspi_sram_level_reg_t { //@0x2c
    uint32_t read_part : 16;
    uint32_t write_part : 16;
};

union qspi_write_comp_ctrl_reg_u { //@0x38
    uint32_t data;
    struct {
        uint32_t opcode_poll : 8;
        uint32_t poll_bit_index : 3; // the bit index that should be polled
        uint32_t reserved0 : 2;
        uint32_t poll_polarity : 1;
        uint32_t disable_poll : 1;
        uint32_t enable_expiration : 1;
        uint32_t poll_count : 8;
        uint32_t poll_repetition_delay : 8;
    } b;
};

struct qspi_write_protect_reg_t {
    uint32_t inversion : 1;
    uint32_t enable : 1;
    uint32_t reserved0 : 30;
};

struct qspi_ind_read_crtl_reg_t { //@0x60
    uint32_t start : 1;
    uint32_t cancel : 1;
    uint32_t progress_status : 1;
    uint32_t sram_status : 1;
    uint32_t queue_status : 1;
    uint32_t comp_status : 1;
    uint32_t num_operation_comp : 2;
    uint32_t reserved0 : 24;
};

struct qspi_ind_write_crtl_reg_t { //@0x70
    uint32_t start : 1;
    uint32_t cancel : 1;
    uint32_t progress_status : 1;
    uint32_t reserved0 : 1;
    uint32_t queue_status : 1;
    uint32_t comp_status : 1;
    uint32_t num_operation_comp : 2;
    uint32_t reserved1 : 24;
};

struct qspi_stig_mem_reg_t {
    uint32_t mem_bank_req : 1;
    uint32_t mem_bank_status : 1;
    uint32_t reserved0 : 6;
    uint32_t mem_bank_data : 8;
    uint32_t mem_bank_req_bytes : 3;
    uint32_t reserved1 : 1;
    uint32_t mem_bank_addr : 9;
    uint32_t reserved2 : 3;
};

union qspi_stig_reg_u {
    uint32_t data;
    struct {
        uint32_t execute : 1;
        uint32_t progress_status : 1;
        uint32_t enable_bank : 1;
        uint32_t reserved0 : 4;
        uint32_t dummy_cycles : 5;
        uint32_t write_bytes : 3; // 0~1bytes
        uint32_t enable_write : 1;
        uint32_t addr_bytes : 2;  // 0~1bytes
        uint32_t enable_mode : 1;
        uint32_t enable_cmd_addr : 1;
        uint32_t read_bytes : 3;
        uint32_t enable_read : 1;
        uint32_t opcode : 8;
    } b;
};

struct qspi_poll_flash_status_t {
    uint32_t status : 8;
    uint32_t valid : 1;
    uint32_t reserved0 : 7;
    uint32_t dummy_cycles : 4;
    uint32_t reserved1 : 12;
};

typedef struct qspi_regs_s {
    volatile union qspi_config_reg_u          config; //@0x00
    volatile union qspi_read_ins_reg_u        read_conf;
    volatile union qspi_write_ins_reg_u       write_conf;
    volatile union qspi_device_delay_reg_u    delay;
    volatile struct qspi_read_cap_reg_t       read_cap; //@0x10
    volatile struct qspi_device_size_cfg_t    size_cfg;
    volatile uint32_t                         sram_part_cfg;
    volatile uint32_t                         AHB_trigger_address;
    volatile struct qspi_dma_peri_cfg_t       dma_cfg; //@0x20
    volatile uint32_t                         remap_address;
    volatile uint32_t                         mode_bits;
    volatile struct qspi_sram_level_reg_t     sram_level;
    volatile uint32_t                         tx_threshold; //@0x30
    volatile uint32_t                         rx_threshold;
    volatile union qspi_write_comp_ctrl_reg_u poll_cfg;
    volatile uint32_t                         poll_expiration;
    volatile uint32_t                         int_status; //@0x40
    volatile uint32_t                         int_mask;
    uint32_t                                  reserved0[2];
    volatile uint32_t                         lower_write_protect; //@0x50
    volatile uint32_t                         upper_write_protect;
    volatile struct qspi_write_protect_reg_t  write_protect;
    uint32_t                                  reserved1;
    volatile struct qspi_ind_read_crtl_reg_t  ind_read_ctrl; //@0x60
    volatile uint32_t                         ind_read_watermark;
    volatile uint32_t                         ind_read_start_addr;
    volatile uint32_t                         ind_read_bytes;
    volatile struct qspi_ind_write_crtl_reg_t ind_write_ctrl; //@0x70
    volatile uint32_t                         ind_write_watermark;
    volatile uint32_t                         ind_write_start_addr;
    volatile uint32_t                         ind_write_bytes;
    volatile uint32_t                         ind_range_width; //@0x80
    uint32_t                                  reserved2[2];
    volatile struct qspi_stig_mem_reg_t       cmd_ctrl_mem;
    volatile union qspi_stig_reg_u            cmd_ctrl; //@0x90
    volatile uint32_t                         cmd_address;
    uint32_t                                  reserved3[2];
    volatile uint32_t                         read_data_L; //@0xa0
    volatile uint32_t                         read_data_H;
    volatile uint32_t                         write_data_L;
    volatile uint32_t                         write_data_H;
    volatile struct qspi_poll_flash_status_t  poll_status; //@0xb0
    uint32_t                                  reserved4[18];
    volatile uint32_t                         module_id;   //@0xfc
} qspi_module_t;
#endif                                                     //__QSPI_FIELD__
