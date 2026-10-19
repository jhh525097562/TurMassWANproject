#include <string.h>
#include <stdlib.h>

#include "at_param.h"
#include "flash_hal.h"
// #include "tk_printf.h"

// clang-format off
// #define FLASH_PARA_DEBUG
#ifdef FLASH_PARA_DEBUG
#define FPARA_DEBUG(...)      do {tk_printf(__VA_ARGS__);} while (0)
#else
#define FPARA_DEBUG(...)
#endif
// clang-format on

#define CRC_POLY 0xa001

struct flash_header_t {
    uint16_t magic_num;
    uint16_t crc16;
    uint16_t size;
} __attribute__((packed));

static uint16_t calc_crc16(uint8_t *buf, uint32_t len);

int32_t app_param_get(uint8_t *param_buff, uint16_t param_size)
{
#ifndef SIM_TUBE
    struct flash_header_t header;
    uint16_t              calc_crc16_value;
#endif

    app_param_t def_param = {
        .baudRate                                          = BAUD_RATE_115200,
        .initCfg.basicCfg.deviceMode                       = MAC_WAN_SYNC_A,
        .initCfg.basicCfg.deviceEUI                        = {1, 0, 0, 0, 0, 0, 0, 0},
        .initCfg.basicCfg.freqCfg.num                      = 1,
        .initCfg.basicCfg.freqCfg.list                     = {470300000, 0},
        .initCfg.basicCfg.freqSlot.freqs                   = {0, 0, 0},
        .initCfg.basicCfg.freqSlot.slotIdx                 = 0,
        .initCfg.basicCfg.txPower                          = MAC_P20_DBM,
        .initCfg.basicCfg.rateMode                         = {MAC_RATE_MODE_6, MAC_RATE_MODE_6},
        .initCfg.advancedCfg.sendPolicyCfg.policy          = SEND_DIRECTLY,
        .initCfg.advancedCfg.sendPolicyCfg.arqNum          = 3,
        .initCfg.advancedCfg.securityCfg.mode              = MAC_SECURITY_NONE,
        .initCfg.advancedCfg.securityCfg.rootKey           = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F, 0x10},
        .initCfg.advancedCfg.freqHopCfg.mode               = FREQ_HOP_OFF,
        .initCfg.advancedCfg.freqHopCfg.freqListIdx        = 0,
        .initCfg.advancedCfg.powerCtrl.mode                = POWER_OPEN_LOOP_CTRL,
        .initCfg.advancedCfg.powerCtrl.gwPower             = GW_POWER,
        .initCfg.advancedCfg.powerCtrl.gwRssi              = GW_RSSI,
        .initCfg.advancedCfg.rateCtrl.mode                 = RATE_CTRL_ON,
        .initCfg.advancedCfg.rateCtrl.snrBegin             = SNR_BEGIN,
        .initCfg.advancedCfg.rateCtrl.snrOffset            = SNR_OFFSET,
        .initCfg.advancedCfg.sleepCfg.wakeUpSrc            = MAC_WAKEUP_TIMER,
        .initCfg.advancedCfg.sleepCfg.gpioSrcCfg.pinIdx    = 0x01,
        .initCfg.advancedCfg.sleepCfg.gpioSrcCfg.trigLevel = 1,
        .initCfg.advancedCfg.sleepCfg.timerSrcCfg.timer    = 100,
        .initCfg.advancedCfg.sleepCfg.timerSrcCfg.clkSrc   = MAC_CLK_RC,
        .initCfg.advancedCfg.sleepCfg.wORCfg.mode          = 4,
        .initCfg.advancedCfg.sleepCfg.wORCfg.id            = 1,
        .initCfg.advancedCfg.sleepCfg.wORCfg.freq          = 470300000,
        .initCfg.advancedCfg.sleepCfg.wORCfg.period        = 1000,
        .initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx      = 0,
        .initCfg.advancedCfg.sleepCfg.wakeUpCb.trigType    = 3,
        .initCfg.advancedCfg.timeoutCfg.searchTimeout      = 0,
        .initCfg.advancedCfg.timeoutCfg.sendTimeout        = 0,
        .initCfg.advancedCfg.timeoutCfg.monitorTimeout     = 0,
        .initCfg.advancedCfg.joinThr.rssiThr               = -70,
        .initCfg.advancedCfg.joinThr.snrThr                = 12,
        .initCfg.advancedCfg.rssiOffset                    = 0,
    };

#ifndef SIM_TUBE
    flash_user_read(FLASH_SECTOR_SIZE, (uint8_t *)&header, 6); // 5us
    FPARA_DEBUG("header.magic_num:%d\n", header.magic_num);
    FPARA_DEBUG("header.crc16:%d\r\n", header.crc16);
    FPARA_DEBUG("header.size:%d\r\n", header.size);
    FPARA_DEBUG("param_size:%d\r\n", param_size);
    if (FLASH_PARAM_MAGIC_NUMBER == header.magic_num) {
        if (param_size == header.size) {
            flash_user_read(FLASH_SECTOR_SIZE + 6, param_buff, header.size);
            calc_crc16_value = calc_crc16(param_buff, header.size);
            if (calc_crc16_value == header.crc16) {
                return PARAM_SUCCESS;
            }
        }
    }

    FPARA_DEBUG("RESET_DEFAULT\n");
    memcpy(param_buff, (uint8_t *)&def_param, param_size);
    app_param_set(param_buff, param_size);
#else
    memcpy(param_buff, (uint8_t *)&def_param, param_size);
#endif

    return PARAM_SUCCESS;
}

int32_t app_param_set(uint8_t *param_buff, uint16_t param_size)
{
    int32_t ret = PARAM_SUCCESS;
#ifndef SIM_TUBE
    struct flash_header_t header;
    header.magic_num = FLASH_PARAM_MAGIC_NUMBER;
    header.size      = param_size;
    /* crc16 range: filed size, param_buf[0] ~ param_buf[size-1] */
    header.crc16 = calc_crc16(param_buff, param_size);

    FPARA_DEBUG("header.magic_num:%d\n", header.magic_num);
    FPARA_DEBUG("header.crc16:%d\n", header.crc16);
    FPARA_DEBUG("header.size:%d\n", header.size);
    FPARA_DEBUG("param_size:%d\n", param_size);

    flash_user_erase(FLASH_SECTOR_SIZE, header.size + 6);
    ret = flash_user_write(FLASH_SECTOR_SIZE, (uint8_t *)&header, 6);
    if (PARAM_SUCCESS == ret) {
        ret = flash_user_write(FLASH_SECTOR_SIZE + 6, param_buff, header.size);
    }
#endif

    return ret;
}

static uint16_t calc_crc16(uint8_t *buf, uint32_t len)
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
