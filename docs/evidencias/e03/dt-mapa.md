## Mapa de los principales nodos de mi placa

> Decodificación de `pinmux` en [03.1-dt-map-gen.md](03.1-dt-map-gen.md#decodificación-de-pinmux).

```
/
├── chosen
│   └── zephyr,console = &uart0
│
├── soc
│   ├── uart0: uart@60000000          [okay]       (115200 baud)
│   │   └── pinctrl-0 = <&uart0_default>
│   │
│   ├── gpio
│   │   ├── gpio0: gpio@60004000      [okay]       (32 pines → GPIO0-31)
│   │   └── gpio1: gpio@60004800      [okay]       (22 pines → GPIO32-53)
│   │
│   ├── i2c0: i2c@60013000            [disabled]
│   │   └── pinctrl-0 = <&i2c0_default>
│   │
│   ├── i2c1: i2c@60027000            [disabled]
│   │   └── pinctrl-0 = <&i2c1_default>
│   │
│   ├── spi2: spi@60024000            [okay]       (FSPI)
│   │   └── pinctrl-0 = <&spim2_default>
│   │
│   └── spi3: spi@60025000            [okay]
│       └── pinctrl-0 = <&spim3_default>
│
├── pinctrl: pin-controller
│   ├── uart0_default
│   │   ├── group1: pinmux = <0x67feb>     → TX = GPIO43  (output-high)
│   │   └── group2: pinmux = <0xff832c>    → RX = GPIO44  (bias-pull-up)
│   │
│   ├── i2c0_default
│   │   └── group1: pinmux = <0x2d1681>,   → SDA = GPIO1
│   │                        <0x2c9642>    → SCL = GPIO2
│   │                (bias-pull-up, drive-open-drain, output-high)
│   │
│   ├── i2c1_default
│   │   └── group1: pinmux = <0x2e1704>,   → SDA = GPIO4
│   │                        <0x2d96c5>    → SCL = GPIO5
│   │                (bias-pull-up, drive-open-drain, output-high)
│   │
│   ├── spim2_default
│   │   ├── group1: pinmux = <0xff998d>,   → MISO = GPIO13
│   │   │                    <0x32ffcc>,   → SCLK = GPIO12
│   │   │                    <0x377fca>    → CS0  = GPIO10
│   │   │
│   │   └── group2: pinmux = <0x33ffcb>    → MOSI = GPIO11  (output-low)
│   │
│   └── spim3_default
│       ├── group1: pinmux = <0xff90e8>,   → MISO = GPIO40
│       │                    <0x217fd5>,   → SCLK = GPIO21
│       │                    <0x23ffce>    → CS0  = GPIO14
│       │
│       └── group2: pinmux = <0x227fe9>    → MOSI = GPIO41  (output-low)
│
└── buttons                           (compatible = "gpio-keys")
    └── button0: button_0
        └── gpios = <&gpio0 0x0 0x11>     → BOOT = GPIO0  (GPIO_PULL_UP | GPIO_ACTIVE_LOW)
```

`[okay]` / `[disabled]` = valor de `status` en el `zephyr.dts` final. Los dos I2C vienen deshabilitados desde `esp32s3_common.dtsi` y la placa no los habilita: solo les asigna pines y `clock-frequency`.
