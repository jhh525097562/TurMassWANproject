#include "tk8620_soc.h"

#define IOMUX_MASK (0x1f)

static void gpio_clock_set(fun_state_e cmd)
{
    clk_ctrl_u clk_ctrl = {.data = 0};

    clk_ctrl.data = register_read((uint32_t)&SYSCTRL->clk_ctrl);
    if (ENABLE == cmd) {
        clk_ctrl.b.gpio_en = 1;
    } else {
        clk_ctrl.b.gpio_en = 0;
    }
    register_write((uint32_t)&SYSCTRL->clk_ctrl, clk_ctrl.data);
}

static void gpio_dir_set(gpio_pin_e pin, gpio_dir_e dir)
{
    gpio_dir_u gpio_dir = {.data = 0};
    ao_ctrl6_u ao_ctrl6 = {.data = 0};

    gpio_dir.data = register_read((uint32_t)&GPIOA->dir);
    if (dir == GPIO_DIR_OUT) {
        gpio_dir.b.dir |= (0x01 << pin);
    } else {
        gpio_dir.b.dir &= ~(0x01 << pin);
    }
    register_write((uint32_t)&GPIOA->dir, gpio_dir.data);

    ao_ctrl6.data = register_read((uint32_t)&AO->ao_ctrl6);
    if (GPIO_DIR_OUT == dir) {
        ao_ctrl6.b.gpio_oe |= (1 << pin);
        ao_ctrl6.b.gpio_ie &= ~(1 << pin);
    } else if (GPIO_DIR_IN == dir) {
        ao_ctrl6.b.gpio_oe &= ~(1 << pin);
        ao_ctrl6.b.gpio_ie |= (1 << pin);
    }
    register_write((uint32_t)&AO->ao_ctrl6, ao_ctrl6.data);
}

static void gpio_pull_set(gpio_pin_e pin, gpio_pull_e pull)
{
    ao_ctrl5_u ao_ctrl5 = {.data = 0};

    ao_ctrl5.data = register_read((uint32_t)&AO->ao_ctrl5);
    if (GPIO_PULL_DOWN == pull) {
        ao_ctrl5.b.gpio_pd |= (1 << pin);
        ao_ctrl5.b.gpio_pu &= ~(1 << pin);
    } else if (GPIO_PULL_UP == pull) {
        ao_ctrl5.b.gpio_pu |= (1 << pin);
        ao_ctrl5.b.gpio_pd &= ~(1 << pin);
    } else if (GPIO_PULL_NONE == pull) {
        ao_ctrl5.b.gpio_pu &= ~(1 << pin);
        ao_ctrl5.b.gpio_pd &= ~(1 << pin);
    }
    register_write((uint32_t)&AO->ao_ctrl5, ao_ctrl5.data);
}

void iomux_set(gpio_pin_e io_idx, gpio_af_e func)
{
    uint32_t iomux       = 0;
    uint32_t iomux0_addr = 0;
    uint32_t iomux1_addr = 0;

    iomux0_addr = (uint32_t)&AO->io_mux0;
    iomux1_addr = (uint32_t)&AO->io_mux1;

    if (io_idx <= GPIO_PIN_A3) {
        iomux = register_read(iomux0_addr);
        iomux &= ~(IOMUX_MASK << (io_idx * 8));
        iomux |= (func << (io_idx * 8));
        register_write(iomux0_addr, iomux);
    } else {
        iomux = register_read(iomux1_addr);
        iomux &= ~(IOMUX_MASK << ((io_idx - 4) * 8));
        iomux |= (func << ((io_idx - 4) * 8));
        register_write(iomux1_addr, iomux);
    }
}

gpio_af_e iomux_get(gpio_pin_e io_idx)
{

    uint32_t iomux = 0;
    if (io_idx <= GPIO_PIN_A3) {
        iomux = (AO->io_mux0.b.SC_PMUX0 >> (io_idx * 8)) & IOMUX_MASK;
    } else {
        iomux = (AO->io_mux1.b.SC_PMUX1 >> (io_idx - 4) * 8) & IOMUX_MASK;
    }
    return (gpio_af_e)iomux;
}

void gpio_init(gpio_module_t *gpiox, gpio_init_t *param)
{
    assert_param(IS_GPIO_PERIPH(gpiox));
    assert_param(IS_GPIO_PIN(param->pin));
    assert_param(IS_GPIO_PULL(param->pull));
    assert_param(IS_GPIO_DIR(param->dir));

    gpio_clock_set(ENABLE);
    gpio_pull_set(param->pin, param->pull);
    gpio_dir_set(param->pin, param->dir);
}

void gpio_deinit(gpio_module_t *gpiox)
{
    assert_param(IS_GPIO_PERIPH(gpiox));

    gpio_clock_set(DISABLE);
}

void gpio_pin_write(gpio_module_t *gpiox, gpio_pin_e pin, gpio_pin_state_e state)
{
    gpio_data_u gpio_data = {.data = 0};

    assert_param(IS_GPIO_PERIPH(gpiox));
    assert_param(IS_GPIO_PIN(pin));
    assert_param(IS_GPIO_STATE(state));

    gpio_data.data = register_read((uint32_t)&gpiox->data);
    if (state == GPIO_PIN_HIGH) {
        gpio_data.b.data |= (0x01 << pin);
    } else {
        gpio_data.b.data &= ~(0x01 << pin);
    }
    register_write((uint32_t)&gpiox->data, gpio_data.data);
}

gpio_pin_state_e gpio_pin_read(gpio_module_t *gpiox, gpio_pin_e pin)
{
    gpio_pin_state_e bitstatus = GPIO_PIN_LOW;
    gpio_data_u      gpio_data = {.data = 0};

    assert_param(IS_GPIO_PERIPH(gpiox));
    assert_param(IS_GPIO_PIN(pin));

    gpio_data.data = register_read((uint32_t)&gpiox->data);
    if (gpio_data.b.data & (0x01 << pin)) {
        bitstatus = GPIO_PIN_HIGH;
    } else {
        bitstatus = GPIO_PIN_LOW;
    }

    return bitstatus;
}
