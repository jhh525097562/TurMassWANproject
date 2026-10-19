/**
 * @file         at_common.h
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
#ifndef __AT_COMMON_H__
#define __AT_COMMON_H__

#include <stdio.h>

#define AT_ASSERT_RET(condition, ret) \
    do                                \
    {                                 \
        if (!(condition))             \
        {                             \
            return ret;               \
        }                             \
    } while (0)

#define AT_ASSERT_VOID(condition) \
    do                            \
    {                             \
        if (!(condition))         \
        {                         \
            return;               \
        }                         \
    } while (0)

typedef enum
{
    AT_OK = 0,
    AT_ERROR,
    AT_PARAM_ERROR,
    AT_BUSY_ERROR,
    AT_PARAM_OVERFLOW,
    AT_COMMUNICATION_ERROR,
    AT_RX_ERROR,
    AT_NO_CLASS_B_ENABLE,
    AT_PARAM_ERROR_TIME, /* slot time error */
    AT_NL,
    AT_NONE_PRINT,
    AT_MAX,
} at_result_e;

void at_cmd_reply_status(at_result_e error_type);

#endif
