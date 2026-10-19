#include <stddef.h>
#include <string.h>
#include <stdlib.h>

#include "param_parser.h"
#include "at_common.h"

/******************** implementation **************************/
int hexstr2byte(unsigned char *dest, const char *src, int srclen)
{
    int           ret      = AT_SUCCESS;
    int           i        = 0;
    unsigned char highByte = 0, lowByte = 0;

    for (i = 0; i < srclen; i += 2) {
        /************ high byte ************/
        /* change to 0 ~ 9 in dec format */
        if (src[i] >= '0' && src[i] <= '9') {
            highByte = src[i] - '0';
        }
        /* change to 10 ~ 15 in dec format */
        else if (src[i] >= 'A' && src[i] <= 'F') /* 'A' = 65 */
        {
            highByte = src[i] - 55;
        }
        /* change to 10 ~ 15 in dec format */
        else if (src[i] >= 'a' && src[i] <= 'f') /* 'a' = 97 */
        {
            highByte = src[i] - 87;
        } else {
            ret = AT_FAIL;
            break;
        }

        /************ low byte ************/
        /* change to 0 ~ 9 in dec format */
        if (src[i + 1] >= '0' && src[i + 1] <= '9') {
            lowByte = src[i + 1] - '0';
        }
        /* change to 10 ~ 15 in dec format */
        else if (src[i + 1] >= 'A' && src[i + 1] <= 'F') /* 'A' = 65 */
        {
            lowByte = src[i + 1] - 55;
        }
        /* change to 10 ~ 15 in dec format */
        else if (src[i + 1] >= 'a' && src[i + 1] <= 'f') /* 'a' = 97 */
        {
            lowByte = src[i + 1] - 87;
        } else {
            ret = AT_FAIL;
            break;
        }

        *dest++ = (highByte << 4) | lowByte;
    }

    return ret;
}

/**
 * convert data from string to ASCII string.
 * @param source
 * @param dest
 * @param max_dest_len
 * @return
 */
int str_to_hex(const char *src, char *dest, int max_dest_len)
{
    int  i = 0, j = 0;
    char ch1, ch2;

    while (j + 1 < max_dest_len) {
        ch1 = (src[i] & 0xF0) >> 4;
        ch2 = src[i] & 0x0F;

        if (ch1 <= 9) {
            *(dest + j) = ch1 + '0';
        } else {
            *(dest + j) = ch1 + 'A' - 10;
        }

        if (ch2 <= 9) {
            *(dest + j + 1) = ch2 + '0';
        } else {
            *(dest + j + 1) = ch2 + 'A' - 10;
        }

        i++;
        j += 2;
    }

    *(dest + j) = '\0';

    return j;
}

char *int2string(int num, char *str) // 10进制
{
    int i = 0;   // 指示填充str
    if (num < 0) // 如果num为负数，将num变正
    {
        num      = -num;
        str[i++] = '-';
    }
    // 转换
    do {
        str[i++] = num % 10 + 48; // 取num最低位 字符0~9的ASCII码是48~57；简单来说数字0+48=48，ASCII码对应字符'0'
        num /= 10;                // 去掉最低位
    } while (num); // num不为0继续循环

    str[i] = '\0';

    // 确定开始调整的位置
    int j = 0;
    if (str[0] == '-') // 如果有负号，负号不用调整
    {
        j = 1; // 从第二位开始调整
        ++i;   // 由于有负号，所以交换的对称轴也要后移1位
    }
    // 对称交换
    for (; j < i / 2; j++) {
        // 对称交换两端的值 其实就是省下中间变量交换a+b的值：a=a+b;b=a-b;a=a-b;
        str[j]         = str[j] + str[i - 1 - j];
        str[i - 1 - j] = str[j] - str[i - 1 - j];
        str[j]         = str[j] - str[i - 1 - j];
    }

    return str; // 返回转换后的值
}
