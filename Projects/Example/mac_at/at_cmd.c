#include <string.h>

#include "tk8620_soc.h"
#include "at_cmd.h"
#include "at_common.h"
#include "at_parser.h"
#include "at_param.h"
#include "uart_drv.h"
#include "param_parser.h"
#include "tk_printf.h"

#define AT            "AT"
#define AT_RST        "AT+RST"
#define AT_RSTPARA    "AT+RSTPARA"
#define AT_BAUDRATE   "AT+BAUDRATE"

// 基础配置
#define AT_DEVMODE    "AT+DEVMODE"
#define AT_DEVEUI     "AT+DEVEUI"
#define AT_FREQCFG    "AT+FREQCFG"
#define AT_TXP        "AT+TXP"
#define AT_RATE       "AT+RATE"

// 高级配置
#define AT_SENDPOL    "AT+SENDPOL"
#define AT_SEC        "AT+SEC"
#define AT_PWRCTRL    "AT+PWRCTRL"
#define AT_RATECTRL   "AT+RATECTRL"
#define AT_WAKEUPCFG  "AT+WAKEUPCFG"
#define AT_WAKEUPCB   "AT+WAKEUPCB"
#define AT_TIMEOUT    "AT+TIMEOUT"
#define AT_JOINTHR    "AT+JOINTHR"

// 状态查询
#define AT_VER        "AT+VER"
#define AT_BOOT       "AT+BOOT"
#define AT_PERIOD     "AT+PERIOD"
#define AT_NWKINFO    "AT+NWKINFO"
#define AT_TXSTATUS   "AT+TXSTATUS"

// 控制
#define AT_DIS        "AT+DIS"
#define AT_JOIN       "AT+JOIN"
#define AT_ENTERSLEEP "AT+ENTERSLEEP"
#define AT_LISTEN     "AT+LISTEN"
#define AT_CASCADE    "AT+CASCADE"
#define AT_FREQSLOT   "AT+FREQSLOT"

// 数据发送
#define AT_SENDB      "AT+SENDB"

// 升级命令
#define AT_OTAFLASH   "AT+OTAFLASH"
#define AT_OTASTART   "AT+OTASTART"

// 调试命令
#define AT_PRINTMODE  "AT+PRINTMODE"

// ICT测试命令
#define AT_UID        "AT+UID"
#define AT_WORKMODE   "AT+WORKMODE"
#define AT_FREQ       "AT+FREQ"
#define AT_OFSFREQ    "AT+OFSFREQ"
#define AT_OFSPWR     "AT+OFSPWR"
#define AT_PTAB       "AT+PTAB"
#define AT_OFSRSSI    "AT+OFSRSSI"
#define AT_WREG       "AT+WREG"
#define AT_ICTF       "AT+ICTF"

#define AT_HELP       "Communication link check"
#define AT_RST_HELP   "Reset MCU"

sensi_info_t g_sensi = {.flag = 0};
app_param_t  g_app_param;

static int charNum(const char *param, char c)
{
    int num = 0;
    while (*param != '\0') {
        if (*param == c) {
            num++;
        }
        param++;
    }
    return num;
}

static int charIndex(const char *param, char c)
{
    int index = 0;
    while (*param != '\0') {
        if (*param == c) {
            return index;
        }
        index++;
        param++;
    }
    return -1;
}

static at_result_e at_run(const char *param)
{
    return AT_OK;
}

static at_result_e at_rst_run(const char *param)
{
    tk_printf("AT_OK\r\n");
    if (g_app_param.baudRate < BAUD_RATE_2400) {
        delay_ms(80);
    } else if (g_app_param.baudRate < BAUD_RATE_4800) {
        delay_ms(40);
    } else if (g_app_param.baudRate < BAUD_RATE_9600) {
        delay_ms(20);
    } else if (g_app_param.baudRate < BAUD_RATE_19200) {
        delay_ms(10);
    } else {
        delay_ms(5);
    }
    sysctrl_all_reset();

    return AT_OK;
}

static at_result_e at_rstpara_run(const char *param)
{
    uint32_t baudRate     = g_app_param.baudRate;
    uint8_t  deviceEUI[8] = {0};

    memcpy(deviceEUI, g_app_param.initCfg.basicCfg.deviceEUI, sizeof(deviceEUI));
    flash_user_erase(0, FLASH_SECTOR_SIZE + sizeof(app_param_t) + 6);
    app_param_get((uint8_t *)&g_app_param, sizeof(app_param_t));

    if (g_app_param.baudRate != baudRate) {
        tk_printf("AT_OK\r\n"); /* 直接输出信息，不可以使用fifo输出打印 */
        delay_ms(20);
        uart_deinit(UART0);
        uart_drv_init(g_app_param.baudRate);
        tk_printf("\r\n\r\n");
    }
    if (memcmp(deviceEUI, g_app_param.initCfg.basicCfg.deviceEUI, sizeof(deviceEUI))) {
        memcpy(g_app_param.initCfg.basicCfg.deviceEUI, deviceEUI, sizeof(deviceEUI));
        app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
    }

    if (MacInit(&g_app_param.initCfg) != MAC_SUCCESS) {
        return AT_ERROR;
    } else {
        return AT_OK;
    }
}

static at_result_e at_baudrate_get(const char *param)
{
    uart_ringbuffer_put("+BAUDRATE:%u\r\n", g_app_param.baudRate);

    return AT_OK;
}

static at_result_e at_baudrate_set(const char *param)
{
    uint32_t baudRate;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((2 == sscanf(param, "%lu%c", &baudRate, &newline)) && (endChar == newline)) {
        if ((4294967295 != baudRate) || !strncmp(param, "4294967295\r\n", strlen("4294967295\r\n"))) {
            if (g_app_param.baudRate != baudRate) {
                g_app_param.baudRate = baudRate;
                if (save) {
                    app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
                }
                MacRestart();

                tk_printf("AT_OK\r\n"); /* 直接输出信息，不可以使用fifo输出打印 */
                delay_ms(20);
                uart_deinit(UART0);
                uart_drv_init(baudRate);
                tk_printf("\r\n\r\n");
            }

            return AT_OK;
        } else {
            return AT_PARAM_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_devmode_get(const char *param)
{
    MacDeviceMode deviceMode;

    MacGet(DEVICE_MODE, &deviceMode);
    uart_ringbuffer_put("+DEVMODE:%d\r\n", deviceMode);

    return AT_OK;
}

static at_result_e at_devmode_set(const char *param)
{
    int      deviceMode;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((2 == sscanf(param, "%d%c", &deviceMode, &newline)) &&
        (deviceMode >= MAC_LAN_SYNC) && (deviceMode <= MAC_WAN_RCV_TEST) && (endChar == newline)) {
        if ((g_app_param.initCfg.basicCfg.deviceMode != deviceMode) && (deviceMode <= MAC_WAN_SYNC_C)) {
            g_app_param.initCfg.basicCfg.deviceMode = deviceMode;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(DEVICE_MODE, &deviceMode) == MAC_SUCCESS) {
            if ((MAC_RCV_TEST == deviceMode) || (MAC_WAN_RCV_TEST == deviceMode)) {
                memset((uint8_t *)&g_sensi, 0, sizeof(g_sensi));
                g_sensi.flag = (MAC_RCV_TEST == deviceMode) ? 1 : 2;
            } else {
                g_sensi.flag = 0;
            }

            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_freqcfg_get(const char *param)
{
    MacFreqCfg freqCfg = {0};

    MacGet(FREQ_CFG, &freqCfg);
    uart_ringbuffer_put("+FREQCFG:");
    for (int i = 0; i < freqCfg.num - 1; i++) {
        uart_ringbuffer_put("%u,", freqCfg.list[i]);
    }
    uart_ringbuffer_put("%u", freqCfg.list[freqCfg.num - 1]);
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_freqcfg_set(const char *param)
{
    int        offset   = 0;
    int        commaNum = charNum(param, ',');
    MacFreqCfg freqCfg  = {0};
    uint16_t   save     = 1;
    char       newline;
    char       endChar  = '\r';
    uint16_t   paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    for (int i = 0; i < commaNum; i++) {
        if (1 == sscanf(&param[offset], "%lu,", &freqCfg.list[i])) {
            freqCfg.num++;
            offset = offset + charIndex(&param[offset], ',') + 1;
        } else {
            return AT_PARAM_ERROR;
        }
    }
    if ((2 == sscanf(&param[offset], "%lu%c", &freqCfg.list[freqCfg.num], &newline)) && (endChar == newline)) {
        freqCfg.num++;
        if (((1 == freqCfg.num) && (freqCfg.list[0] >= 1) && (freqCfg.list[0] <= 10)) ||
            ((2 == freqCfg.num) && (freqCfg.list[0] >= 1) && (freqCfg.list[0] <= 10) &&
             (freqCfg.list[1] >= 1) && (freqCfg.list[1] <= 8)) ||
            ((3 == freqCfg.num) && (freqCfg.list[0] >= 1) && (freqCfg.list[0] <= 10) &&
             (freqCfg.list[1] >= 1) && (freqCfg.list[1] <= 8) && (freqCfg.list[2] == 1))) {
            uint32_t freq;
            if (1 == freqCfg.list[0]) {
                freq = 470300000;
            } else if (2 == freqCfg.list[0]) {
                freq = 472800000;
            } else if (3 == freqCfg.list[0]) {
                freq = 470800000;
            } else if (4 == freqCfg.list[0]) {
                freq = 473300000;
            } else if (5 == freqCfg.list[0]) {
                freq = 471300000;
            } else if (6 == freqCfg.list[0]) {
                freq = 473800000;
            } else if (7 == freqCfg.list[0]) {
                freq = 471800000;
            } else if (8 == freqCfg.list[0]) {
                freq = 474300000;
            } else if (9 == freqCfg.list[0]) {
                freq = 472300000;
            } else {
                freq = 474800000;
            }
            if (3 == freqCfg.num) {
                freqCfg.list[0] = freq + (freqCfg.list[1] - 1) * 5000000;
                freqCfg.num     = 1;
            } else {
                if (2 == freqCfg.num) {
                    freqCfg.list[0] = freq + (freqCfg.list[1] - 1) * 5000000;
                } else {
                    freqCfg.list[0] = freq;
                }
                freqCfg.num = 1;
            }
        }

        if ((g_app_param.initCfg.basicCfg.freqCfg.num != freqCfg.num) ||
            (memcmp(g_app_param.initCfg.basicCfg.freqCfg.list, freqCfg.list, freqCfg.num * 4))) {
            g_app_param.initCfg.basicCfg.freqCfg.num = freqCfg.num;
            memcpy(g_app_param.initCfg.basicCfg.freqCfg.list, freqCfg.list, freqCfg.num * 4);
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(FREQ_CFG, &g_app_param.initCfg.basicCfg.freqCfg) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_txp_get(const char *param)
{
    MacTxPower txPower;

    MacGet(TX_POWER, &txPower);
    if (((txPower + 25) % 3 == 0) && ((txPower + 25) / 3 >= 0)) {
        uart_ringbuffer_put("+TXP:%d\r\n", (txPower + 25) / 3);
    } else {
        uart_ringbuffer_put("+TXP:0,%d\r\n", txPower);
    }

    return AT_OK;
}

static at_result_e at_txp_set(const char *param)
{
    int      txPower;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((2 == sscanf(param, "%d%c", &txPower, &newline)) && (txPower >= 0) && (txPower <= 15) && (endChar == newline)) {
        txPower = txPower * 3 - 25;
    } else if ((2 == sscanf(param, "0,%d%c", &txPower, &newline)) && (txPower >= -40) && (txPower <= 20) && (endChar == newline)) {

    } else {
        return AT_PARAM_ERROR;
    }

    if (g_app_param.initCfg.basicCfg.txPower != txPower) {
        g_app_param.initCfg.basicCfg.txPower = txPower;
        if (save) {
            app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
        }
    }
    if (MacSet(TX_POWER, &g_app_param.initCfg.basicCfg.txPower) == MAC_SUCCESS) {
        return AT_OK;
    } else {
        return AT_ERROR;
    }
}

static at_result_e at_rate_get(const char *param)
{
    MacRateLen rateLen;

    MacGet(RATE_MODE, &rateLen);
    if ((MAC_WAN_SYNC_A == g_app_param.initCfg.basicCfg.deviceMode) || (MAC_WAN_SYNC_C == g_app_param.initCfg.basicCfg.deviceMode)) {
        uart_ringbuffer_put("+RATE:%d,%u,%u\r\n", rateLen.rateMode, rateLen.uplinkLen, rateLen.downlinkLen);
    } else {
        uart_ringbuffer_put("+RATE:%d\r\n", rateLen.rateMode);
    }

    return AT_OK;
}

static at_result_e at_rate_set(const char *param)
{
    MacRateLen rateLen = {MAC_RATE_MODE_6, 37, 37};
    uint16_t   rateMode;
    uint16_t   save = 1;
    char       newline;
    char       endChar  = '\r';
    uint16_t   paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if (((4 == sscanf(param, "%hu,%hu,%hu%c", &rateMode, &rateLen.uplinkLen, &rateLen.downlinkLen, &newline)) ||
         (2 == sscanf(param, "%hu%c", &rateMode, &newline))) &&
        (((rateMode >= MAC_RATE_MODE_5) && (rateMode <= MAC_RATE_MODE_11)) || (MAC_RATE_MODE_18 == rateMode) || (MAC_RATE_MODE_24 == rateMode)) &&
        (rateLen.uplinkLen > 0) && (rateLen.uplinkLen <= 505) && (rateLen.downlinkLen > 0) && (rateLen.downlinkLen <= 505) && (endChar == newline)) {
        rateLen.rateMode = rateMode;
        if (memcmp(&g_app_param.initCfg.basicCfg.rateLen, &rateLen, sizeof(MacRateLen))) {
            memcpy(&g_app_param.initCfg.basicCfg.rateLen, &rateLen, sizeof(MacRateLen));
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(RATE_MODE, &g_app_param.initCfg.basicCfg.rateLen) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_ver_get(const char *param)
{
    MacVerInfo verInfo;

    MacGet(VERSION, &verInfo);
    uart_ringbuffer_put("+VER:TK8620_AT_S_T_V%u.%u.%u\r\n", verInfo.major, verInfo.minor, verInfo.revise);

    return AT_OK;
}

static at_result_e at_send_set(const char *param)
{
    uint32_t          dstAddr    = 0xFFFFFFFF;
    uint16_t          ackReq     = 0;
    uint16_t          wakeupFlag = 0;
    uint16_t          port       = 0;
    char              comma      = ',';
    int               commaNum   = charNum(param, ',');
    volatile uint16_t paramLen   = strlen(param) - 2;

    if ((0 == commaNum) && (1 == paramLen) && ((param[0] >= '0') && (param[0] <= '2'))) {
        uint8_t testFlag = param[0];
        if (MacCtrl(TEST_SEND, &testFlag) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else if ((((4 == commaNum) && (5 == sscanf(param, "%lu,%hu,%hu,%hu%c", &dstAddr, &ackReq, &wakeupFlag, &port, &comma))) ||
                ((3 == commaNum) && (4 == sscanf(param, "%hu,%hu,%hu%c", &ackReq, &wakeupFlag, &port, &comma))) ||
                ((2 == commaNum) && (3 == sscanf(param, "%hu,%hu%c", &ackReq, &port, &comma))) ||
                ((1 == commaNum) && (2 == sscanf(param, "%hu%c", &port, &comma))) ||
                (0 == commaNum)) &&
               (ackReq <= 1) && (wakeupFlag <= 1) && (',' == comma)) {
        int             offset                   = 0;
        uint8_t         sendBuf[MAX_DATA_LENGTH] = {0};
        MacSendDataInfo info                     = {.dstAddr = dstAddr, .ackReq = ackReq, .wakeupFlag = wakeupFlag, .port = port, .data = sendBuf};
        for (int i = 0; i < commaNum; i++) {
            int index = charIndex(&param[offset], ',');
            if (index >= 0) {
                offset = offset + index + 1;
            } else {
                return AT_PARAM_ERROR;
            }
        }

        if ((paramLen - offset <= MAX_DATA_LENGTH * 2) &&
            (hexstr2byte((unsigned char *)sendBuf, (char *)&param[offset], paramLen - offset) == AT_SUCCESS)) {
            info.len = (paramLen - offset) / 2;
            if (MacSendData(&info) == MAC_SUCCESS) {
                return AT_OK;
            } else {
                return AT_ERROR;
            }
        } else {
            return AT_PARAM_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_deveui_get(const char *param)
{
    uint8_t deviceEui[8];

    MacGet(DEVICE_EUI, deviceEui);
    uart_ringbuffer_put("+DEVEUI:");
    for (int i = sizeof(deviceEui) - 1; i >= 0; i--) {
        uart_ringbuffer_put("%02X", deviceEui[i]);
    }
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_deveui_set(const char *param)
{
    uint32_t tmp[8];
    uint8_t  deviceEUI[8];
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((paramLen >= 16) && strncmp(param, "0000000000000000", 16) &&
        (9 == sscanf(param, "%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%c", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5], &tmp[6], &tmp[7], &newline)) && (endChar == newline)) {
        for (int i = 0; i < sizeof(deviceEUI); i++) {
            deviceEUI[i] = tmp[sizeof(deviceEUI) - i - 1];
        }
        if (memcmp(g_app_param.initCfg.basicCfg.deviceEUI, (uint8_t *)deviceEUI, sizeof(g_app_param.initCfg.basicCfg.deviceEUI))) {
            memcpy(g_app_param.initCfg.basicCfg.deviceEUI, deviceEUI, sizeof(g_app_param.initCfg.basicCfg.deviceEUI));
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(DEVICE_EUI, g_app_param.initCfg.basicCfg.deviceEUI) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_sendpol_get(const char *param)
{
    SendPolicyCfg sendPolicyCfg;

    MacGet(SEND_POLICY_CFG, &sendPolicyCfg);
    uart_ringbuffer_put("+SENDPOL:%d,%d\r\n", sendPolicyCfg.policy, sendPolicyCfg.arqNum);

    return AT_OK;
}

static at_result_e at_sendpol_set(const char *param)
{
    uint16_t policy;
    uint16_t arqNum;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((3 == sscanf(param, "%hu,%hu%c", &policy, &arqNum, &newline)) && (policy <= LBT) &&
        (arqNum <= 3) && (endChar == newline)) {
        if ((g_app_param.initCfg.advancedCfg.sendPolicyCfg.policy != policy) ||
            (g_app_param.initCfg.advancedCfg.sendPolicyCfg.arqNum != arqNum)) {
            g_app_param.initCfg.advancedCfg.sendPolicyCfg.policy = policy;
            g_app_param.initCfg.advancedCfg.sendPolicyCfg.arqNum = arqNum;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        MacSet(SEND_POLICY_CFG, &g_app_param.initCfg.advancedCfg.sendPolicyCfg);

        return AT_OK;
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_sec_get(const char *param)
{
    SecurityCfg securityCfg;

    MacGet(SECURITY_CFG, &securityCfg);
    uart_ringbuffer_put("+SEC:%d,", securityCfg.mode);
    for (int i = 0; i < sizeof(securityCfg.rootKey); i++) {
        uart_ringbuffer_put("%02X", securityCfg.rootKey[i]);
    }
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_sec_set(const char *param)
{
    uint16_t mode;
    uint32_t tmp[16];
    uint8_t  rootKey[16];
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
        paramLen -= 2;
    }
    if ((34 == paramLen) && (18 == sscanf(param, "%hu,%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%02lx%c", &mode, &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5], &tmp[6], &tmp[7], &tmp[8], &tmp[9], &tmp[10], &tmp[11], &tmp[12], &tmp[13], &tmp[14], &tmp[15], &newline)) &&
        (mode <= MAC_MIC_AES) && (endChar == newline)) {
        for (int i = 0; i < sizeof(rootKey); i++) {
            rootKey[i] = tmp[i];
        }
        if ((g_app_param.initCfg.advancedCfg.securityCfg.mode != mode) ||
            (memcmp(g_app_param.initCfg.advancedCfg.securityCfg.rootKey, rootKey, sizeof(rootKey)))) {
            g_app_param.initCfg.advancedCfg.securityCfg.mode = mode;
            memcpy(g_app_param.initCfg.advancedCfg.securityCfg.rootKey, rootKey, sizeof(rootKey));
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(SECURITY_CFG, &g_app_param.initCfg.advancedCfg.securityCfg) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_pwrctrl_get(const char *param)
{
    PowerCtrl powerCtrl;

    MacGet(POWER_CTRL, &powerCtrl);
    if ((GW_POWER == powerCtrl.gwPower) && (GW_RSSI == powerCtrl.gwRssi)) {
        uart_ringbuffer_put("+PWRCTRL:%d\r\n", powerCtrl.mode);
    } else {
        uart_ringbuffer_put("+PWRCTRL:%d,%d,%d\r\n", powerCtrl.mode, powerCtrl.gwPower, powerCtrl.gwRssi);
    }

    return AT_OK;
}

static at_result_e at_pwrctrl_set(const char *param)
{
    uint16_t mode;
    int      gwPower = GW_POWER;
    int      gwRssi  = GW_RSSI;
    uint16_t save    = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if (((2 == sscanf(param, "%hu%c", &mode, &newline)) && (mode <= POWER_CLOSED_LOOP_CTRL) && (endChar == newline)) ||
        ((4 == sscanf(param, "%hu,%d,%d%c", &mode, &gwPower, &gwRssi, &newline)) && (mode <= POWER_CLOSED_LOOP_CTRL) &&
         (gwPower >= -128) && (gwPower <= 128) && (gwRssi >= -140) && (gwRssi <= 0) && (endChar == newline))) {
        if ((g_app_param.initCfg.advancedCfg.powerCtrl.mode != mode) || (g_app_param.initCfg.advancedCfg.powerCtrl.gwPower != gwPower) ||
            (g_app_param.initCfg.advancedCfg.powerCtrl.gwRssi != gwRssi)) {
            g_app_param.initCfg.advancedCfg.powerCtrl.mode    = mode;
            g_app_param.initCfg.advancedCfg.powerCtrl.gwPower = gwPower;
            g_app_param.initCfg.advancedCfg.powerCtrl.gwRssi  = gwRssi;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(POWER_CTRL, &g_app_param.initCfg.advancedCfg.powerCtrl) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_ratectrl_get(const char *param)
{
    RateCtrl rateCtrl;

    MacGet(RATE_CTRL, &rateCtrl);
    if ((SNR_BEGIN == rateCtrl.snrBegin) && (SNR_OFFSET == rateCtrl.snrOffset)) {
        uart_ringbuffer_put("+RATECTRL:%d\r\n", rateCtrl.mode);
    } else {
        uart_ringbuffer_put("+RATECTRL:%d,%d,%d\r\n", rateCtrl.mode, rateCtrl.snrBegin, rateCtrl.snrOffset);
    }

    return AT_OK;
}

static at_result_e at_ratectrl_set(const char *param)
{
    uint16_t mode;
    uint16_t snrBegin  = SNR_BEGIN;
    uint16_t snrOffset = SNR_OFFSET;
    uint16_t save      = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if (((2 == sscanf(param, "%hu%c", &mode, &newline)) && (mode <= RATE_CTRL_ON) && (endChar == newline)) ||
        ((4 == sscanf(param, "%hu,%hu,%hu%c", &mode, &snrBegin, &snrOffset, &newline)) && (mode <= RATE_CTRL_ON) &&
         (snrBegin <= 30) && (snrOffset <= 30) && (endChar == newline))) {
        if ((g_app_param.initCfg.advancedCfg.rateCtrl.mode != mode) || (g_app_param.initCfg.advancedCfg.rateCtrl.snrBegin != snrBegin) ||
            (g_app_param.initCfg.advancedCfg.rateCtrl.snrOffset != snrOffset)) {
            g_app_param.initCfg.advancedCfg.rateCtrl.mode      = mode;
            g_app_param.initCfg.advancedCfg.rateCtrl.snrBegin  = snrBegin;
            g_app_param.initCfg.advancedCfg.rateCtrl.snrOffset = snrOffset;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(RATE_CTRL, &g_app_param.initCfg.advancedCfg.rateCtrl) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_wakeupcfg_get(const char *param)
{
    char buf[128] = {0};

    snprintf(buf, 128, "+WAKEUPCFG:");
    if ((g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_TIMER) ||
        (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_WIRELESS) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_TIMER_WIRELESS)) {
        for (int i = 0; i < 8; i++) {
            if (g_app_param.initCfg.advancedCfg.sleepCfg.gpioSrcCfg.pinIdx & (1 << i)) {
                snprintf(buf + strlen(buf), 16, "%u,", i);
            }
        }
        snprintf(buf + strlen(buf), 16, "%u;", g_app_param.initCfg.advancedCfg.sleepCfg.gpioSrcCfg.trigLevel);
    }
    if ((g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_TIMER) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_TIMER) ||
        (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_TIMER_WIRELESS) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_TIMER_WIRELESS)) {
        snprintf(buf + strlen(buf), 24, "8,%lu;", g_app_param.initCfg.advancedCfg.sleepCfg.timerSrcCfg.timer);
    }
    if ((g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_WIRELESS) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_WIRELESS) ||
        (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_TIMER_WIRELESS) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc == MAC_WAKEUP_GPIO_TIMER_WIRELESS)) {
        snprintf(buf + strlen(buf), 64, "9,%u,%lu,%lu,%u;", g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg.id, g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg.period, g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg.freq, g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg.mode);
    }
    strcpy(buf + strlen(buf) - 1, "\r\n"); /* 去掉多余的','，同时加上"\r\n" */
    uart_ringbuffer_put(buf);

    return AT_OK;
}

static at_result_e at_wakeupcfg_set(const char *param)
{
    uint16_t    pinIdx    = 0;
    uint16_t    trigLevel = 0;
    uint32_t    timer     = 0;
    MacSleepCfg sleepCfg;
    uint16_t    save = 1;
    char        newline;
    char        endChar  = '\r';
    uint16_t    paramLen = strlen(param) - 2;
    int         paramNum = 0;

    memcpy(&sleepCfg, &g_app_param.initCfg.advancedCfg.sleepCfg, sizeof(MacSleepCfg));
    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if (((2 == (paramNum = sscanf(param, "8,%lu%c", &timer, &newline))) ||
         (4 == (paramNum = sscanf(param, "%hu,%hu;8,%lu%c", &pinIdx, &trigLevel, &timer, &newline))) ||
         (3 == (paramNum = sscanf(param, "%hu,%hu%c", &pinIdx, &trigLevel, &newline)))) &&
        (endChar == newline)) {
        if ((3 == paramNum) && (pinIdx <= 8) && (trigLevel <= 1)) {
            sleepCfg.wakeUpSrc            = MAC_WAKEUP_GPIO;
            sleepCfg.gpioSrcCfg.pinIdx    = 1 << pinIdx;
            sleepCfg.gpioSrcCfg.trigLevel = trigLevel;
        } else if ((2 == paramNum) && (timer >= 1) && (timer <= 86400000)) {
            sleepCfg.wakeUpSrc         = MAC_WAKEUP_TIMER;
            sleepCfg.timerSrcCfg.timer = timer;
        } else if ((4 == paramNum) && (pinIdx <= 8) && (trigLevel <= 1) && (timer >= 1) && (timer <= 86400000)) {
            sleepCfg.wakeUpSrc            = MAC_WAKEUP_GPIO_TIMER;
            sleepCfg.gpioSrcCfg.pinIdx    = 1 << pinIdx;
            sleepCfg.gpioSrcCfg.trigLevel = trigLevel;
            sleepCfg.timerSrcCfg.timer    = timer;
        } else {
            return AT_PARAM_ERROR;
        }

        if (memcmp(&g_app_param.initCfg.advancedCfg.sleepCfg, &sleepCfg, sizeof(MacSleepCfg))) {
            memcpy(&g_app_param.initCfg.advancedCfg.sleepCfg, &sleepCfg, sizeof(MacSleepCfg));
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }

        if (MacSet(SLEEP_CFG, &g_app_param.initCfg.advancedCfg.sleepCfg) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_wakeupcb_get(const char *param)
{
    uart_ringbuffer_put("+WAKEUPCB:%u,%u\r\n", g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.trigType, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx);

    return AT_OK;
}

static at_result_e at_wakeupcb_set(const char *param)
{
    uint32_t trig_type;
    uint32_t pin_index;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
        paramLen -= 2;
    }
    if ((3 == paramLen) && (3 == sscanf(param, "%1lu,%1lu%c", &trig_type, &pin_index, &newline)) && (trig_type <= 4) && (pin_index <= 7) && (endChar == newline)) {
        if ((g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.trigType != trig_type) || (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx != pin_index)) {
            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.trigType = trig_type;
            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx   = pin_index;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }

        if (MacSet(SLEEP_CFG, &g_app_param.initCfg.advancedCfg.sleepCfg) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_timeout_get(const char *param)
{
    MacTimeoutCfg timeoutCfg;

    MacGet(TIMEOUT_CFG, &timeoutCfg);
    uart_ringbuffer_put("+TIMEOUT:%lu,%lu\r\n", timeoutCfg.searchTimeout, timeoutCfg.sendTimeout);

    return AT_OK;
}

static at_result_e at_timeout_set(const char *param)
{
    uint32_t searchTimeout, sendTimeout;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
        paramLen -= 2;
    }
    if ((3 == sscanf(param, "%lu,%lu%c", &searchTimeout, &sendTimeout, &newline)) &&
        (searchTimeout <= 60000) && (sendTimeout <= 60000) && (endChar == newline)) {
        if ((g_app_param.initCfg.advancedCfg.timeoutCfg.searchTimeout != searchTimeout) ||
            (g_app_param.initCfg.advancedCfg.timeoutCfg.sendTimeout != sendTimeout)) {
            g_app_param.initCfg.advancedCfg.timeoutCfg.searchTimeout = searchTimeout;
            g_app_param.initCfg.advancedCfg.timeoutCfg.sendTimeout   = sendTimeout;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
    } else {
        return AT_PARAM_ERROR;
    }

    if (MacSet(TIMEOUT_CFG, &g_app_param.initCfg.advancedCfg.timeoutCfg) == MAC_SUCCESS) {
        return AT_OK;
    } else {
        return AT_ERROR;
    }
}

static at_result_e at_jointhr_get(const char *param)
{
    JoinThr joinThr;

    MacGet(JOIN_THR, &joinThr);
    uart_ringbuffer_put("+JOINTHR:%d,%d\r\n", joinThr.rssiThr, joinThr.snrThr);

    return AT_OK;
}

static at_result_e at_jointhr_set(const char *param)
{
    JoinThr  joinThr;
    uint16_t save = 1;
    char     newline;
    char     endChar  = '\r';
    uint16_t paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((3 == sscanf(param, "%d,%d%c", &joinThr.rssiThr, &joinThr.snrThr, &newline)) && (endChar == newline)) {
        if ((g_app_param.initCfg.advancedCfg.joinThr.rssiThr != joinThr.rssiThr) ||
            (g_app_param.initCfg.advancedCfg.joinThr.snrThr != joinThr.snrThr)) {
            g_app_param.initCfg.advancedCfg.joinThr.rssiThr = joinThr.rssiThr;
            g_app_param.initCfg.advancedCfg.joinThr.snrThr  = joinThr.snrThr;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        if (MacSet(JOIN_THR, &g_app_param.initCfg.advancedCfg.joinThr) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_boot_get(const char *param)
{
    uint8_t boot;

    MacGet(BOOT_MODE, &boot);
    uart_ringbuffer_put("+BOOT:%u\r\n", boot);

    return AT_OK;
}

static at_result_e at_period_get(const char *param)
{
    uint32_t period;

    MacGet(SLOT_PERIOD_LEN, &period);
    uart_ringbuffer_put("+PERIOD:%lu\r\n", period);

    return AT_OK;
}

static at_result_e at_nwkinfo_get(const char *param)
{
    NwkStatusInfo nwkStatusInfo;

    MacGet(NWK_STATUS_INFO, &nwkStatusInfo);
    uart_ringbuffer_put("+NWKINFO:%d\r\n%lu,%d,%d\r\n%lu,%d,%d\r\n%d,%d,%d,%d,%u,%u,%u,%u,",
                        nwkStatusInfo.status, nwkStatusInfo.bcnInfo.freq, nwkStatusInfo.bcnInfo.rssi, nwkStatusInfo.bcnInfo.snr,
                        nwkStatusInfo.brdInfo.freq, nwkStatusInfo.brdInfo.rssi, nwkStatusInfo.brdInfo.snr,
                        nwkStatusInfo.joinInfo.joinType, nwkStatusInfo.joinInfo.rssi, nwkStatusInfo.joinInfo.snr,
                        nwkStatusInfo.joinInfo.addrMode, nwkStatusInfo.joinInfo.nwkId, nwkStatusInfo.joinInfo.nwkAddr,
                        nwkStatusInfo.joinInfo.upIdx, nwkStatusInfo.joinInfo.downIdx);
    for (int i = sizeof(nwkStatusInfo.joinInfo.gatewayId) - 1; i >= 0; i--) {
        uart_ringbuffer_put("%02X", nwkStatusInfo.joinInfo.gatewayId[i]);
    }
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_txstatus_get(const char *param)
{
    TxStatus txStatus;

    MacGet(TX_STATUS, &txStatus);
    uart_ringbuffer_put("+TXSTATUS:%d\r\n", txStatus);

    return AT_OK;
}

static at_result_e at_dis_run(const char *param)
{
    MacCtrl(START_DISASSOCIATION, NULL);

    return AT_OK;
}

static at_result_e at_join_set(const char *param)
{
    uint16_t type;
    char     newline;

    if ((2 == sscanf(param, "%hu%c", &type, &newline)) && (type <= MOBILE_JOIN) && ('\r' == newline)) {
        MacJoinType joinType = type;
        if (MacCtrl(START_JOIN, &joinType) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_entersleep_run(const char *param)
{
    tk_printf("+ENTERSLEEP\r\n");
    tk_printf("AT_OK\r\n");
    if (g_app_param.baudRate < BAUD_RATE_2400) {
        delay_ms(320);
    } else if (g_app_param.baudRate < BAUD_RATE_4800) {
        delay_ms(160);
    } else if (g_app_param.baudRate < BAUD_RATE_9600) {
        delay_ms(80);
    } else if (g_app_param.baudRate < BAUD_RATE_19200) {
        delay_ms(40);
    } else if (g_app_param.baudRate < BAUD_RATE_38400) {
        delay_ms(20);
    } else {
        delay_ms(10);
    }
    if (MacCtrl(ENTER_SLEEP, NULL) == MAC_SUCCESS) {
        return AT_OK;
    } else {
        return AT_ERROR;
    }
}

static at_result_e at_listen_set(const char *param)
{
    uint16_t      scanMode   = 4;
    uint16_t      times      = 1;
    uint16_t      chan[128]  = {0};
    MacListenInfo listenInfo = {.scanMode = MAC_SCAN_MODE_4, .times = 1, .chanNum = 1, .chan = chan};
    char          newline;

    if (((5 == sscanf(param, "%lu,%hu,%hu,%hu%c", &listenInfo.freq, &scanMode, &times, &listenInfo.chanNum, &newline)) ||
         (4 == sscanf(param, "%lu,%hu,%hu%c", &listenInfo.freq, &scanMode, &times, &newline)) ||
         (3 == sscanf(param, "%lu,%hu%c", &listenInfo.freq, &scanMode, &newline))) &&
        ('\r' == newline) && (listenInfo.freq >= FREQ_MIN) && (listenInfo.freq <= FREQ_MAX) && (scanMode <= 5) &&
        (times > 0) && (times < 256) && (listenInfo.chanNum > 0) && (listenInfo.chanNum <= 128)) {
        listenInfo.scanMode = scanMode;
        listenInfo.times    = times;
        for (uint16_t i = 0; i < listenInfo.chanNum; i++) {
            chan[i] = i;
        }
        if (MacCtrl(LISTEN, &listenInfo) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_cascade_set(const char *param)
{
    uint16_t pinIdx;
    uint16_t type;
    char     newline;

    if ((3 == sscanf(param, "%hu,%hu%c", &pinIdx, &type, &newline)) && (pinIdx <= 7) && (type <= MAC_CASCADE_OUT_DIS) && ('\r' == newline)) {
        MacCascadeSyncInfo cascade = {pinIdx, type};
        if (MacCtrl(CASCADE_SYNC, &cascade) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_freqslot_get(const char *param)
{
    MacFreqSlot freqSlot = {0};

    MacGet(FREQ_SLOT, &freqSlot);
    uart_ringbuffer_put("+FREQSLOT:");
    for (int i = 0; i < 3; i++) {
        uart_ringbuffer_put("%u,", freqSlot.freqs[i]);
    }
    uart_ringbuffer_put("%u\r\n", freqSlot.slotIdx);

    return AT_OK;
}

static at_result_e at_freqslot_set(const char *param)
{
    MacFreqSlot freqSlot = {0};
    uint16_t    slotIdx;
    uint16_t    save = 1;
    char        newline;
    char        endChar  = '\r';
    uint16_t    paramLen = strlen(param) - 2;

    if ((paramLen > 2) && (';' == param[paramLen - 2]) && ('0' == param[paramLen - 1])) {
        save    = 0;
        endChar = ';';
    }
    if ((5 == sscanf(param, "%lu,%lu,%lu,%hu%c", &freqSlot.freqs[0], &freqSlot.freqs[1], &freqSlot.freqs[2], &slotIdx, &newline)) &&
        (endChar == newline) && (slotIdx < UP_NUM_MAX)) {
        freqSlot.slotIdx = slotIdx;
        if (((freqSlot.freqs[0] >= FREQ_MIN) && (freqSlot.freqs[0] <= FREQ_MAX) &&
             (freqSlot.freqs[1] >= FREQ_MIN) && (freqSlot.freqs[1] <= FREQ_MAX) &&
             (freqSlot.freqs[2] >= FREQ_MIN) && (freqSlot.freqs[2] <= FREQ_MAX)) ||
            ((0 == freqSlot.freqs[0]) && (0 == freqSlot.freqs[1]) && (0 == freqSlot.freqs[2]) && (0 == freqSlot.slotIdx))) {
            if ((memcmp(&g_app_param.initCfg.basicCfg.freqSlot, &freqSlot, sizeof(freqSlot)))) {
                memcpy(&g_app_param.initCfg.basicCfg.freqSlot, &freqSlot, sizeof(freqSlot));
                if (save) {
                    app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
                }
            }
            if (MacSet(FREQ_SLOT, &g_app_param.initCfg.basicCfg.freqSlot) == MAC_SUCCESS) {
                return AT_OK;
            } else {
                return AT_ERROR;
            }
        } else {
            return AT_PARAM_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_otaflash_set(const char *param)
{
    const char     *buf = param;
    uint32_t        offset_addr;
    char            comma;
    uint16_t        len;
    int             offset       = charIndex(param, ',') + 1;
    int             offset_2     = charIndex(param + offset, ',') + 1;
    uint32_t        pack_len_cal = 512;
    MacOtaFlashInfo otaFlashInfo;

    if (offset_2 != 0) {
        if (2 == sscanf(param + offset, "%hu%c", &len, &comma)) {
            pack_len_cal = len;
        } else {
            return AT_PARAM_ERROR;
        }
    }

    if ((2 == sscanf(param, "%lu%c", &offset_addr, &comma)) && (offset_addr < (OTA_CODE_LENGTH / pack_len_cal)) && (',' == comma)) {
        if (0 == offset_2) {
            len = 512;
            if (offset + len * 2 + 2 == strlen(param)) {
                uint8_t data[len];
                memset(data, 0, len);
                if (hexstr2byte(data, buf + offset, len * 2) == 0) {
                    otaFlashInfo.addr = offset_addr * len;
                    otaFlashInfo.data = data;
                    otaFlashInfo.len  = len;
                    MacCtrl(OTA_FLASH, &otaFlashInfo);

                    return AT_OK;
                } else {
                    return AT_PARAM_ERROR;
                }
            } else {
                return AT_PARAM_ERROR;
            }
        } else {
            if ((2 == sscanf(param + offset, "%hu%c", &len, &comma)) && (',' == comma) && (len <= 1024) &&
                (offset + offset_2 + len * 2 + 2 == strlen(param))) {
                uint8_t data[len];
                memset(data, 0, len);
                if (hexstr2byte(data, buf + offset + offset_2, len * 2) == 0) {
                    otaFlashInfo.addr = offset_addr * len;
                    otaFlashInfo.data = data;
                    otaFlashInfo.len  = len;
                    MacCtrl(OTA_FLASH, &otaFlashInfo);

                    return AT_OK;
                } else {
                    return AT_PARAM_ERROR;
                }
            } else {
                return AT_PARAM_ERROR;
            }
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_otastart_set(const char *param)
{
    uint32_t        tmp[4];
    uint16_t        majVer; // 大版本号 (1字节)
    uint16_t        minVer; // 小版本号 (1字节)
    uint16_t        revVer; // 修订号 (1字节)
    MacOtaStartInfo otaStartInfo;

    if (8 == sscanf(param, "%hu,%hu,%hu,%02lx%02lx%02lx%02lx,%lu", &majVer, &minVer, &revVer,
                    &tmp[0], &tmp[1], &tmp[2], &tmp[3], &otaStartInfo.verLen)) {
        otaStartInfo.crc    = (tmp[0] << 24) | (tmp[1] << 16) | (tmp[2] << 8) | tmp[3];
        otaStartInfo.majVer = majVer;
        otaStartInfo.minVer = minVer;
        otaStartInfo.revVer = revVer;
        if (MacCtrl(OTA_START, &otaStartInfo) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_printmode_set(const char *param)
{
    char     all_type[7][20] = {"RFU", "BBU", "API", "FRM", "WAKEUP", "TRX", "PHY"};
    char     type_str[20]    = {'\0'};
    int      onoff           = 0xff;
    int      i               = 0;
    uint32_t print_mask      = 0;

    if ((1 == sscanf(param, "MAC,%d", &onoff)) || ((onoff >= 0) && (onoff <= 3))) {
        if (MacCtrl(MAC_LOG, &onoff) == MAC_SUCCESS) {
            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else if ((2 != sscanf(param, "%[^,],%d", type_str, &onoff)) || (onoff != 0 && onoff != 1)) {
        return AT_PARAM_ERROR;
    } else {
        for (i = 0; i < 7; i++) {
            if (0 == memcmp(all_type[i], type_str, strlen(all_type[i]))) {
                break;
            }
        }

        if (i >= 7) {
            uart_ringbuffer_put("+ERROR:unknown type!\r\n");

            return AT_PARAM_ERROR;
        } else {
            uart_ringbuffer_put("+PRINTMODE: %s_PRT_SW.%d\r\n", type_str, onoff);

            if (0 == strcmp("PHY", type_str)) {
                print_mask = onoff ? ((1 << 0) | (1 << 1) | (1 << 2) | (1 << 3) | (1 << 4) | (1 << 5)) : 0;
            } else {
                if (onoff) {
                    print_mask |= (1 << i);
                } else {
                    print_mask &= ~(1 << i);
                }
            }

            if (MacCtrl(PHY_LOG, &print_mask) == MAC_SUCCESS) {
                return AT_OK;
            } else {
                return AT_ERROR;
            }
        }
    }
}

static at_result_e at_uid_get(const char *param)
{
    char uid[17] = {0};

    flash_read_uid(uid, 16);
    flash_read_uid(uid, 16);
    uart_ringbuffer_put("+UID:");
    for (int i = 0; i < 16; i++) {
        uart_ringbuffer_put("%02X", uid[i]);
    }
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_workmode_set(const char *param)
{
    if ((strlen(param) == 4) && (param[0] == '7') && ((param[1] == '1') || (param[1] == '2'))) {
        int deviceMode = (param[1] == '1') ? MAC_SEND_TEST : MAC_RCV_TEST;
        if (MacSet(DEVICE_MODE, &deviceMode) == MAC_SUCCESS) {
            if (MAC_RCV_TEST == deviceMode) {
                memset((uint8_t *)&g_sensi, 0, sizeof(g_sensi));
                g_sensi.flag = 1;
            } else {
                g_sensi.flag = 0;
            }

            return AT_OK;
        } else {
            return AT_ERROR;
        }
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_ofsfreq_get(const char *param)
{
    int ofsFreq;

    MacGet(OFFSET_FREQ, &ofsFreq);
    uart_ringbuffer_put("+OFSFREQ:%d\r\n\r\n", ofsFreq);

    return AT_OK;
}

static at_result_e at_ofsfreq_set(const char *param)
{
    int  ofsFreq;
    char newline;

    if ((2 == sscanf(param, "%d%c", &ofsFreq, &newline)) && (ofsFreq >= -10000) && (ofsFreq <= 10000) && ('\r' == newline)) {
        MacSet(OFFSET_FREQ, &ofsFreq);

        return AT_OK;
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_ofspwr_get(const char *param)
{
    int ofsPwr;

    MacGet(OFFSET_POWER, &ofsPwr);
    uart_ringbuffer_put("+OFSPWR:%d\r\n\r\n", ofsPwr);

    return AT_OK;
}

static at_result_e at_ofspwr_set(const char *param)
{
    int  ofsPwr;
    char newline;

    if ((2 == sscanf(param, "%d%c", &ofsPwr, &newline)) && (ofsPwr >= -4) && (ofsPwr <= 4) && ('\r' == newline)) {
        MacSet(OFFSET_POWER, &ofsPwr);

        return AT_OK;
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_ptab_get(const char *param)
{
    uint16_t powerTable[61 * 3] = {0};

    MacGet(ALL_POWER_OFFSET, powerTable);
    uart_ringbuffer_put("+PTAB:%02X,%04X,%04X", powerTable[0], powerTable[1], powerTable[2]);
    for (int i = 1; i < 61; i++) {
        uart_ringbuffer_put(";%02X,%04X,%04X", powerTable[i * 3], powerTable[i * 3 + 1], powerTable[i * 3 + 2]);
    }
    uart_ringbuffer_put("\r\n");

    return AT_OK;
}

static at_result_e at_ptab_set(const char *param)
{
    int param_len = strlen(param);
    if ((charNum(param, ';') != 60) || (60 * 13 + 14 != param_len)) {
        return AT_PARAM_ERROR;
    } else {
        int32_t  i                  = 0;
        uint32_t tmp[5]             = {0};
        uint16_t powerTable[61 * 3] = {0};
        for (i = 0; i < 60; i++) {
            if ((12 != charIndex(param + i * 13, ';')) ||
                (5 != sscanf(param + i * 13, "%02lx,%02lx%02lx,%02lx%02lx", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4]))) {
                return AT_PARAM_ERROR;
            } else {
                powerTable[i * 3]     = tmp[0];
                powerTable[i * 3 + 1] = (tmp[1] << 8) | tmp[2];
                powerTable[i * 3 + 2] = (tmp[3] << 8) | tmp[4];
            }
        }
        if (5 != sscanf(param + i * 13, "%02lx,%02lx%02lx,%02lx%02lx", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4])) {
            return AT_PARAM_ERROR;
        } else {
            powerTable[i * 3]     = tmp[0];
            powerTable[i * 3 + 1] = (tmp[1] << 8) | tmp[2];
            powerTable[i * 3 + 2] = (tmp[3] << 8) | tmp[4];
            MacSet(ALL_POWER_OFFSET, powerTable);

            return AT_OK;
        }
    }
}

static at_result_e at_ofsrssi_get(const char *param)
{
    int rssiOffset = 0;

    MacGet(OFFSET_RSSI, &rssiOffset);
    uart_ringbuffer_put("+OFSRSSI:%d\r\n", rssiOffset);

    return AT_OK;
}

static at_result_e at_ofsrssi_set(const char *param)
{
    int      rssiOffset;
    uint16_t save = 1;
    char     newline;

    if (((2 == sscanf(param, "%d%c", &rssiOffset, &newline)) && ('\r' == newline)) ||
        ((3 == sscanf(param, "%d;%hu%c", &rssiOffset, &save, &newline)) && (save <= 1) && ('\r' == newline))) {
        if (g_app_param.initCfg.advancedCfg.rssiOffset != rssiOffset) {
            g_app_param.initCfg.advancedCfg.rssiOffset = rssiOffset;
            if (save) {
                app_param_set((uint8_t *)&g_app_param, sizeof(g_app_param));
            }
        }
        MacSet(OFFSET_RSSI, &g_app_param.initCfg.advancedCfg.rssiOffset);

        return AT_OK;
    } else {
        return AT_PARAM_ERROR;
    }
}

static at_result_e at_wreg_set(const char *param)
{
    int     param_len       = strlen(param);
    int32_t semicolon_count = charNum(param, ';');
    if (semicolon_count * 18 + 19 != param_len) {
        return AT_PARAM_ERROR;
    } else {
        uint32_t tmp[8] = {0};
        uint32_t arg_in[semicolon_count * 2 + 3];
        for (int i = 0; i < semicolon_count; i++) {
            if ((17 != charIndex(param + i * 18, ';')) || (8 != charIndex(param + i * 18, ',')) ||
                (8 != sscanf(param + i * 18, "%02lx%02lx%02lx%02lx,%02lx%02lx%02lx%02lx", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5], &tmp[6], &tmp[7]))) {
                return AT_PARAM_ERROR;
            } else {
                arg_in[i * 2 + 1] = (tmp[0] << 24) | (tmp[1] << 16) | (tmp[2] << 8) | tmp[3];
                arg_in[i * 2 + 2] = (tmp[4] << 24) | (tmp[5] << 16) | (tmp[6] << 8) | tmp[7];
            }
        }
        if ((8 != charIndex(param + semicolon_count * 18, ',')) ||
            (8 != sscanf(param + semicolon_count * 18, "%02lx%02lx%02lx%02lx,%02lx%02lx%02lx%02lx", &tmp[0], &tmp[1], &tmp[2], &tmp[3], &tmp[4], &tmp[5], &tmp[6], &tmp[7]))) {
            return AT_PARAM_ERROR;
        } else {
            arg_in[semicolon_count * 2 + 1] = (tmp[0] << 24) | (tmp[1] << 16) | (tmp[2] << 8) | tmp[3];
            arg_in[semicolon_count * 2 + 2] = (tmp[4] << 24) | (tmp[5] << 16) | (tmp[6] << 8) | tmp[7];
            arg_in[0]                       = semicolon_count + 1;
            for (uint32_t i = 0; i < arg_in[0]; i++) {
                uint32_t reg[2] = {arg_in[i * 2 + 1], arg_in[i * 2 + 2]};
                MacSet(WRITE_REG, reg);
            }

            return AT_OK;
        }
    }
}

static at_result_e at_ictf_set(const char *param)
{
    return AT_OK;
}

void usr_cmd_init(void)
{
    at_command_t at_cmds[] = {
        {.cmd_str = AT,            .helpstring = AT_HELP,     .get = NULL,             .set = NULL,             .run = at_run           },
        {.cmd_str = AT_RST,        .helpstring = AT_RST_HELP, .get = NULL,             .set = NULL,             .run = at_rst_run       },
        {.cmd_str = AT_RSTPARA,    .helpstring = NULL,        .get = NULL,             .set = NULL,             .run = at_rstpara_run   },
        {.cmd_str = AT_BAUDRATE,   .helpstring = NULL,        .get = at_baudrate_get,  .set = at_baudrate_set,  .run = NULL             },
        {.cmd_str = AT_DEVMODE,    .helpstring = NULL,        .get = at_devmode_get,   .set = at_devmode_set,   .run = NULL             },
        {.cmd_str = AT_FREQCFG,    .helpstring = NULL,        .get = at_freqcfg_get,   .set = at_freqcfg_set,   .run = NULL             },
        {.cmd_str = AT_TXP,        .helpstring = NULL,        .get = at_txp_get,       .set = at_txp_set,       .run = NULL             },
        {.cmd_str = AT_RATE,       .helpstring = NULL,        .get = at_rate_get,      .set = at_rate_set,      .run = NULL             },
        {.cmd_str = AT_VER,        .helpstring = NULL,        .get = at_ver_get,       .set = NULL,             .run = NULL             },
        {.cmd_str = AT_SENDB,      .helpstring = NULL,        .get = NULL,             .set = at_send_set,      .run = NULL             },

        {.cmd_str = AT_DEVEUI,     .helpstring = NULL,        .get = at_deveui_get,    .set = at_deveui_set,    .run = NULL             },
        {.cmd_str = AT_SENDPOL,    .helpstring = NULL,        .get = at_sendpol_get,   .set = at_sendpol_set,   .run = NULL             },
        {.cmd_str = AT_SEC,        .helpstring = NULL,        .get = at_sec_get,       .set = at_sec_set,       .run = NULL             },
        {.cmd_str = AT_PWRCTRL,    .helpstring = NULL,        .get = at_pwrctrl_get,   .set = at_pwrctrl_set,   .run = NULL             },
        {.cmd_str = AT_RATECTRL,   .helpstring = NULL,        .get = at_ratectrl_get,  .set = at_ratectrl_set,  .run = NULL             },
        {.cmd_str = AT_WAKEUPCFG,  .helpstring = NULL,        .get = at_wakeupcfg_get, .set = at_wakeupcfg_set, .run = NULL             },
        {.cmd_str = AT_WAKEUPCB,   .helpstring = NULL,        .get = at_wakeupcb_get,  .set = at_wakeupcb_set,  .run = NULL             },
        {.cmd_str = AT_TIMEOUT,    .helpstring = NULL,        .get = at_timeout_get,   .set = at_timeout_set,   .run = NULL             },
        {.cmd_str = AT_JOINTHR,    .helpstring = NULL,        .get = at_jointhr_get,   .set = at_jointhr_set,   .run = NULL             },
        {.cmd_str = AT_BOOT,       .helpstring = NULL,        .get = at_boot_get,      .set = NULL,             .run = NULL             },
        {.cmd_str = AT_PERIOD,     .helpstring = NULL,        .get = at_period_get,    .set = NULL,             .run = NULL             },
        {.cmd_str = AT_NWKINFO,    .helpstring = NULL,        .get = at_nwkinfo_get,   .set = NULL,             .run = NULL             },
        {.cmd_str = AT_TXSTATUS,   .helpstring = NULL,        .get = at_txstatus_get,  .set = NULL,             .run = NULL             },
        {.cmd_str = AT_DIS,        .helpstring = NULL,        .get = NULL,             .set = NULL,             .run = at_dis_run       },
        {.cmd_str = AT_JOIN,       .helpstring = NULL,        .get = NULL,             .set = at_join_set,      .run = NULL             },
        {.cmd_str = AT_ENTERSLEEP, .helpstring = NULL,        .get = NULL,             .set = NULL,             .run = at_entersleep_run},
        {.cmd_str = AT_LISTEN,     .helpstring = NULL,        .get = NULL,             .set = at_listen_set,    .run = NULL             },
        {.cmd_str = AT_CASCADE,    .helpstring = NULL,        .get = NULL,             .set = at_cascade_set,   .run = NULL             },
        {.cmd_str = AT_FREQSLOT,   .helpstring = NULL,        .get = at_freqslot_get,  .set = at_freqslot_set,  .run = NULL             },

        {.cmd_str = AT_OTAFLASH,   .helpstring = NULL,        .get = NULL,             .set = at_otaflash_set,  .run = NULL             },
        {.cmd_str = AT_OTASTART,   .helpstring = NULL,        .get = NULL,             .set = at_otastart_set,  .run = NULL             },
        {.cmd_str = AT_PRINTMODE,  .helpstring = NULL,        .get = NULL,             .set = at_printmode_set, .run = NULL             },

        {.cmd_str = AT_UID,        .helpstring = NULL,        .get = at_uid_get,       .set = NULL,             .run = NULL             },
        {.cmd_str = AT_WORKMODE,   .helpstring = NULL,        .get = NULL,             .set = at_workmode_set,  .run = NULL             },
        {.cmd_str = AT_FREQ,       .helpstring = NULL,        .get = at_freqcfg_get,   .set = at_freqcfg_set,   .run = NULL             },
        {.cmd_str = AT_OFSFREQ,    .helpstring = NULL,        .get = at_ofsfreq_get,   .set = at_ofsfreq_set,   .run = NULL             },
        {.cmd_str = AT_OFSPWR,     .helpstring = NULL,        .get = at_ofspwr_get,    .set = at_ofspwr_set,    .run = NULL             },
        {.cmd_str = AT_PTAB,       .helpstring = NULL,        .get = at_ptab_get,      .set = at_ptab_set,      .run = NULL             },
        {.cmd_str = AT_OFSRSSI,    .helpstring = NULL,        .get = at_ofsrssi_get,   .set = at_ofsrssi_set,   .run = NULL             },
        {.cmd_str = AT_WREG,       .helpstring = NULL,        .get = NULL,             .set = at_wreg_set,      .run = NULL             },
        {.cmd_str = AT_ICTF,       .helpstring = NULL,        .get = NULL,             .set = at_ictf_set,      .run = NULL             },
    };

    app_param_get((uint8_t *)&g_app_param, sizeof(app_param_t));
    uart_drv_init(g_app_param.baudRate);

    at_cmd_init(at_cmds, sizeof(at_cmds) / sizeof(at_command_t));
    if ((g_app_param.initCfg.basicCfg.deviceMode <= MAC_WAN_SYNC_C)) {
        if (MacInit(&g_app_param.initCfg) != MAC_SUCCESS) {
            uart_ringbuffer_put("MacInit Failed\r\n");
        }
    }
}
