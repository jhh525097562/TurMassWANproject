#include "flash_hal.h"
#include "mac_common.h"

#define MAC_MAGIC_NUMBER         0x3679
#define FLASH_SECTOR_SIZE        4096
#define CRC_POLY                 0xa001
#define FLASH_PARAM_MAGIC_NUMBER 0x9629 // 需要与MAC_AT里保持一致

extern MacInitCfg  gMacInitCfg;
extern MacWorkInfo gMacWorkInfo;

struct flash_header_t {
    uint16_t magic_num;
    uint16_t crc16;
    uint16_t size;
} __attribute__((packed));

typedef struct mac_param {
    NwkStatusInfo    nwkStatusInfo;    // 网络状态信息
    NwkStatusInfoExt nwkStatusInfoExt; // 网络状态扩展信息
    uint8_t          realUpIdx;        // 上行绝对时隙号，仅适用于同步模式
    uint8_t          realDownIdx;      // 下行绝对时隙号，仅适用于同步模式
    uint8_t          frameCnt;         // 帧序号
} mac_param_t;

typedef struct app_param { // 需要与MAC_AT里保持一致
    uint32_t   baudRate;
    MacInitCfg initCfg;
    uint8_t    ictf;
} app_param_t;

static uint16_t calc_crc16(uint8_t *buf, uint32_t len);
static void     app_param_set(void);

MacRet MacParamGet(void)
{
    uint8_t               buf[sizeof(mac_param_t) + 6];
    struct flash_header_t header;

    flash_sys_read(CUSTOMER_ZONE_START_ADDR, buf, sizeof(mac_param_t) + 6);
    memcpy((uint8_t *)&header, buf, 6);
    if ((MAC_MAGIC_NUMBER == header.magic_num) && (sizeof(mac_param_t) == header.size) && (calc_crc16(&buf[6], sizeof(mac_param_t)) == header.crc16)) {
        memcpy(&gMacWorkInfo.nwkStatusInfo, &((mac_param_t *)&buf[6])->nwkStatusInfo, sizeof(gMacWorkInfo.nwkStatusInfo));
        memcpy(&gMacWorkInfo.nwkStatusInfoExt, &((mac_param_t *)&buf[6])->nwkStatusInfoExt, sizeof(gMacWorkInfo.nwkStatusInfoExt));
        gMacWorkInfo.realUpIdx   = ((mac_param_t *)&buf[6])->realUpIdx;
        gMacWorkInfo.realDownIdx = ((mac_param_t *)&buf[6])->realDownIdx;
        gMacWorkInfo.frameCnt    = ((mac_param_t *)&buf[6])->frameCnt;

        return MAC_SUCCESS;
    } else {
        return MAC_FAILED;
    }
}

void MacParamSet(uint8_t wakeupFlag)
{
    uint8_t               buf[sizeof(mac_param_t) + 6];
    struct flash_header_t header = {
        .magic_num = MAC_MAGIC_NUMBER,
        .size      = sizeof(mac_param_t),
    };
    mac_param_t param;

    memcpy(&param.nwkStatusInfo, &gMacWorkInfo.nwkStatusInfo, sizeof(gMacWorkInfo.nwkStatusInfo));
    memcpy(&param.nwkStatusInfoExt, &gMacWorkInfo.nwkStatusInfoExt, sizeof(gMacWorkInfo.nwkStatusInfoExt));
    param.realUpIdx   = gMacWorkInfo.realUpIdx;
    param.realDownIdx = gMacWorkInfo.realDownIdx;
    param.frameCnt    = gMacWorkInfo.frameCnt;
    memcpy(&buf[6], &param, sizeof(mac_param_t));
    header.crc16 = calc_crc16(&buf[6], sizeof(mac_param_t));
    memcpy(buf, (uint8_t *)&header, 6);

    flash_sector_erase(CUSTOMER_ZONE_START_ADDR);
    flash_sys_write(CUSTOMER_ZONE_START_ADDR, buf, sizeof(mac_param_t) + 6);

    if (wakeupFlag) {
        app_param_set();
    }
}

void MacParamClear(void)
{
    flash_sector_erase(CUSTOMER_ZONE_START_ADDR);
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

static void app_param_set(void)
{
    uint8_t               buf[sizeof(app_param_t) + 6];
    struct flash_header_t header;
    uint16_t              calc_crc16_value;

    flash_user_read(FLASH_SECTOR_SIZE, (uint8_t *)&header, 6);
    if (FLASH_PARAM_MAGIC_NUMBER == header.magic_num) {
        if (sizeof(app_param_t) == header.size) {
            flash_user_read(FLASH_SECTOR_SIZE, buf, header.size + 6);
            calc_crc16_value = calc_crc16(buf + 6, header.size);
            if (calc_crc16_value == header.crc16) {
                memcpy(&((app_param_t *)&buf[6])->initCfg.advancedCfg.sleepCfg, &gMacInitCfg.advancedCfg.sleepCfg, sizeof(MacSleepCfg));
                header.crc16 = calc_crc16(&buf[6], sizeof(app_param_t));
                memcpy(buf, (uint8_t *)&header, 6);

                flash_user_erase(FLASH_SECTOR_SIZE, header.size + 6);
                flash_user_write(FLASH_SECTOR_SIZE, buf, header.size + 6);
            }
        }
    }
}
