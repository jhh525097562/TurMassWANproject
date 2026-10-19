#include "wl_flash.h"
#include "flash_hal.h"
#include "crc.h"
#include "tk_printf.h"

#include <stddef.h>
#include <stdlib.h>
#include <string.h>

#define DATA_INVALID (0X0000)
#define DATA_UNUSED	 (0XFFFF)

// #define WL_FLASH_DEBUG

/**
 * @brief        均衡flash区域使用config参数进行初始化。
 * @param[in]    flash: 均衡flash的结构体指针
 * @retval       0：成功
 */
int32_t wl_flash_init(wl_flash_t *flash)
{
	int32_t		ret		  = 0;
	int32_t		ret1	  = 0;
	int32_t		ret2	  = 0;
	uint16_t	crc_value = 0;
	uint16_t	data_len  = 0;
	wl_config_t config;

	flash->state.item_num = (((flash->cfg.mem_size >> 1) - sizeof(wl_config_t)) / flash->cfg.item_size) << 1;

	flash_user_read(flash->cfg.start_addr, (uint8_t *)(&config), sizeof(wl_config_t));
	crc_value	   = crc16((uint8_t *)(&config), sizeof(wl_config_t) - sizeof(uint16_t));
	flash->cfg.crc = crc16((uint8_t *)(&flash->cfg), sizeof(wl_config_t) - sizeof(uint16_t));
	if (crc_value == flash->cfg.crc)
	{
		ret1 = 0;
	}
	else
	{
		for (int i = flash->cfg.start_addr; i < flash->cfg.start_addr + (flash->cfg.mem_size >> 1); i = i + 4096)
		{
			flash_user_sector_erase(i);
		}
		flash_user_write(flash->cfg.start_addr, (uint8_t *)(&flash->cfg), sizeof(wl_config_t));
		ret1 = -1;
	}

	flash_user_read(flash->cfg.start_addr + (flash->cfg.mem_size >> 1), (uint8_t *)(&config), sizeof(wl_config_t));
	crc_value = crc16((uint8_t *)(&config), sizeof(wl_config_t) - sizeof(uint16_t));
	if (crc_value == flash->cfg.crc)
	{
		ret2 = 0;
	}
	else
	{
		for (int i = flash->cfg.start_addr + (flash->cfg.mem_size >> 1); i < flash->cfg.start_addr + flash->cfg.mem_size; i = i + 4096)
		{
			flash_user_sector_erase(i);
		}
		flash_user_write(flash->cfg.start_addr + (flash->cfg.mem_size >> 1), (uint8_t *)(&flash->cfg), sizeof(wl_config_t));
		ret2 = -1;
	}

	if (ret1 && ret2)
	{
		flash->state.wr_pos = flash->cfg.start_addr + sizeof(wl_config_t);
		flash->state.rd_pos = flash->cfg.start_addr + sizeof(wl_config_t);
	}
	else
	{
		flash->state.rd_pos = 0;
		for (int i = flash->cfg.start_addr + sizeof(wl_config_t); i < flash->cfg.start_addr + (flash->cfg.mem_size >> 1); i = i + flash->cfg.item_size + 4)
		{
			flash_user_read(i, (uint8_t *)&data_len, 2);
			if ((DATA_UNUSED != data_len) && (DATA_INVALID != data_len))
			{
				flash->state.rd_pos = i;
				flash->state.wr_pos = flash->state.rd_pos + flash->cfg.item_size + 4;
				if ((flash->state.wr_pos + flash->cfg.item_size + 4) > (flash->cfg.start_addr + (flash->cfg.mem_size >> 1)))
				{
					flash->state.wr_pos = flash->cfg.start_addr + (flash->cfg.mem_size >> 1) + sizeof(wl_config_t);
				}
				break;
			}

			if (i == (flash->cfg.start_addr + sizeof(wl_config_t) + (flash->cfg.item_size + 4) * ((flash->state.item_num >> 2) - 1)))
			{
				for (int j = flash->cfg.start_addr + (flash->cfg.mem_size >> 1) + sizeof(wl_config_t); j < flash->cfg.start_addr + flash->cfg.mem_size; j = j + flash->cfg.item_size + 4)
				{
					flash_user_read(j, (uint8_t *)&data_len, 2);
					if ((DATA_UNUSED != data_len) && (DATA_INVALID != data_len))
					{
						flash->state.rd_pos = j;
						flash->state.wr_pos = flash->state.rd_pos + flash->cfg.item_size + 4;
						if ((flash->state.wr_pos + flash->cfg.item_size + 4) > (flash->cfg.start_addr + flash->cfg.mem_size))
						{
							flash->state.wr_pos = flash->cfg.start_addr + sizeof(wl_config_t);
						}
						break;
					}
				}
			}
		}

		if (flash->state.rd_pos == 0)
		{
			flash->state.wr_pos = flash->cfg.start_addr + sizeof(wl_config_t);
			flash->state.rd_pos = flash->cfg.start_addr + sizeof(wl_config_t);
		}
	}
#ifdef WL_FLASH_DEBUG
	tk_printf("rd_pos: %d\n", flash->state.rd_pos);
	tk_printf("wr_pos: %d\n", flash->state.wr_pos);
#endif

	return ret;
}

/**
 * @brief        从均衡flash区域读出有效数据。
 * @param[in]    flash: 均衡flash的结构体指针
 * @param[in]    buf: 读取数据存储空间地址
 * @param[in]    len: 读取数据长度
 * @retval       0：成功
 * @retval       -1：读取的数据太长
 * @retval       -2：申请内存失败
 * @retval       -3：CRC校验数据失败
 */
int32_t wl_flash_read(wl_flash_t *flash, uint8_t *buf, int len)
{
	int32_t	 ret	  = 0;
	uint16_t crc_val  = 0;
	uint16_t crc_tmp  = 0;
	uint16_t data_len = 0;
	uint8_t *data	  = NULL;

	if (len > flash->cfg.item_size)
	{
		ret = -1;
		goto out;
	}

	data = malloc(flash->cfg.item_size + 4);
	if (data == NULL)
	{
		ret = -2;
		goto out;
	}

	flash_user_read(flash->state.rd_pos, data, flash->cfg.item_size + 4);
	data_len = data[0] + (data[1] << 8);
	crc_val	 = crc16(data + 2, data_len);
	crc_tmp	 = data[flash->cfg.item_size + 2] + (data[flash->cfg.item_size + 3] << 8);
#ifdef WL_FLASH_DEBUG
	tk_printf("read:\n");
	for (int i = 0; i < data_len + 4; i++)
	{
		tk_printf("%02x ", data[i]);
	}
	tk_printf("\n");
	tk_printf("crc_val = %04x, crc_tmp = %04x\n", crc_val, crc_tmp);
#endif
	if (crc_val == crc_tmp)
	{
		memcpy(buf, &data[2], len);
		ret = 0;
	}
	else
	{
		ret = -3;
	}

out:
	if (data != NULL)
	{
		free(data);
	}

	return ret;
}

/**
 * @brief        从均衡flash区域写入有效数据。
 * @param[in]    flash: 均衡flash的结构体指针
 * @param[in]    buf: 写入数据存储空间地址
 * @param[in]    len: 写入数据长度
 * @retval       0：成功
 * @retval       -1：写入的数据太长
 */
int32_t wl_flash_write(wl_flash_t *flash, uint8_t *buf, int len)
{
	int16_t	 ret	  = 0;
	uint16_t crc_val  = 0;
	uint16_t invalid  = 0;
	uint16_t data_len = len;

	if (len > flash->cfg.item_size)
	{
		ret = -1;
		goto out;
	}

	crc_val = crc16(buf, len);

	/* 写入长度后，尽快擦除上一次的长度，将上次存储的数据无效 */
	flash_user_write(flash->state.wr_pos, (uint8_t *)&data_len, 2);
	if (flash->state.wr_pos != flash->state.rd_pos)
	{
		flash_user_write(flash->state.rd_pos, (uint8_t *)&invalid, 2);
	}
	flash_user_write(flash->state.wr_pos + 2, buf, len);
	flash_user_write(flash->state.wr_pos + flash->cfg.item_size + 2, (uint8_t *)&crc_val, 2);

	if (flash->state.wr_pos == flash->state.rd_pos)
	{
		flash->state.wr_pos = flash->state.wr_pos + flash->cfg.item_size + 4;
	}
	else
	{
		flash->state.rd_pos = flash->state.wr_pos;
		flash->state.wr_pos = flash->state.wr_pos + flash->cfg.item_size + 4;
		if ((flash->state.wr_pos + flash->cfg.item_size + 4) > (flash->cfg.start_addr + flash->cfg.mem_size))
		{
			flash->state.wr_pos = flash->cfg.start_addr + sizeof(wl_config_t);
		}
		else if (((flash->state.wr_pos + flash->cfg.item_size + 4) > (flash->cfg.start_addr + (flash->cfg.mem_size >> 1))) && (flash->state.wr_pos < (flash->cfg.start_addr + (flash->cfg.mem_size >> 1))))
		{
			flash->state.wr_pos = flash->cfg.start_addr + (flash->cfg.mem_size >> 1) + sizeof(wl_config_t);
		}
	}

	if (flash->state.rd_pos == (flash->cfg.start_addr + sizeof(wl_config_t)))
	{
		for (int i = flash->cfg.start_addr + (flash->cfg.mem_size >> 1); i < flash->cfg.start_addr + flash->cfg.mem_size; i = i + 4096)
		{
			flash_user_sector_erase(i);
		}
		flash_user_write(flash->cfg.start_addr + (flash->cfg.mem_size >> 1), (uint8_t *)(&flash->cfg), sizeof(wl_config_t));
	}
	else if (flash->state.rd_pos == (flash->cfg.start_addr + sizeof(wl_config_t) + (flash->cfg.mem_size >> 1)))
	{
		for (int i = flash->cfg.start_addr; i < flash->cfg.start_addr + (flash->cfg.mem_size >> 1); i = i + 4096)
		{
			flash_user_sector_erase(i);
		}
		flash_user_write(flash->cfg.start_addr, (uint8_t *)(&flash->cfg), sizeof(wl_config_t));
	}

out:
#ifdef WL_FLASH_DEBUG
	tk_printf("rd_pos: %d\n", flash->state.rd_pos);
	tk_printf("wr_pos: %d\n", flash->state.wr_pos);
#endif
	return ret;
}
