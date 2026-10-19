#include <stdio.h>
#include <string.h>

#include "mac_api.h"
#include "tk8620_soc.h"
#include "at_cmd.h"
#include "at_param.h"
#include "at_parser.h"
#include "uart_drv.h"
#include "param_parser.h"
#include "trace_drv.h"
#include "tk_printf.h"

#define WAKEUP_WAIT_MCU      20
#define WAKEUP_WAIT_DATA     5000
#define SLOT_NOTIFY_OFFSET   5
#define SLOT_NOTIFY_INTERVAL 10

extern sensi_info_t g_sensi;
extern app_param_t  g_app_param;
static uint8_t      sRcvBuf[MAX_DATA_LENGTH] = {0};
static uint8_t      sUartBuf[32]             = {0};

static void wakeup_cb_proc(void);
static void software_info_printf(void);

/**
 * @brief
 * @return int
 */
int main(void)
{
    uint8_t        boot;
    uint64_t       start_tick;
    MacStatusEvent event;
    MacStatusInfo  info;
    wdt_init_t     wdt_param = {.mode = RESET_MODE, .count = 6000};
    MacRcvDataInfo rcvInfo   = {.data = sRcvBuf};

    trace_drv_start();

    usr_cmd_init();

    eclic_priority_group_set(ECLIC_PRIGROUP_LEVEL3_PRIO0); // 10us
    eclic_irq_enable(TIMER1_IRQn, 0, 0);
    eclic_irq_enable(TIMER2_IRQn, 0, 0);
    eclic_global_interrupt_enable();

    wdt_init(&wdt_param); // 7us
    wdt_enable();

    MacGet(BOOT_MODE, &boot);
    if (boot > 0) {
        if (boot != 3) {
            wakeup_cb_proc();
            delay_ms(WAKEUP_WAIT_MCU);
            software_info_printf();
        } else {
            start_tick = SysTimer_GetLoadValue() >> 5;
        }
    } else {
        software_info_printf();
    }

    while (1) {
        at_cmd_process();
        uart_fifo_transmit();
        wdt_feed();

        if (MacCheckStatus(&event, &info)) {
            if (g_sensi.flag > 0) {
                if ((g_sensi.frame_cnt > 0) && (g_sensi.frame_cnt != info.slotIrqInfo.slotPeriodCnt)) {
                    if (2 == g_sensi.flag) {
                        g_sensi.data_success1 = g_sensi.data_cnt * 100 / g_sensi.frame_cnt;
                        g_sensi.data_success2 = g_sensi.data_cnt * 1000 / g_sensi.frame_cnt % 10;
                    } else {
                        g_sensi.data_success1 = g_sensi.data_cnt * 50 / g_sensi.frame_cnt;
                        g_sensi.data_success2 = g_sensi.data_cnt * 500 / g_sensi.frame_cnt % 10;
                    }
                }
                if (info.slotIrqInfo.slotPeriodCnt < g_sensi.frame_cnt) {
                    g_sensi.bcn_cnt       = 0;
                    g_sensi.data_cnt      = 0;
                    g_sensi.data_success1 = 0;
                    g_sensi.data_success2 = 0;
                }

                if (0 == info.slotIrqInfo.slotIdx) {
                    if ((MAC_RX_DONE == info.slotIrqInfo.slotIrq) &&
                        ((0 == g_sensi.bcn_cnt) || (g_sensi.frame_cnt < info.slotIrqInfo.slotPeriodCnt))) {
                        g_sensi.bcn_cnt++;
                    }
                } else if (MacRcvData(&rcvInfo) == MAC_SUCCESS) {
                    g_sensi.data_cnt++;
                }
                g_sensi.frame_cnt = info.slotIrqInfo.slotPeriodCnt;
                if (2 == g_sensi.flag) {
                    tk_printf("BCN_COUNT %u, DATA_COUNT %u, FRAME_COUNT %u, BCN_RATE %u.%u%%, BCN_SNR %d, BCN_RSSI %d, BCN_CFO %d, DATA_RATE %u.%u%%, DATA_SNR %d, DATA_RSSI %d\r\n",
                              g_sensi.bcn_cnt, g_sensi.data_cnt, g_sensi.frame_cnt, g_sensi.bcn_cnt * 100 / g_sensi.frame_cnt,
                              g_sensi.bcn_cnt * 1000 / g_sensi.frame_cnt % 10, info.nwkStatusInfo.bcnInfo.rssi, info.nwkStatusInfo.bcnInfo.snr,
                              (int)info.nwkStatusInfo.bcnInfo.freq, g_sensi.data_success1, g_sensi.data_success2, rcvInfo.snr, rcvInfo.rssi);
                } else {
                    tk_printf("BCN_COUNT %u, DATA_COUNT %u, FRAME_COUNT %u, BCN_RATE %u.%u%%, DATA_RATE %u.%u%%, SNR %d, RSSI %d\r\n",
                              g_sensi.bcn_cnt, g_sensi.data_cnt, g_sensi.frame_cnt, g_sensi.bcn_cnt * 100 / g_sensi.frame_cnt,
                              g_sensi.bcn_cnt * 1000 / g_sensi.frame_cnt % 10, g_sensi.data_success1,
                              g_sensi.data_success2, rcvInfo.snr, rcvInfo.rssi);
                }
            } else {
                if (NWK_EVENT == event) {
                    if (info.nwkStatusInfo.wORCfg.period > 0) {
                        memcpy(&g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg, &info.nwkStatusInfo.wORCfg, sizeof(info.nwkStatusInfo.wORCfg));
                        if (MAC_WAKEUP_GPIO == g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc) {
                            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_GPIO_WIRELESS;
                        } else if ((MAC_WAKEUP_TIMER == g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc) &&
                                   (g_app_param.initCfg.advancedCfg.sleepCfg.timerSrcCfg.timer > 100)) {
                            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_TIMER_WIRELESS;
                        } else if (MAC_WAKEUP_GPIO_TIMER == g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc) {
                            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_GPIO_TIMER_WIRELESS;
                        } else {
                            g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpSrc = MAC_WAKEUP_WIRELESS;
                        }
                    }
                    uart_ringbuffer_put("+NWKINFO:%d\r\n", info.nwkStatusInfo.status);
                    if (NWK_HEARTBEAT_TIMEOUT == info.nwkStatusInfo.status) {
                        if (g_app_param.initCfg.basicCfg.deviceMode <= MAC_LAN_ASYN) {
                            uart_ringbuffer_put("+NWKINFO:1\r\n");
                        } else {
                            uart_ringbuffer_put("+NWKINFO:2\r\n");
                        }
                    }
                    if ((info.nwkStatusInfo.status <= NWK_SEARCH_BRD) || (NWK_HEARTBEAT_TIMEOUT == info.nwkStatusInfo.status) ||
                        ((NWK_JOIN == info.nwkStatusInfo.status) && (g_app_param.initCfg.basicCfg.deviceMode >= MAC_LAN_ASYN))) {
                        uart_ringbuffer_put("%lu\r\n%lu\r\n",
                                            info.nwkStatusInfo.bcnInfo.freq, info.nwkStatusInfo.brdInfo.freq);
                    } else if (info.nwkStatusInfo.status <= NWK_SUCCESS) {
                        if (g_app_param.initCfg.basicCfg.deviceMode >= MAC_WAN_SYNC_A) {
                            uart_ringbuffer_put("%lu,%d,%d\r\n",
                                                info.nwkStatusInfo.bcnInfo.freq, info.nwkStatusInfo.bcnInfo.rssi, info.nwkStatusInfo.bcnInfo.snr);
                        } else {
                            uart_ringbuffer_put("%lu,%d,%d\r\n%lu,%d,%d\r\n",
                                                info.nwkStatusInfo.bcnInfo.freq, info.nwkStatusInfo.bcnInfo.rssi, info.nwkStatusInfo.bcnInfo.snr,
                                                info.nwkStatusInfo.brdInfo.freq, info.nwkStatusInfo.brdInfo.rssi, info.nwkStatusInfo.brdInfo.snr);
                        }
                    }
                    if (NWK_SUCCESS == info.nwkStatusInfo.status) {
                        uart_ringbuffer_put("%d,%d,%d,%d,%u,%u,%u,%u,",
                                            info.nwkStatusInfo.joinInfo.joinType, info.nwkStatusInfo.joinInfo.rssi, info.nwkStatusInfo.joinInfo.snr,
                                            info.nwkStatusInfo.joinInfo.addrMode, info.nwkStatusInfo.joinInfo.nwkId, info.nwkStatusInfo.joinInfo.nwkAddr,
                                            info.nwkStatusInfo.joinInfo.upIdx, info.nwkStatusInfo.joinInfo.downIdx);
                        for (int i = sizeof(info.nwkStatusInfo.joinInfo.gatewayId) - 1; i >= 0; i--) {
                            uart_ringbuffer_put("%02X", info.nwkStatusInfo.joinInfo.gatewayId[i]);
                        }
                        uart_ringbuffer_put("\r\n");
                    }
                } else if (TX_EVENT == event) {
                    uart_ringbuffer_put("+TXSTATUS:%d\r\n", info.txStatus);
                } else if ((RX_EVENT == event) || (RX_DATA_ACK_EVENT == event)) {
                    if (3 == boot) {
                        boot = 0;
                        wakeup_cb_proc();
                        delay_ms(20);
                        software_info_printf();
                    }
                    if (RX_DATA_ACK_EVENT == event) {
                        uart_ringbuffer_put("+TXSTATUS:%d\r\n", info.txStatus);
                    }
                    if (MacRcvData(&rcvInfo) == MAC_SUCCESS) {
                        uint16_t turn   = rcvInfo.len / (sizeof(sUartBuf) / 2);
                        uint16_t remain = rcvInfo.len % (sizeof(sUartBuf) / 2);
                        uart_ringbuffer_put("+DI:%d,%lu,%lu,%d,%d,%u,%u,", info.slotIrqInfo.slotIdx, rcvInfo.srcAddr, rcvInfo.dstAddr, rcvInfo.rssi,
                                            rcvInfo.snr, rcvInfo.port, rcvInfo.len);
                        for (uint16_t i = 0; i < turn; i++) {
                            str_to_hex((char *)&sRcvBuf[i * (sizeof(sUartBuf) / 2)], (char *)sUartBuf, sizeof(sUartBuf));
                            uart_ringbuffer_data_put(sUartBuf, sizeof(sUartBuf));
                        }
                        if (remain > 0) {
                            str_to_hex((char *)&sRcvBuf[turn * (sizeof(sUartBuf) / 2)], (char *)sUartBuf, remain * 2);
                            uart_ringbuffer_data_put(sUartBuf, remain * 2);
                        }
                        uart_ringbuffer_data_put((uint8_t *)"\r\n", 2);
                    }
                }
            }
        } else if (3 == boot) {
            if (((SysTimer_GetLoadValue() >> 5) - start_tick) > (g_app_param.initCfg.advancedCfg.sleepCfg.wORCfg.period + WAKEUP_WAIT_DATA) * 1000) {
                boot = 0;
                MacCtrl(ENTER_SLEEP, NULL);
            }
        }
    }
}

static void wakeup_cb_proc(void)
{
    gpio_keep_set(DISABLE);

    switch (g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.trigType) {
        case 1: // 下降沿脉冲
            iomux_set(g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, IOMUX_GPIO);
            gpio_init(GPIOA, &(gpio_init_t){.pin = g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_UP});
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_HIGH);
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_LOW);
            break;

        case 2: // 上升沿脉冲
            iomux_set(g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, IOMUX_GPIO);
            gpio_init(GPIOA, &(gpio_init_t){.pin = g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN});
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_LOW);
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_HIGH);
            break;

        case 3: // 持续高电平
            iomux_set(g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, IOMUX_GPIO);
            gpio_init(GPIOA, &(gpio_init_t){.pin = g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_DOWN});
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_HIGH);
            break;

        case 4: // 持续低电平
            iomux_set(g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, IOMUX_GPIO);
            gpio_init(GPIOA, &(gpio_init_t){.pin = g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, .dir = GPIO_DIR_OUT, .pull = GPIO_PULL_UP});
            gpio_pin_write(GPIOA, g_app_param.initCfg.advancedCfg.sleepCfg.wakeUpCb.pinIdx, GPIO_PIN_LOW);
            break;

        default:
            break;
    }
}

static void software_info_printf(void)
{
    uart_ringbuffer_data_put((uint8_t *)"MAC AT CMD!\r\n", 13);
    uart_ringbuffer_data_put((uint8_t *)"compile time: ", 14);
    uart_ringbuffer_data_put((uint8_t *)__DATE__, 11);
    uart_ringbuffer_data_put((uint8_t *)" ", 1);
    uart_ringbuffer_data_put((uint8_t *)__TIME__, 8);
    uart_ringbuffer_data_put((uint8_t *)".\r\n", 3);
}
