#include "flash_hal.h"
#include "crc32.h"

/********************************************************************
 * SPI Flash Instructions list                                     *
 ********************************************************************/
/* W25Q40 Instruction Set Table 1 (Erase, Program Instructions) */
#define FLASH_WRITE_ENABLE        0x06 /* Write Enable */
#define FLASH_WRITE_ENABLE_VSR    0x50 /* Write Enable for Volatile Status Register */
#define FLASH_WRITE_DISABLE       0x04 /* Write Disable */
#define FLASH_READ_SR1            0x05 /* Read Status Register-1 */
#define FLASH_READ_SR2            0x35 /* Read Status Register-2 */
#define FLASH_WRITE_SR            0x01 /* Write Status Register */
#define FLASH_PAGE_PROGRAM        0x02 /* Page Program */
#define FLASH_SECTOR_ERASE        0x20 /* Sector Erase */
#define FLASH_BLOCK_ERASE_32KB    0x52 /* 32KB Block Erase */
#define FLASH_BLOCK_ERASE_64KB    0xD8 /* 64KB Block Erase */
#define FLASH_CHIP_ERASE          0x60 /* Chip Erase (C7h / 60h) */
#define FLASH_EP_SUSPEND          0x75 /* Erase/Program Suspend */
#define FLASH_EP_RESUME           0x7A /* Erase/Program Resume */
#define FLASH_POWER_DOWN          0xB9 /* Power-down */

/* W25Q40 Instruction Set Table 2 (Read Instructions) */
#define FLASH_READ_DATA           0x03 /* Read Data */
#define FLASH_FAST_READ           0x0B /* Fast Read */
#define FLASH_FAST_READ_DO        0x3B /* Fast Read Dual Output */
#define FLASH_FAST_READ_QO        0x6B /* Fast Read Quad Output */
#define FLASH_FAST_READ_DIO       0xBB /* Fast Read Dual I/O */
#define FLASH_FAST_READ_QIO       0xEB /* Fast Read Quad I/O */
#define FLASH_WORD_READ_QIO       0xE7 /* Word Read Quad I/O */
#define FLASH_OCT_WORD_READ_QIO   0xE3 /* Octal Word Read Quad I/O */
#define FLASH_SET_BURST           0x77 /* Set Burst with Wrap */

/* W25Q40 Instruction Set Table 3 (ID, Security Instructions) */
#define FLASH_RELEASE_POWERDOWN   0xAB /* Release Power-down/Device ID */
#define FLASH_READ_DEVICE_ID      0x90 /* Read Manufacturer/Device ID */
#define FLASH_READ_UNIQUE_ID      0x4B /* Read Unique ID Number */
#define FLASH_READ_JEDEC_ID       0x9F /* Read JEDEC ID */
#define FLASH_READ_SFDP_REG       0x5A /* Read SFDP Register */
#define FLASH_ERASE_SEC_REG       0x44 /* Erase Security Registers */
#define FLASH_PROG_SEC_REG        0x42 /* Program Security Registers */
#define FLASH_READ_SEC_REG        0x48 /* Read Security Registers */

/********************************************************************
 * Common marco defines                                            *
 ********************************************************************/
#define FLASH_PAGESIZE            0x100 /* Pagesize = 256bytes */
#define FLASH_WIP_FLAG            0x01  /* Erase/Write In Progress (WIP) flag */
#define FLASH_DUMMY_BYTE          0xA5  /* Dummy byte */
#define FLASH_SECTOR_SIZE         4096

#define LICENSE_CODE_LENGTH       (16)
#define LICENSE_CODE_ADDR         (CUSTOMER_ZONE_START_ADDR + CUSTOMER_ZONE_LENGTH - LICENSE_CODE_LENGTH)
#define CALIBRATION_ADDR          (CUSTOMER_ZONE_START_ADDR + CUSTOMER_ZONE_LENGTH - 0x1000)
#define CALIBRATION_LENGTH        (0x400)

#define CQSPI_REG_CONFIG_IDLE_LSB 31
#define CQSPI_REG_CONFIG          0x00
#define CQSPI_REG_IS_IDLE(base)                    \
    ((readl((uint8_t *)base + CQSPI_REG_CONFIG) >> \
      CQSPI_REG_CONFIG_IDLE_LSB) &                 \
     0x1)
#define CQSPI_REG_CMDCTRL_RD_BYTES_MASK  0x7
#define CQSPI_REG_CMDCTRL                0x90
#define CQSPI_REG_CMDCTRL_EXECUTE        BIT(0)
#define CQSPI_REG_CMDCTRL_INPROGRESS     BIT(1)
#define CQSPI_REG_CMDCTRL_DUMMY_LSB      7
#define CQSPI_REG_CMDCTRL_WR_BYTES_LSB   12
#define CQSPI_REG_CMDCTRL_WR_EN_LSB      15
#define CQSPI_REG_CMDCTRL_ADD_BYTES_LSB  16
#define CQSPI_REG_CMDCTRL_ADDR_EN_LSB    19
#define CQSPI_REG_CMDCTRL_RD_BYTES_LSB   20
#define CQSPI_REG_CMDCTRL_RD_EN_LSB      23
#define CQSPI_REG_CMDCTRL_OPCODE_LSB     24
#define CQSPI_REG_CMDCTRL_DUMMY_MASK     0x1F
#define CQSPI_REG_CMDCTRL_WR_BYTES_MASK  0x7
#define CQSPI_REG_CMDCTRL_ADD_BYTES_MASK 0x3

struct spi_flash_params {
    uint16_t    id;
    uint16_t    page_size;
    uint16_t    pages_per_sector;
    uint16_t    sectors_per_block;
    uint16_t    nr_blocks;
    const char *name;
};

#define readl(a)                       *((volatile uint32_t *)(a))
#define writel(c, p)                   (*(volatile unsigned int *)(p) = (c))

#define CQSPI_REG_POLL_US              1 /* 1us */
#define CQSPI_REG_RETRY                10000
#define CQSPI_POLL_IDLE_RETRY          3

#define CQSPI_FIFO_WIDTH               4

#define CQSPI_REG_SRAM_THRESHOLD_WORDS 50

/* Transfer mode */
#define CQSPI_INST_TYPE_SINGLE         0
#define CQSPI_INST_TYPE_DUAL           1
#define CQSPI_INST_TYPE_QUAD           2

#define CQSPI_STIG_DATA_LEN_MAX        8

#define CQSPI_DUMMY_CLKS_PER_BYTE      8
#define CQSPI_DUMMY_BYTES_MAX          4

#define CQSPI_REG_SRAM_FILL_THRESHOLD \
    ((CQSPI_REG_SRAM_SIZE_WORD / 2) * CQSPI_FIFO_WIDTH)

RAMCODE_SECTION static void udelay(uint32_t cnt)
{
    uint32_t i;
    for (i = 0; i < cnt * 10; i++) {
        __asm("NOP");
    }
}

RAMCODE_SECTION static unsigned int qspi_apb_cmd2addr(const unsigned char *addr_buf,
                                                      unsigned int         addr_width)
{
    unsigned int addr;

    addr = (addr_buf[0] << 16) | (addr_buf[1] << 8) | addr_buf[2];

    if (addr_width == 4)
        addr = (addr << 8) | addr_buf[3];

    return addr;
}

/* Return 1 if idle, otherwise return 0 (busy). */
RAMCODE_SECTION static unsigned int qspi_wait_idle(void)
{
    unsigned int count = 0;
    /* timeout in unit of ms */
    unsigned int timeout = 5000;
    while (timeout--) {
        if (CQSPI_REG_IS_IDLE(QSPI))
            count++;
        else
            count = 0;
        /*
         * Ensure the QSPI controller is in true idle state after
         * reading back the same idle status consecutively
         */
        if (count >= CQSPI_POLL_IDLE_RETRY)
            return 1;
    }
    return 0;
}

RAMCODE_SECTION static int qspi_apb_exec_flash_cmd(unsigned int reg)
{
    unsigned int retry = CQSPI_REG_RETRY;

    /* Write the CMDCTRL without start execution. */
    QSPI->cmd_ctrl.data = reg;
    /* Start execute */
    reg |= CQSPI_REG_CMDCTRL_EXECUTE;
    QSPI->cmd_ctrl.data = reg;

    while (retry) {
        retry--;
        reg = QSPI->cmd_ctrl.data;
        if ((reg & CQSPI_REG_CMDCTRL_INPROGRESS) == 0)
            break;
        udelay(1);
    }

    if (!retry) {
        return 1;
    }

    /* Polling QSPI idle status. */
    if (!qspi_wait_idle()) {
        return 1;
    }

    return 0;
}

/* For command RDID, RDSR. */
static int qspi_apb_command_read(unsigned int cmdlen, const uint8_t *cmdbuf, unsigned int rxlen,
                                 uint8_t *rxbuf)
{
    unsigned int reg;
    unsigned int read_len;
    unsigned int addr_value;
    int          status;

    if (!cmdlen || rxlen > CQSPI_STIG_DATA_LEN_MAX || rxbuf == NULL) {
        return -1;
    }

    reg = cmdbuf[0] << CQSPI_REG_CMDCTRL_OPCODE_LSB;

    if (cmdlen == 4 || cmdlen == 5) {
        /* Command with address */
        reg |= (0x1 << CQSPI_REG_CMDCTRL_ADDR_EN_LSB);
        /* Number of bytes to write. */
        reg |= ((cmdlen - 2) & CQSPI_REG_CMDCTRL_ADD_BYTES_MASK)
               << CQSPI_REG_CMDCTRL_ADD_BYTES_LSB;
        /* Get address */
        addr_value = qspi_apb_cmd2addr(&cmdbuf[1], cmdlen >= 5 ? 4 : 3);

        QSPI->cmd_address = addr_value;
    }

    reg |= (0x1 << CQSPI_REG_CMDCTRL_RD_EN_LSB);

    /* 0 means 1 byte. */
    reg |= (((rxlen - 1) & CQSPI_REG_CMDCTRL_RD_BYTES_MASK) << CQSPI_REG_CMDCTRL_RD_BYTES_LSB);
    reg |= 1 << CQSPI_REG_CMDCTRL_DUMMY_LSB;
    status = qspi_apb_exec_flash_cmd(reg);

    if (status != 0)
        return status;

    reg = QSPI->read_data_L;

    /* Put the read value into rx_buf */
    read_len = (rxlen > 4) ? 4 : rxlen;
    memcpy(rxbuf, &reg, read_len);
    rxbuf += read_len;

    if (rxlen > 4) {
        reg = QSPI->read_data_H;

        read_len = rxlen - read_len;
        memcpy(rxbuf, &reg, read_len);
    }
    return 0;
}

/* For commands: WRSR, WREN, WRDI, CHIP_ERASE, BE, etc. */
RAMCODE_SECTION static int qspi_apb_command_write(unsigned int   cmdlen,
                                                  const uint8_t *cmdbuf, unsigned int txlen, const uint8_t *txbuf)
{
    unsigned int reg = 0;
    unsigned int addr_value;
    unsigned int wr_data = 0;
    unsigned int wr_len;
    uint32_t     i;

    if (!cmdlen || cmdlen > 5 || txlen > 8 || cmdbuf == NULL) {
        return -1;
    }

    reg |= cmdbuf[0] << CQSPI_REG_CMDCTRL_OPCODE_LSB;

    if (cmdlen == 4 || cmdlen == 5) {
        /* Command with address */
        reg |= (0x1 << CQSPI_REG_CMDCTRL_ADDR_EN_LSB);
        /* Number of bytes to write. */
        reg |= ((cmdlen - 2) & CQSPI_REG_CMDCTRL_ADD_BYTES_MASK)
               << CQSPI_REG_CMDCTRL_ADD_BYTES_LSB;
        /* Get address */
        addr_value = qspi_apb_cmd2addr(&cmdbuf[1],
                                       cmdlen >= 5 ? 4 : 3);

        QSPI->cmd_address = addr_value;
    }

    if (txlen) {
        /* writing data = yes */
        reg |= (0x1 << CQSPI_REG_CMDCTRL_WR_EN_LSB);
        reg |= ((txlen - 1) & CQSPI_REG_CMDCTRL_WR_BYTES_MASK)
               << CQSPI_REG_CMDCTRL_WR_BYTES_LSB;

        wr_len = txlen > 4 ? 4 : txlen;
        // memcpy(&wr_data, txbuf, wr_len);
        for (i = 0; i < wr_len; i++) {
            wr_data |= (txbuf[i] << (i * 8));
        }
        QSPI->write_data_L = wr_data;

        if (txlen > 4) {
            txbuf += wr_len;
            wr_len = txlen - wr_len;
            // memcpy(&wr_data, txbuf, wr_len);
            for (i = 0; i < wr_len; i++) {
                wr_data |= (txbuf[i] << (i * 8));
            }
            QSPI->write_data_H = wr_data;
        }
    }

    /* Execute the command */
    return qspi_apb_exec_flash_cmd(reg);
}

RAMCODE_SECTION static void qspi_wait_busy(void)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};

    cmd[0] = FLASH_READ_SR1;
    do {
        qspi_apb_command_read(1, cmd, 1, buf);
    } while (buf[0] & 0x01);
}

static void qspi_write_enable(void)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};
    cmd[0]         = FLASH_WRITE_ENABLE;
    qspi_apb_command_write(1, cmd, 0, buf);
}

void qspi_clock_enable(void)
{
    SYSCTRL->clk_ctrl.b.qspi_biu_en = 1;
}

__NOINLINE RAMCODE_SECTION __attribute__((used, externally_visible)) int flash_deep_power_down(void)
{
    uint32_t count;
    uint32_t delay;
    uint32_t reg;
    uint32_t retry;

    /* Keep this function leaf: XIP calls are unsafe after 0xB9 is sent. */
    count = 0;
    for (retry = 0; retry < CQSPI_REG_RETRY; retry++) {
        if (CQSPI_REG_IS_IDLE(QSPI)) {
            if (++count >= CQSPI_POLL_IDLE_RETRY) {
                break;
            }
        } else {
            count = 0;
        }
    }
    if (retry == CQSPI_REG_RETRY) {
        return 1;
    }

    reg                 = FLASH_POWER_DOWN << CQSPI_REG_CMDCTRL_OPCODE_LSB;
    QSPI->cmd_ctrl.data = reg;
    QSPI->cmd_ctrl.data = reg | CQSPI_REG_CMDCTRL_EXECUTE;

    for (retry = 0; retry < CQSPI_REG_RETRY; retry++) {
        if (!(QSPI->cmd_ctrl.data & CQSPI_REG_CMDCTRL_INPROGRESS)) {
            break;
        }
        for (delay = 0; delay < 10; delay++) {
            __NOP();
        }
    }
    if (retry == CQSPI_REG_RETRY) {
        return 1;
    }

    count = 0;
    for (retry = 0; retry < CQSPI_REG_RETRY; retry++) {
        if (CQSPI_REG_IS_IDLE(QSPI)) {
            if (++count >= CQSPI_POLL_IDLE_RETRY) {
                return 0;
            }
        } else {
            count = 0;
        }
    }

    return 1;
}

__NOINLINE RAMCODE_SECTION void qspi_bps_divisor_set(enum qspi_baudrate_div_e bps_div)
{
    uint32_t          i;
    volatile uint32_t a;

    if (bps_div < QSPI_BAUDRATE_MAX) {
        QSPI->config.b.baud_rate = bps_div;
    }

    /* 100 is about 20us */
    for (i = 0; i < 25; i++) {
        a++;
    }
}

RAMCODE_SECTION static uint8_t qspi_read_statusreg1(void)
{
    uint8_t      cmd = 0;
    unsigned int reg;
    int          status;

    cmd = FLASH_READ_SR1;
    reg = cmd << CQSPI_REG_CMDCTRL_OPCODE_LSB;
    reg |= (0x1 << CQSPI_REG_CMDCTRL_RD_EN_LSB);

    /* 0 means 1 byte. */
    reg |= (0 << CQSPI_REG_CMDCTRL_RD_BYTES_LSB);
    reg |= 1 << CQSPI_REG_CMDCTRL_DUMMY_LSB;
    status = qspi_apb_exec_flash_cmd(reg);

    if (status != 0) {
        return status;
    }

    reg = QSPI->read_data_L;

    return reg & 0xff;
}

uint16_t qspi_read_statusreg(void)
{
    uint8_t      cmd = 0;
    unsigned int reg;
    uint16_t     status = 0;

    status = qspi_read_statusreg1();
    cmd    = FLASH_READ_SR2;
    reg    = cmd << CQSPI_REG_CMDCTRL_OPCODE_LSB;
    reg |= (0x1 << CQSPI_REG_CMDCTRL_RD_EN_LSB);

    /* 0 means 1 byte. */
    reg |= (0 << CQSPI_REG_CMDCTRL_RD_BYTES_LSB);
    reg |= 1 << CQSPI_REG_CMDCTRL_DUMMY_LSB;
    qspi_apb_exec_flash_cmd(reg);
    reg = QSPI->read_data_L;

    /* Put the read value into rx_buf */
    status |= ((reg & 0xff) << 8);
    return status;
}

void qspi_write_statusreg(uint8_t statusreg1, uint8_t statusreg2)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};
    qspi_write_enable();
    cmd[0] = FLASH_WRITE_SR;
    buf[0] = statusreg1;
    buf[1] = statusreg2;
    qspi_apb_command_write(1, cmd, 2, buf);
    qspi_wait_busy();
}

/**
 * @brief        读取flash设备ID
 * @retval       uint16_t: 设备ID
 */
uint16_t flash_read_id(void)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};
    cmd[0]         = FLASH_READ_DEVICE_ID;
    qspi_apb_command_read(4, cmd, 2, buf);
    return buf[0] << 8 | buf[1];
}

/**
 * @brief        读取flash唯一ID,UID长度为16个字节
 * @param[in]    id: 唯一ID保存空间地址
 * @param[in]    len: 保存空间的长度
 * @retval       0: 成功
 * @retval       -1: 失败
 */
int flash_read_uid(char *id, int len)
{
    uint8_t cmd[8] = {0};

    if (len < 16) {
        return -1;
    }

    cmd[0] = FLASH_READ_UNIQUE_ID;
    qspi_apb_command_read(4, cmd, 8, (uint8_t *)id);
    cmd[3] = 8;
    qspi_apb_command_read(4, cmd, 8, (uint8_t *)id + 8);
    return 0;
}

/**
 * @brief        4KB 分区擦除
 * @param[in]    sector_addr: 擦写分区地址
 * @retval       none
 */
RAMCODE_SECTION __NOINLINE void flash_sector_erase(uint32_t sector_addr)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};

    eclic_global_interrupt_disable();
    cmd[0] = FLASH_WRITE_ENABLE;
    qspi_apb_command_write(1, cmd, 0, buf);
    cmd[0] = FLASH_SECTOR_ERASE;
    cmd[1] = (sector_addr >> 16) & 0xff;
    cmd[2] = (sector_addr >> 8) & 0xff;
    cmd[3] = sector_addr & 0xff;
    qspi_apb_command_write(4, cmd, 0, buf);

    do {
        buf[0] = qspi_read_statusreg1();
    } while (buf[0] & 0x01);
    eclic_global_interrupt_enable();
}

RAMCODE_SECTION __NOINLINE void flash_block_erase(uint32_t block_addr)
{
    uint8_t cmd[8] = {0};
    uint8_t buf[8] = {0};

    eclic_global_interrupt_disable();
    cmd[0] = FLASH_WRITE_ENABLE;
    qspi_apb_command_write(1, cmd, 0, buf);
    cmd[0] = FLASH_BLOCK_ERASE_64KB;
    cmd[1] = (block_addr >> 16) & 0xff;
    cmd[2] = (block_addr >> 8) & 0xff;
    cmd[3] = block_addr & 0xff;
    qspi_apb_command_write(4, cmd, 0, buf);

    do {
        buf[0] = qspi_read_statusreg1();
    } while (buf[0] & 0x01);
    eclic_global_interrupt_enable();
}

int flash_sys_read(uint32_t addr, uint8_t *buffer, uint32_t len)
{
    uint8_t *mem_base = (uint8_t *)(addr + QSPI_DAC_BASE);

    memcpy(buffer, mem_base, len);
    return 0;
}

RAMCODE_SECTION __NOINLINE int flash_sys_write(uint32_t addr, uint8_t *buffer, uint32_t len)
{
    uint32_t i;
    uint8_t *mem_base = (uint8_t *)(addr + QSPI_DAC_BASE);

    eclic_global_interrupt_disable();
    for (i = 0; i < len; i++) {
        mem_base[i] = buffer[i];
    }
    qspi_wait_busy();
    eclic_global_interrupt_enable();
    return 0;
}

/**
 * @brief        擦除flash空间的用户区域数据
 * @param[in]    sector_addr: flash空间的用户区地址
 * @retval       0 : 成功
 * @retval       -1 : 失败
 */
int flash_user_erase(uint32_t addr, uint32_t len)
{
    if ((addr >= (CUSTOMER_ZONE_LENGTH - 0x1000))) {
        return -1;
    }

    for (uint32_t i = 0; i < len; i = i + FLASH_SECTOR_SIZE) {
        flash_sector_erase(CUSTOMER_ZONE_START_ADDR + addr + i);
    }

    return 0;
}

/**
 * @brief        读flash空间的用户区域数据
 * @param[in]    addr: 读用户区域空间地址,范围：0~64k
 * @param[in]    buf: 读取的数据保存地址
 * @param[in]    len: 读取的数据长度
 * @retval       -1 : 地址范围错误
 * @retval       >0 : 读取的数据长度
 */
int flash_user_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    USER_FLASH_CHECK_ADDR(addr, len);
    return flash_sys_read(CUSTOMER_ZONE_START_ADDR + addr, buf, len);
}

/**
 * @brief        写数据到flash空间的用户区
 * @param[in]    addr: 写用户区域空间地址,范围：0~64k
 * @param[in]    buf: 写数据地址
 * @param[in]    len: 写数据长度
 * @retval       -1 : 地址范围错误
 * @retval       >0 : 读取的数据长度
 */
int flash_user_write(uint32_t addr, uint8_t *buf, uint32_t len)
{
    int ret = 0;
    USER_FLASH_CHECK_ADDR(addr, len);

    ret = flash_sys_write(CUSTOMER_ZONE_START_ADDR + addr, buf, len);

    return ret;
}

void flash_ota_code_save_zone_erase(void)
{
    for (uint32_t i = 0; i < OTA_CODE_LENGTH; i = i + FLASH_SECTOR_SIZE) {
        flash_sector_erase(OTA_CODE_SAVE_START_ADDR + i);
    }
}

int flash_ota_code_save_zone_write(uint32_t addr, uint8_t *buf, uint32_t len)
{
    int ret = 0;

    ret = flash_sys_write(OTA_CODE_SAVE_START_ADDR + addr, buf, len);

    return ret;
}

int flash_ota_code_save_zone_crc(uint32_t crc, uint32_t length)
{
    uint8_t *src_mem_base = (uint8_t *)(OTA_CODE_SAVE_START_ADDR + QSPI_DAC_BASE);
    int      ret          = 0;

    if (crc32(0, src_mem_base, length) == crc) {
        ret = 0;
    } else {
        ret = -1;
    }

    return ret;
}

int flash_ota_code_save_zone_read(uint32_t addr, uint8_t *buf, uint32_t len)
{
    int ret = 0;

    ret = flash_sys_read(OTA_CODE_SAVE_START_ADDR + addr, buf, len);

    return ret;
}

int flash_ota_param_read(uint8_t *buf, uint32_t len)
{
    return flash_sys_read(OTA_PARAM_START_ADDR, buf, len);
}

void flash_ota_param_zone_write(uint8_t *buf, uint32_t len)
{
    flash_sector_erase(OTA_PARAM_START_ADDR);

    flash_sys_write(OTA_PARAM_START_ADDR, buf, len);
}

void flash_license_code_read(uint8_t *license_code)
{
    flash_sys_read(LICENSE_CODE_ADDR, license_code, LICENSE_CODE_LENGTH);
}

void flash_license_code_write(uint8_t *license_code)
{
    uint8_t calibration[CALIBRATION_LENGTH] = {0};

    flash_sys_read(CALIBRATION_ADDR, calibration, CALIBRATION_LENGTH);
    flash_sector_erase(CALIBRATION_ADDR);
    flash_sys_write(CALIBRATION_ADDR, calibration, CALIBRATION_LENGTH);
    flash_sys_write(LICENSE_CODE_ADDR, license_code, LICENSE_CODE_LENGTH);
}
