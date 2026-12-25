#include "dt_props.h"

#include <zephyr/devicetree.h>
#include <zephyr/sys/printk.h>

#define I2C0_NODE     DT_NODELABEL(i2c0)
#define SWITCH_NODE   DT_ALIAS(switch_boot)

#if !DT_NODE_HAS_STATUS_OKAY(SWITCH_NODE)
#error "Falta el alias 'switch-boot' o su nodo no esta en okay: definilo en boards/<board>.overlay"
#elif !DT_NODE_HAS_STATUS_OKAY(I2C0_NODE)
#error "El nodo i2c0 no existe o no esta en okay"
#else

static uint32_t get_i2c0_speed(void)
{
    BUILD_ASSERT(DT_PROP(I2C0_NODE, clock_frequency) > 1000, "I2C0 clock frequency must be greater than 1000Hz");
    return DT_PROP(I2C0_NODE, clock_frequency);
}

static const char *get_switch_boot_label(void)
{
    BUILD_ASSERT(DT_NODE_HAS_PROP(SWITCH_NODE, label), "El nodo 'switch-boot' no tiene la propiedad 'label'");
    return DT_PROP(SWITCH_NODE, label);
}

void dt_props_print(void)
{
    uint32_t i2c0_speed = get_i2c0_speed();
    const char *switch_boot_label = get_switch_boot_label();

    printk("I2C0 speed: %u\n", i2c0_speed);
    printk("Switch boot label: %s\n", switch_boot_label);
}

#endif
