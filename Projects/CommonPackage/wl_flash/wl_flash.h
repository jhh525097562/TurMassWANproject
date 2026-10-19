#ifndef __WL_FLASH_H__
#define __WL_FLASH_H__

#include <stdint.h>

#pragma pack(push)
#pragma pack(1)
typedef struct wl_state
{
	uint32_t wr_pos; /*!< 已经写入数据的指针位置 */
	uint32_t rd_pos;
	uint16_t item_num; /*!< 均衡区的item数量*/
} wl_state_t;

typedef struct wl_config
{
	uint32_t start_addr; /*!< 储存器的起始地址 */
	uint32_t mem_size;	 /*!< 储存器的结束地址(尺寸) */
	uint32_t item_size;	 /*!< 一条数据的长度 */
	uint16_t crc;		 /*!< CRC 校验 */
} wl_config_t;

typedef struct wl_flash
{
	wl_state_t	state; /* 状态配置 */
	wl_config_t cfg;   /* Flash参数 */
} wl_flash_t;
#pragma pack(pop)

/**
 * @brief        均衡flash区域使用config参数进行初始化。
 * @param[in]    flash: 均衡flash的结构体指针
 * @retval       0：成功
 * @retval       -1：失败
 */
int32_t wl_flash_init(wl_flash_t *flash);

/**
 * @brief        从均衡flash区域读出有效数据。
 * @param[in]    flash: 均衡flash的结构体指针
 * @param[in]    buf: 读取数据存储空间地址
 * @param[in]    len: 读取数据长度
 * @retval       0：成功
 * @retval       -1：未找到有效数据位置
 * @retval       -2：CRC校验数据失败
 */
int32_t wl_flash_read(wl_flash_t *flash, uint8_t *buf, int len);

/**
 * @brief        从均衡flash区域写入有效数据。
 * @param[in]    flash: 均衡flash的结构体指针
 * @param[in]    buf: 写入数据存储空间地址
 * @param[in]    len: 写入数据长度
 * @retval       0：成功
 * @retval       -1：未找到有效数据位置
 */
int32_t wl_flash_write(wl_flash_t *flash, uint8_t *buf, int len);

#endif
