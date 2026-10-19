/**
 * @file         at_parser.c
 * @brief
 * @version      v0.1
 * @author       yan.qi (yan.qi@taolink-tech.com)
 * @date         2023-02-17
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 *
 * Change Logs:
 * Date           Author          Notes
 * 2023-02-17     yan.qi          first implementation
 */
#include <string.h>
#include <stdio.h>

#include "tk8620_soc.h"
#include "at_parser.h"
#include "at_common.h"
#include "uart_drv.h"
#include "at_cmd.h"

// #define CMD_DEBUG

// clang-format off
#ifdef CMD_DEBUG
#define CMD_DBG(...) do {uart_ringbuffer_put(__VA_ARGS__);} while (0)
#else
#define CMD_DBG(...)
#endif
// clang-format on

typedef enum {
    AT_RECV_IDLE = 0,
    AT_RECV_BEGIN,
    AT_RECV_CONTENT,
    AT_RECV_END
} at_parse_state_e;

typedef struct {
    uint16_t wr_idx;
    uint16_t rd_idx;
    uint8_t  buf[CMD_SIZE];
} data_buf_t;

typedef struct {
    at_parse_state_e at_state; // at指令解析状态机
    uint8_t         *cur_ptr;
    uint8_t          at_check;         // 解析到一包at指令
    uint16_t         at_len;           // at指令内容长度
    uint8_t          at_buf[CMD_SIZE]; // at指令内容
} at_buf_t;

static volatile uint64_t last_uart_tick             = 0;
static at_command_t      g_at_commands[MAX_CMD_NUM] = {0};

static data_buf_t s_data_buf; // 来自串口的原始待解析数据
static at_buf_t   s_at_buf;   // 解析出的at指令数据

/* AT+XXX\r\n */
static at_command_t *at_cmd_check(char *cmd, int cmd_len)
{
    int   i;
    char *ptr;

    for (i = 0; ((i < MAX_CMD_NUM) && (g_at_commands[i].cmd_len != 0)); i++) {
        if (0 == strncmp(cmd, g_at_commands[i].cmd_str, g_at_commands[i].cmd_len)) {
            /* check the next char to avoid the case like:
             * input "ATZ" cmd, but compared with the registed cmd, "AT".
             * input "AT+FREQHOP" vs registed "AT+FREQ",
             * ...
             */
            ptr = cmd + g_at_commands[i].cmd_len;

            if (*ptr != '\r' && *ptr != '?' && *ptr != '=') {
                continue;
            }

            if ('=' == *ptr) {
                /* help format? */
                if ('?' == *(++ptr)) {
                    /* to avoid error input like: AT+VER=???*/
                    if (cmd_len == (g_at_commands[i].cmd_len + 2 + CMD_ENDING_SIZE)) // 2: '=', '?'
                    {
                        return (at_command_t *)&g_at_commands[i];
                    }
                }
                /* set format? */
                else {
                    /* param check of set-format cmds placed in relative function */

                    return (at_command_t *)&g_at_commands[i];
                }
            }
            /* run format? */
            else if ('\r' == *ptr) {
                /* to avoid error input like: AT+RST\r\r\n*/
                if (cmd_len == (g_at_commands[i].cmd_len + CMD_ENDING_SIZE)) {
                    return (at_command_t *)&g_at_commands[i];
                }
            }
            /* get format? */
            else if ('?' == *ptr) {
                /* to avoid error input like: AT+VER???*/
                if (cmd_len == (g_at_commands[i].cmd_len + 1 + CMD_ENDING_SIZE)) {
                    return (at_command_t *)&g_at_commands[i];
                }
            }
        }
    }

    return NULL;
}

static int at_cmd_param_check(const char *param, int param_len)
{
    int i = 0;

    for (i = 0; i < param_len; i++) {
        /* 检查是否是可显示字符，或者是否是 CR 或者 LF */
        if ((param[i] < 0x20 || param[i] > 0x7E) && param[i] != 0x0D && param[i] != 0x0A) {
            CMD_DBG("### illegal param: 0x%0X\r\n", param[i]);
            break;
        }
    }

    if (i != param_len) {
        return -1;
    }

    return 0;
}

static at_result_e at_cmd_exec(const char *cmd, int cmd_len)
{
    at_result_e   status = AT_ERROR;
    at_command_t *pCmd   = NULL;

#ifdef CMD_DEBUG
    CMD_DBG("=== at command: ===\r\n");
    CMD_DBG("-> [");
    for (int i = 0; i < cmd_len; i++) {
        CMD_DBG("%02X", cmd[i]);
    }
    CMD_DBG("]\r\n");
    CMD_DBG("-> [");
    for (int i = 0; i < cmd_len - 2; i++) {
        CMD_DBG("%c", cmd[i]);
    }
    CMD_DBG("]\r\n");
#endif

    if (NULL != (pCmd = at_cmd_check((char *)cmd, cmd_len))) {
        /* point to the string after the command */
        cmd += pCmd->cmd_len;

        switch (cmd[0]) {
            case '\r':
                /* run */
                if (pCmd->run) {
                    status = pCmd->run(cmd);
                } else {
                    uart_ringbuffer_put("+ERROR: Operation not supported\r\n");
                }
                break;

            case '?':
                /* get */
                if (pCmd->get) {
                    status = pCmd->get(cmd + 1);
                } else {
                    uart_ringbuffer_put("+ERROR: Operation not supported\r\n");
                }
                break;

            case '=':
                /* help */
                if (cmd[1] == '?') {
                    uart_ringbuffer_put("%s\r\n", pCmd->helpstring);
                    status = AT_OK;
                } else {
                    /* set */
                    if (pCmd->set) {
                        if (at_cmd_param_check((cmd + 1), (cmd_len - pCmd->cmd_len - 1)) != 0) {
                            status = AT_PARAM_ERROR;
                        } else {
                            status = pCmd->set(cmd + 1);
                        }
                    } else {
                        uart_ringbuffer_put("+ERROR: Operation not supported\r\n");
                    }
                }
                break;

            default:
                break;
        }
    } else {
        uart_ringbuffer_put("+ERROR: Illegal command\r\n");
    }

    at_cmd_reply_status(status);
    CMD_DBG("===================\r\n");

    return status;
}

static void at_cmd_parsing(uint8_t data)
{
    *s_at_buf.cur_ptr++ = data;
    s_at_buf.at_len++;

    switch (s_at_buf.at_state) {
        case AT_RECV_IDLE:
            if ('A' == data) {
                s_at_buf.at_state = AT_RECV_BEGIN;
            } else {
                s_at_buf.at_len  = 0;
                s_at_buf.cur_ptr = s_at_buf.at_buf;
            }
            break;

        case AT_RECV_BEGIN:
            if ('T' == data) {
                s_at_buf.at_state = AT_RECV_CONTENT;
            } else {
                s_at_buf.at_len   = 0;
                s_at_buf.cur_ptr  = s_at_buf.at_buf;
                s_at_buf.at_state = AT_RECV_IDLE;
            }
            break;

        case AT_RECV_CONTENT:
            if ('\r' == data) {
                s_at_buf.at_state = AT_RECV_END;
            }

            if (s_at_buf.at_len == (CMD_SIZE - 1)) {
                s_at_buf.at_len   = 0;
                s_at_buf.cur_ptr  = s_at_buf.at_buf;
                s_at_buf.at_state = AT_RECV_IDLE;

                at_cmd_reply_status(AT_PARAM_OVERFLOW);
            }

            break;

        case AT_RECV_END:
            if ('\n' == data) {
                s_at_buf.at_check = 1;
                s_at_buf.at_state = AT_RECV_IDLE;
            } else {
                s_at_buf.at_len   = 0;
                s_at_buf.cur_ptr  = s_at_buf.at_buf;
                s_at_buf.at_state = AT_RECV_IDLE;
            }
            break;

        default: break;
    }

    if (s_at_buf.at_check) {
        *s_at_buf.cur_ptr = '\0';
    }
}

RAMCODE_SECTION static void *my_memcpy(uint8_t *dest, const uint8_t *src, int count)
{
    int bytelen = count;

    while (bytelen--) {
        *dest++ = *src++;
    }
    return dest;
}

RAMCODE_SECTION static void uart_rx_isr_callback(uint8_t *data, uint8_t len)
{
    if (s_data_buf.wr_idx + len < CMD_SIZE) {
        my_memcpy(&s_data_buf.buf[s_data_buf.wr_idx], data, len);
        s_data_buf.wr_idx += len;
    } else {
        uint8_t *p = data;

        my_memcpy(&s_data_buf.buf[s_data_buf.wr_idx], p, (CMD_SIZE - s_data_buf.wr_idx));
        p += CMD_SIZE - s_data_buf.wr_idx;

        s_data_buf.wr_idx = s_data_buf.wr_idx + len - CMD_SIZE;
        if (s_data_buf.wr_idx) {
            my_memcpy(&s_data_buf.buf[0], p, s_data_buf.wr_idx);
        }
    }

    last_uart_tick = SysTimer_GetLoadValue();
}

static void at_cmd_register(at_command_t *cmds, int num)
{
    memset(g_at_commands, 0, sizeof(g_at_commands));
    for (int i = 0; i < num; i++) {
        g_at_commands[i].cmd_str    = cmds[i].cmd_str;
        g_at_commands[i].helpstring = cmds[i].helpstring;
        g_at_commands[i].cmd_len    = strlen(cmds[i].cmd_str);
        g_at_commands[i].get        = cmds[i].get;
        g_at_commands[i].set        = cmds[i].set;
        g_at_commands[i].run        = cmds[i].run;
    }
}

int at_cmd_init(at_command_t *cmds, int num)
{
    AT_ASSERT_RET(NULL != cmds, -1);
    last_uart_tick    = 0;
    s_data_buf.wr_idx = 0;
    s_data_buf.rd_idx = 0;
    s_at_buf.at_state = AT_RECV_IDLE;
    s_at_buf.at_check = 0;
    s_at_buf.at_len   = 0;
    s_at_buf.cur_ptr  = s_at_buf.at_buf;

    at_cmd_register(cmds, num);
    uart_isr_callback_register(UART0, RXIM_ITNER, uart_rx_isr_callback);

    return 0;
}

void at_cmd_process(void)
{
    uint16_t          tmp_wr_idx   = s_data_buf.wr_idx;
    uint16_t          data_buf_len = 0;
    volatile uint16_t data_idx;
    volatile uint8_t  data;

    if (s_data_buf.rd_idx != tmp_wr_idx) {
        data_buf_len = (s_data_buf.rd_idx < tmp_wr_idx) ? (tmp_wr_idx - s_data_buf.rd_idx) : (CMD_SIZE - s_data_buf.rd_idx + tmp_wr_idx);
        // uart_ringbuffer_put("-> w.%4d,r.%4d,l.%d\r\n", tmp_wr_idx, s_data_buf.rd_idx, data_buf_len);

        for (data_idx = 0; data_idx < data_buf_len;) {
            if (s_data_buf.rd_idx + data_idx < CMD_SIZE) {
                data = s_data_buf.buf[s_data_buf.rd_idx + data_idx];
            } else {
                data = s_data_buf.buf[s_data_buf.rd_idx + data_idx - CMD_SIZE];
            }

            at_cmd_parsing(data);
            data_idx++;

            if (s_at_buf.at_check) {
                break;
            }
        }

        if (s_data_buf.rd_idx + data_idx < CMD_SIZE) {
            s_data_buf.rd_idx = s_data_buf.rd_idx + data_idx;
        } else {
            s_data_buf.rd_idx = s_data_buf.rd_idx + data_idx - CMD_SIZE;
        }

        if (s_at_buf.at_check) {
            at_cmd_exec((char *)s_at_buf.at_buf, s_at_buf.at_len);
            s_at_buf.at_check = 0;
            s_at_buf.at_len   = 0;
            s_at_buf.cur_ptr  = s_at_buf.at_buf;
            s_at_buf.at_state = AT_RECV_IDLE;
        }
    }
}

at_result_e remote_at_cmd_exec(const char *cmd, uint16_t cmd_len)
{
    return at_cmd_exec(cmd, cmd_len);
}
