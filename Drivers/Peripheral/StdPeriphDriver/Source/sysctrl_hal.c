#include "tk8620_soc.h"

/**
 * @brief        系统重启
 * @param[in]    none
 * @retval       none
 */
void sysctrl_all_reset(void)
{
    ao_ctrl10_u ao_ctrl10 = {.data = 0};
    ao_ctrl11_u ao_ctrl11 = {.data = 0};
    rst_ctrl_u  rst_ctrl  = {.data = 0};

    ao_ctrl10.data = register_read((uint32_t)&AO->ao_ctrl10);
    register_write((uint32_t)&AO->ao_ctrl10, (ao_ctrl10.data & ~0x01));

    ao_ctrl11.data = register_read((uint32_t)&AO->ao_ctrl11);
    register_write((uint32_t)&AO->ao_ctrl11, (ao_ctrl11.data | (1 << 27))); // 记录执行过软件复位，以便软件复位后查询到的启动模式为normal

    rst_ctrl.b.rst_all = 1;
    register_write((uint32_t)&SYSCTRL->rst_ctrl, rst_ctrl.data);
}
