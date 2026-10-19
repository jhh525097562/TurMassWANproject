#include <string.h>
#include "tk8620_soc.h"

#include "mem.h"
#include "rfu_func.h"
#include "flash_hal.h"
// #include "tk_printf.h"

#define MEM_ADDR            MIDDLEWARE_ZONE_START_ADDR
#define MEM_PHY_ADDR        (CUSTOMER_ZONE_START_ADDR + CUSTOMER_ZONE_LENGTH - 0x1000)
#define LICENSE_CODE_ADDR   (CUSTOMER_ZONE_START_ADDR + CUSTOMER_ZONE_LENGTH - LICENSE_CODE_LENGTH)
#define LICENSE_CODE_LENGTH (16)
#define MEM_MAGIC_NUMBER    (0x3580)

struct flash_header_t {
    uint16_t magic_num;
    uint16_t crc16;
    uint16_t size;
} __attribute__((packed));

#ifndef SIM_TUBE
#define CRC_POLY 0xa001
CODE_BACK_SECTION static uint16_t calc_crc16(uint8_t *buf, uint32_t len)
{
    uint16_t crc_value = 0xFFFF;
    uint8_t  loop;
    uint8_t *pu8Buf = (uint8_t *)buf;
    while (len--) {
        crc_value ^= *pu8Buf++;
        for (loop = 0; loop < 8; loop++) {
            if (crc_value & 0x0001) {
                crc_value >>= 1;
                crc_value ^= CRC_POLY;
            } else {
                crc_value >>= 1;
            }
        }
    }

    return crc_value;
}
#endif

CODE_BACK_SECTION int32_t mem_phy_get(mem_phy_t *mem_phy)
{
    int32_t ret = MEM_FAIL;
#ifndef SIM_TUBE
    uint8_t               buf[sizeof(mem_phy_t) + 6];
    struct flash_header_t header;

    flash_sys_read(MEM_PHY_ADDR, buf, sizeof(buf));
    memcpy((uint8_t *)&header, buf, 6);

    if (MEM_MAGIC_NUMBER != header.magic_num) {
        // tk_printf("Magic number error\r\n");
    } else if (calc_crc16(buf + 6, sizeof(mem_phy_t)) != header.crc16) {
        // tk_printf("Flash crc16 error\r\n");
    } else if (sizeof(mem_phy_t) != header.size) {
        // tk_printf("Memory parameter size error\r\n");
    } else {
        memcpy((uint8_t *)mem_phy, buf + 6, sizeof(mem_phy_t));
        ret = MEM_SUCCESS;
    }
#endif

    return ret;
}

CODE_BACK_SECTION void mem_phy_set(void)
{
#ifndef SIM_TUBE
    mem_phy_t             mem_phy;
    uint8_t               buf[sizeof(mem_phy_t) + 6];
    uint8_t               license_code[LICENSE_CODE_LENGTH];
    struct flash_header_t header = {MEM_MAGIC_NUMBER, 0, sizeof(mem_phy_t)};
    tk2201_tx_gain_lut_get((uint16_t **)&mem_phy.power_table);
    mem_phy.offset_ppm    = rfu_ctrl.offset_ppm;
    mem_phy.pin1_num      = rfu_ctrl.pin1_num;
    mem_phy.pin2_num      = rfu_ctrl.pin2_num;
    mem_phy.pin1_tx_state = rfu_ctrl.pin1_tx_state;
    header.crc16          = calc_crc16((uint8_t *)&mem_phy, sizeof(mem_phy_t));

    memcpy(buf, (uint8_t *)&header, 6);
    memcpy(buf + 6, (uint8_t *)&mem_phy, sizeof(mem_phy_t));
    flash_sys_read(LICENSE_CODE_ADDR, license_code, LICENSE_CODE_LENGTH);

    flash_sector_erase(MEM_PHY_ADDR);
    flash_sys_write(MEM_PHY_ADDR, buf, sizeof(buf));
    flash_sys_write(LICENSE_CODE_ADDR, license_code, LICENSE_CODE_LENGTH);
#endif
}
