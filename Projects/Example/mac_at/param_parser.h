#ifndef __PARAM_PARSER_H__
#define __PARAM_PARSER_H__

#include <stdint.h>

// #define CMD_DEBUG
// clang-format off
#ifdef CMD_DEBUG
#define CMD_DBG(...) do {at_cmd_printf(__VA_ARGS__);} while (0)
#else
#define CMD_DBG(...)
#endif
// clang-format on

#define AT_FAIL    (-1)
#define AT_SUCCESS (0)

#define AT_CLR     (0)
#define AT_SET     (1)

#define AT_YES     (1)
#define AT_NO      (0)

enum param_end_e {
    PARAM_END_SEPARATOR, /* 已“:”结尾,作为分割符 */
    PARAM_END_CR,        /* 已“\r\n”结尾,作为分割符 */
    PARAM_END_EITHER     /* 参数个数不确定的指令,作为分割符 */
};

int   hexstr2byte(unsigned char *dest, const char *src, int srclen);
int   str_to_hex(const char *src, char *dest, int max_dest_len);
char *int2string(int num, char *str);
#endif
