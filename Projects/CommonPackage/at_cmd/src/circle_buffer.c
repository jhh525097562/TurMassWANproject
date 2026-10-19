/* --------------------------------------------------------------------------
 * Copyright (c) Taolink Technologies Co., Ltd. 2021. All rights reserved.
 * File       : circle_buffer.c
 * Description: circle buffer management

 * Change Logs:
 * Date           Author       Notes
 *
 * -------------------------------------------------------------------------- */

#include "circle_buffer.h"

void circle_buffer_init(struct circle_buffer_t *circle, char *circBuffer, uint32_t circ_buff_size)
{
    circle->widx             = 0;
    circle->ridx             = 0;
    circle->charCount        = 0;
    circle->circBuffOverflow = CIRCLE_RESET;
    circle->circBuffer       = circBuffer;
    circle->circ_buff_size   = circ_buff_size;
}

circle_bool circle_buffer_writeChar(struct circle_buffer_t *circle, char *rxChar)
{
    circle->charCount++;
    if (circle->charCount == (circle->circ_buff_size + 1)) {
        circle->circBuffOverflow = CIRCLE_SET;
        circle->charCount--;

        return CIRCLE_FAILURE;
    } else {
        circle->circBuffer[circle->widx++] = *rxChar;
        if (circle->widx == circle->circ_buff_size) {
            circle->widx = 0;
        }

        return CIRCLE_SUCCESS;
    }
}

circle_bool circle_buffer_readChar(struct circle_buffer_t *circle, char *rxChar)
{
    if (circle->charCount) {
        *rxChar = circle->circBuffer[circle->ridx];
        circle->ridx++;
        if (circle->ridx == circle->circ_buff_size) {
            circle->ridx = 0;
        }
        circle->charCount--;

        return CIRCLE_SUCCESS;
    }

    return CIRCLE_FAILURE;
}
