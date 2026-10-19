/*
 * @File: Default
 * @Author: jack.lee jack.lee@taolink-tech.com
 * @Date: 2023-10-17 16:05:22
 * @LastEditors: jack.lee jack.lee@taolink-tech.com
 * @Description:
 *
 * @copyright Copyright (c) 2023 Shanghai Taolink Technologies Co., Ltd, All Rights Reserved.
 */
/**
 * @file         at_common.c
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
#include "at_common.h"
#include "uart_drv.h"

static const char *const at_err_msg[] = {
    "AT_OK\r\n",                  /* AT_OK */
    "AT_ERROR\r\n",               /* AT_ERROR */
    "AT_PARAM_ERROR\r\n",         /* AT_PARAM_ERROR */
    "AT_BUSY_ERROR\r\n",          /* AT_BUSY_ERROR */
    "AT_PARAM_OVERFLOW\r\n",      /* AT_PARAM_OVERFLOW */
    "AT_COMMUNICATION_ERROR\r\n", /* AT_COMMUNICATION_ERROR */
    "AT_RX_ERROR\r\n",            /* AT_RX_ERROR */
    "AT_NO_CLASS_B_ENABLE\r\n",   /* AT_NO_CLASS_B_ENABLE */
    "AT_PARAM_ERROR_TIME\r\n",
    "",                  /* AT_NL */
    "AT_INFO\r\n",       /* AT_INFO */
    "error unknown\r\n", /* AT_MAX */
};

void at_cmd_reply_status(at_result_e error_type)
{
    if (error_type > AT_MAX)
        error_type = AT_MAX;

    uart_ringbuffer_put(at_err_msg[error_type]);
}
