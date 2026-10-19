#include "tk8620_soc.h"

#ifdef DRIVER_MODULE_ENABLED_EFUSE

typedef union {
    chip_sn_info_t sn_info;
    uint16_t       chip_sn_info[EFUSE_SN_INFO_SIZE];
} sn_info_union;

void efuse_init(void)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data       = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    clk_ctrl.b.efuse_en = 1;
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

/* size: the number of 16 bits */
void efuse_sys_write(uint16_t *buf, uint8_t start, uint8_t size)
{
    uint32_t               i = 0, j = 0;
    volatile efuse_ctrl0_u efuse_ctrl0 = {.data = 0};
    volatile efuse_ctrl1_u efuse_ctrl1 = {.data = 0};
    volatile efuse_ctrl2_u efuse_ctrl2 = {.data = 0};
    volatile efuse_ob0_u   efuse_ob0   = {.data = 0};
    uint32_t               time_cnt    = 0;

    if ((start + size) > 32) {
        return;
    }

    efuse_ctrl1.data         = register_read((uint32_t)&EFUSE->efuse_ctrl1);
    efuse_ctrl1.b.read_en    = 0;
    efuse_ctrl1.b.program_en = 1;
    efuse_ctrl1.b.efuse_enb  = 0; // enable
    register_write((uint32_t)&EFUSE->efuse_ctrl1, efuse_ctrl1.data);

    efuse_ctrl2.data          = register_read((uint32_t)&EFUSE->efuse_ctrl2);
    efuse_ctrl2.b.fsource_rdy = 1;
    register_write((uint32_t)&EFUSE->efuse_ctrl2, efuse_ctrl2.data);

    do {
        efuse_ob0.data = register_read((uint32_t)&EFUSE->efuse_ob0);
        time_cnt++;
        if (time_cnt > 10000) {
            // tk_printf("%s timeout:0x%x\n", __func__, efuse_ob0.b.fsm_st);
            break;
        }
        delay_us(10);
    } while (2 != efuse_ob0.b.fsm_st);

    for (i = start; i < start + size; i++) { // program the bits
        efuse_ctrl0.data    = register_read((uint32_t)&EFUSE->efuse_ctrl0);
        efuse_ctrl0.b.adr_a = i;
        register_write((uint32_t)&EFUSE->efuse_ctrl0, efuse_ctrl0.data);

        for (j = 0; j < 16; j++) {
            if ((buf[i - start] >> j) & 1) {
                efuse_ctrl0.b.adr_b   = j;
                efuse_ctrl0.b.adr_set = 1;
                register_write((uint32_t)&EFUSE->efuse_ctrl0, efuse_ctrl0.data);
                efuse_ctrl0.b.adr_set = 0;
                register_write((uint32_t)&EFUSE->efuse_ctrl0, efuse_ctrl0.data);

                do {
                    efuse_ob0.data = register_read((uint32_t)&EFUSE->efuse_ob0);
                    time_cnt++;
                    if (time_cnt > 10000) {
                        // tk_printf("%s 1 timeout:0x%x\n", __func__, efuse_ob0.b.fsm_st);
                        break;
                    }
                    delay_us(10);
                } while (2 != efuse_ob0.b.fsm_st);
            }
        }
    }

    efuse_ctrl1.b.program_en = 0;
    efuse_ctrl1.b.efuse_enb  = 1; // disable
    register_write((uint32_t)&EFUSE->efuse_ctrl1, efuse_ctrl1.data);
}

uint16_t efuse_sys_read(uint8_t addr_a)
{
    uint16_t               data_r      = 0;
    volatile efuse_ob0_u   efuse_ob0   = {.data = 0};
    volatile efuse_ctrl0_u efuse_ctrl0 = {.data = 0};
    volatile efuse_ctrl1_u efuse_ctrl1 = {.data = 0};
    uint32_t               time_cnt    = 0;

    efuse_ctrl1.data         = register_read((uint32_t)&EFUSE->efuse_ctrl1);
    efuse_ctrl1.b.program_en = 0;
    efuse_ctrl1.b.read_en    = 1;
    efuse_ctrl1.b.efuse_enb  = 0; // enable
    register_write((uint32_t)&EFUSE->efuse_ctrl1, efuse_ctrl1.data);

    do {
        efuse_ob0.data = register_read((uint32_t)&EFUSE->efuse_ob0);
        time_cnt++;
        if (time_cnt > 10000) {
            // tk_printf("%s timeout:0x%x\n", __func__, efuse_ob0.b.fsm_st);
            break;
        }
        delay_us(10);
    } while (2 != efuse_ob0.b.fsm_st);

    efuse_ctrl0.data      = register_read((uint32_t)&EFUSE->efuse_ctrl0);
    efuse_ctrl0.b.adr_a   = addr_a & 0x1f;
    efuse_ctrl0.b.adr_set = 1;
    register_write((uint32_t)&EFUSE->efuse_ctrl0, efuse_ctrl0.data);
    efuse_ctrl0.b.adr_set = 0;
    register_write((uint32_t)&EFUSE->efuse_ctrl0, efuse_ctrl0.data);

    time_cnt = 0;
    do {
        efuse_ob0.data = register_read((uint32_t)&EFUSE->efuse_ob0);
        time_cnt++;
        if (time_cnt > 10000) {
            // tk_printf("%s 1 timeout:0x%x\n", __func__, efuse_ob0.b.fsm_st);
            break;
        }
        delay_us(10);
    } while (2 != efuse_ob0.b.fsm_st);

    efuse_ob0.data          = register_read((uint32_t)&EFUSE->efuse_ob0);
    data_r                  = efuse_ob0.b.rd_dout;
    efuse_ctrl1.b.efuse_enb = 1; // disable
    register_write((uint32_t)&EFUSE->efuse_ctrl1, efuse_ctrl1.data);

    return data_r;
}

/**
 * @brief 从efuse读取芯片sn信息
 *
 * @param sn_info
 * @return int
 */
int efuse_read_sn_info(chip_sn_info_t *sn_info)
{
    sn_info_union u_sn_info;

    if (NULL == sn_info) {
        return -1;
    }

    for (int i = 0; i < EFUSE_SN_INFO_SIZE; i++) {
        u_sn_info.chip_sn_info[i] = efuse_sys_read(EFUSE_SN_INFO_START_ADDR + i);
    }

    *sn_info = u_sn_info.sn_info;

    return 0;
}

/**
 * @brief 读取efuse用户区域的数据
 *
 * @param addr: 取值范围 0 ~ 15
 * @param buf: 每个地址的数据宽度为16bits
 * @param size: 连续读取的数据个数
 * @return int
 */
int efuse_user_read(uint8_t addr, uint16_t *buf, uint8_t size)
{
    if ((addr + size) > EFUSE_USER_ZONE_SIZE) {
        return -1;
    }

    if (buf) {
        for (int i = 0; i < size; i++) {
            buf[i] = efuse_sys_read(EFUSE_USER_ZONE_START_ADDR + addr + i);
        }
    }

    return 0;
}

/**
 * @brief 写数据到efuse用户区域
 *
 * @param addr: 0 ~ 15
 * @param buf: 每个地址的数据宽度为16bits
 * @param size: 连续写入的数据个数
 * @return int
 */
int efuse_user_write(uint8_t addr, uint16_t *buf, uint8_t size)
{
    if ((addr + size) > EFUSE_USER_ZONE_SIZE) {
        return -1;
    }

    if (buf) {
        efuse_sys_write(buf, EFUSE_USER_ZONE_START_ADDR + addr, size);
    }

    return 0;
}

#endif
