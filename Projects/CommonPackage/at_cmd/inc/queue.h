/* --------------------------------------------------------------------------
 * Copyright (c) Taolink Technologies Co., Ltd. 2021. All rights reserved.
 * File       : queue.h
 * Description: queue management

 * Change Logs:
 * Date           Author       Notes
 *
 * -------------------------------------------------------------------------- */
#ifndef __QUEUE_H__
#define __QUEUE_H__

/* Includes ------------------------------------------------------------------*/
/* Exported types ------------------------------------------------------------*/

typedef struct {
    uint16_t queue_read_idx;   /* read index in the queue */
    uint16_t queue_write_idx;  /* write index in the queue */
    uint16_t queue_nb_element; /* number of element in the queue */
    uint16_t queue_size;       /* size in bytes if the queue */
    uint8_t *queue_buff;       /* queue buffer pointer */
    uint8_t  queue_full;       /* manage when queue_write_idx is equel to read_idx after adding */
} queue_param_t;

/* Exported constants --------------------------------------------------------*/
/* External variables --------------------------------------------------------*/
/* Exported macros -----------------------------------------------------------*/
/* Exported functions ------------------------------------------------------- */

void circular_queue_init(queue_param_t *queue, uint8_t *queue_buff, uint16_t queue_size);
int  circular_queue_add_sense(queue_param_t *queue, uint8_t *buff, uint16_t buff_size);
int  circular_queue_add(queue_param_t *queue, uint8_t *buff, uint16_t buff_size);
int  circular_queue_sense(queue_param_t *queue);
int  circular_queue_get(queue_param_t *queue, uint8_t **buff, uint16_t *buff_size);
int  circular_queue_remove(queue_param_t *queue);

#endif
