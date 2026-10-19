/**
 * @file         at_parser.h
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
#ifndef __AT_PARSER_H__
#define __AT_PARSER_H__

#include "at_common.h"

#define MAX_CMD_NUM     44
#define CMD_SIZE        (4150)
#define CMD_ENDING      "\r\n"
#define CMD_ENDING_SIZE 2

typedef at_result_e (*at_callback_t)(const char *param);

/**
 * @brief  Structure defining an AT Command
 */
typedef struct
{
    char         *cmd_str; /* command string, after the "AT" */
    char         *helpstring;
    uint8_t       cmd_len;
    at_callback_t get; /* AT+<CMD>=?  to get the current value */
    at_callback_t set; /* AT+<CMD>=<value>  to set a value */
    at_callback_t run; /* AT+<CMD>  to run the command */
} at_command_t;

/**
 * @brief        AT指令解析功能初始化
 * @param[in]    cmds: AT指令解析模式对应的执行结构体
 */
int at_cmd_init(at_command_t *cmds, int num);

/**
 * @brief        循环处理函数
 */
void at_cmd_process(void);

/**
 * @brief        远程AT处理函数
 */
at_result_e remote_at_cmd_exec(const char *cmd, uint16_t cmd_len);

#endif
