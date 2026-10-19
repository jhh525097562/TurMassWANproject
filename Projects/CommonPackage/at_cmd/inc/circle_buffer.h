/* --------------------------------------------------------------------------
 * Copyright (c) Taolink Technologies Co., Ltd. 2021. All rights reserved.
 * File       : circle_buffer.h
 * Description: circle buffer management

 * Change Logs:
 * Date           Author       Notes
 *
 * -------------------------------------------------------------------------- */
#ifndef __CIRCLE_BUFFER_H__
#define __CIRCLE_BUFFER_H__

#include <stdint.h>

typedef enum {
    CIRCLE_RESET   = 0U,
    CIRCLE_SET     = !CIRCLE_RESET,
    CIRCLE_SUCCESS = 0U,
    CIRCLE_FAILURE = !CIRCLE_SUCCESS,
} circle_bool;

struct circle_buffer_t {
    char       *circBuffer;
    uint32_t    widx;
    uint32_t    ridx;
    uint32_t    charCount;
    circle_bool circBuffOverflow;
    uint32_t    circ_buff_size;
};

void        circle_buffer_init(struct circle_buffer_t *circle, char *circBuffer, uint32_t circ_buff_size);
circle_bool circle_buffer_writeChar(struct circle_buffer_t *circle, char *rxChar);
circle_bool circle_buffer_readChar(struct circle_buffer_t *circle, char *rxChar);

#endif
