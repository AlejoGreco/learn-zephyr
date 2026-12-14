#include "dt_props.h"

#include <zephyr/devicetree.h>
#include <zephyr/sys/printk.h>

#define I2C0_NODE     DT_NODELABEL(i2c0)
#define SWITCH_NODE   DT_ALIAS(switch_boot)

static uint32_t get_i2c0_speed(void)
{
    return DT_PROP(I2C0_NODE, clock_frequency);
}

static const char *get_switch_boot_label(void)
{
    return DT_PROP(SWITCH_NODE, label);
}

void dt_props_print(void)
{
    uint32_t i2c0_speed = get_i2c0_speed();
    const char *switch_boot_label = get_switch_boot_label();

    printk("I2C0 speed: %u\n", i2c0_speed);
    printk("Switch boot label: %s\n", switch_boot_label);
}
