# Bitácora

Una entrada por micro-paso, la más nueva arriba. Se escribe **al terminar** el micro-paso, justo
antes del commit `eNN.M: <qué logré>`. Las secciones marcadas *(si aplica)* se borran cuando no
corresponden; el resto no se saltea.

Reglas rápidas:

- **Lectura dirigida** va una sola vez por etapa, en la entrada del primer micro-paso (§3 del roadmap).
- **Predicción** se escribe **antes** de ejecutar (5.4, 6.x, 8.x...), nunca después.
- Toda cifra lleva unidad, target y comando. Sin evidencia en `docs/evidencias/eNN/`, no cuenta.
- Si el micro-paso te llevó más de tres sesiones, está mal partido: anotalo y dividilo.

---

## Plantilla

Copiá el bloque de abajo y pegalo debajo de "Entradas".

````markdown
## eNN.M — <nombre del micro-paso>

**Fecha:** AAAA-MM-DD · **Sesiones:** N · **Target:** native_sim | esp32s3_devkitc/esp32s3/procpu | ambos
**Zephyr:** <west list zephyr → rev> · **Commit:** `eNN.M: <mensaje>` (<hash corto>)
**Estado:** ✅ checkpoint verificado | 🟡 parcial | ❌ bloqueado

### Objetivo
Una frase: qué quería lograr y cuál es el checkpoint del roadmap.

### Lectura dirigida *(solo primer micro-paso de la etapa)*
- **Qué problema resuelve:**
- **APIs / opciones centrales (2–3):**
- **Limitación que menciona la doc:**
- **Fuentes leídas:** <enlaces>

### Predicción *(si aplica; escrita antes de ejecutar)*
Qué espero ver y por qué (prioridades, orden de salida, valores, tamaños).

### Qué hice
Comandos exactos y cambios relevantes, en orden.

```bash
west build -p always -b <target> <ruta-app>
```

Archivos tocados: `etapas/eNN-.../...`

### Resultado
Qué pasó realmente. Salida recortada a lo relevante.

```text
<log>
```

**Predicción vs realidad** *(si aplica)*: coincidió | divergió en ___ porque ___.

### Mediciones *(si aplica)*
| Métrica | native_sim | ESP32-S3 | Método / comando |
| --- | --- | --- | --- |
| ROM (flash) | | | `west build -t rom_report` |
| RAM | | | `west build -t ram_report` |
| | | | |

### Evidencia
- `docs/evidencias/eNN/<archivo>` — qué muestra

### Problemas y diagnóstico *(si aplica)*
- **Síntoma:** mensaje exacto (CMake / DT / linker / runtime)
- **Hipótesis descartadas:** y cómo las descarté
- **Causa raíz:**
- **Arreglo:**
- **Método para la próxima vez:**

### Particularidades de la placa *(si aplica)*
Blobs de RF, `--reset-type watchdog-reset`, alias de LED/botón, puerto USB de consola, etc.

### Qué aprendí y pendiente
- **Aprendizaje:** 2–3 líneas, con tus palabras. Qué me habría hecho falta saber antes.
- **Pendiente:** Algo que quedó abierto o para profundizar después

### Defensa *(solo último micro-paso de la etapa; respondé sin mirar la doc)*
1. Pregunta 1 → respuesta
2. Pregunta 2 → respuesta
3. Pregunta 3 → respuesta
````

---

# Entradas

<!-- Pegá las entradas nuevas debajo de esta línea, la más reciente arriba. -->

## Defensa e03

**Entregable:** overlay propio + módulo C que lee el DT + mapa del árbol con el diff del overlay:

- Overlay: `etapas/e03-device-tree/boards/esp32s3_devkitc_esp32s3_procpu.overlay` (alias `switch-boot`, `i2c0` en `okay` con SDA = GPIO15 y SCL = GPIO16).
- Módulo C: `etapas/e03-device-tree/src/dt_props.c` (lee `clock-frequency` de `i2c0` y `label` del botón, con guardas de compilación).
- Mapa del árbol: [dt-mapa.md](evidencias/e03/dt-mapa.md). Diff del overlay (alias): [03.3-dt-first-overlay.md](evidencias/e03/03.3-dt-first-overlay.md). Nodo `i2c0` final: [03.5-dt-enable-i2c-bus.md](evidencias/e03/03.5-dt-enable-i2c-bus.md).

**Regla de los dos targets:** compila en ESP32-S3 (FLASH 135172 B). En `native_sim` el build se corta a propósito con mi `#error`, que es el checkpoint de 3.6: [03.6-dt-guards.md](evidencias/e03/03.6-dt-guards.md).

**1. ¿Por qué un alias es mejor que un node label para código portable?**

Respuesta: El alias es mejor para el código portable porque evita que la app tenga que conocer labels que en general provienen de la definición del devicetree de la placa.
Al usar el alias se puede cambiar de placa, el código de la app no cambia y se compila solo cambiando el target. Si algún node label no existe al cambiar de target, tendremos un error de compilación/devicetree y, en este último, es donde se arregla.

**2. ¿Qué rol cumple `pinctrl` en el ESP32-S3 y por qué es más central que en un STM32?**

Respuesta: permite vincular los pines físicos con los periféricos del microprocesador. En el ESP32 es más central porque tiene un sistema de matriz para la asignación de pines donde casi cualquier pin se puede vincular con cualquier periférico a diferencia de otras arquitecturas, donde cada pin tiene solo algunas funciones limitadas fijadas a priori.

**3. ¿Qué archivo determina qué propiedades son válidas y obligatorias para un nodo?**

Respuesta: Los archivos que se encargan de validar las propiedades de un nodo de devicetree son los bindings YAML ubicados en `zephyr/dts/bindings/<tipo>/<compatible>.yaml` o pueden ser propios en la app `dts/bindings/`, para nodos custom. Se relacionan con un nodo de devicetree a través de la propiedad `compatible`, la cual debe coincidir en ambos y una propiedad obligatoria se fuerza desde un binding mediante `required: true` en la definición de cada prop.

**Criterio 4: `status = "okay"` vs `"disabled"` en términos de qué código se genera**

Respuesta: El nodo aparece en el devicetree final y sus propiedades generan macros de C aunque esté deshabilitado. Lo que cambia con `status` es:

- **En Kconfig:** si hay al menos un nodo `okay` con ese `compatible`, el símbolo `DT_HAS_<compatible>_ENABLED` queda en `y`. El driver lo usa con `depends on` para poder habilitarse.
- **Dentro del driver:** si el nodo no está `okay`, el preprocesador descarta su inicialización (`#if DT_NODE_HAS_STATUS_OKAY(...)` en `i2c_esp32.c`), así que el código de esa instancia no se genera.

Que el nodo esté habilitado no significa que el driver se compile: también tiene que estar habilitada su opción de Kconfig. Por eso en e03.5 la FLASH no cambió al poner `i2c0` en `okay`: `CONFIG_I2C` no está activado.

## e03.6 — Guardas de compilación para nodos y propiedades del DT

**Fecha:** 2026-12-25 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.6: guardas de compilacion para el devicetree` (7447772)
**Estado:** ✅ checkpoint verificado

### Objetivo
Que la falta de un nodo o propiedad que usa la app corte el build con un mensaje mío y entendible.
Checkpoint: compilar para `native_sim`, que no tiene el alias `switch-boot`, produce mi mensaje y no un error de macro indescifrable.

### Qué hice
1. Moví `app.overlay` a `boards/esp32s3_devkitc_esp32s3_procpu.overlay`, sin cambiar el contenido. `app.overlay` se
   aplicaba a cualquier placa, y en `native_sim` fallaba por `&button0` (pendiente de 3.3) antes de llegar a compilar C.
2. Agregué en `dt_props.c` guardas de preprocesador para los nodos, con el resto del módulo dentro del `#else`:
   ```c
   #if !DT_NODE_HAS_STATUS_OKAY(SWITCH_NODE)
   #error "Falta el alias 'switch-boot' o su nodo no esta en okay: definilo en boards/<board>.overlay"
   #elif !DT_NODE_HAS_STATUS_OKAY(I2C0_NODE)
   #error "El nodo i2c0 no existe o no esta en okay"
   #else
   /* ... funciones que usan DT_PROP ... */
   #endif
   ```
3. Agregué `BUILD_ASSERT` para las propiedades: `clock-frequency` de `i2c0` mayor a 1000 Hz y existencia de `label` en el
   nodo de `switch-boot`.
4. Compilé desde cero para los dos targets:
   ```bash
   west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/
   west build -p always -b native_sim ./etapas/e03-device-tree/
   ```

Archivos tocados: `etapas/e03-device-tree/src/dt_props.c`, `etapas/e03-device-tree/app.overlay` (eliminado),
`etapas/e03-device-tree/boards/esp32s3_devkitc_esp32s3_procpu.overlay` (nuevo), `docs/evidencias/e03/03.6-dt-guards.md`

### Resultado
**ESP32-S3:** compila. CMake encuentra solo el overlay de la placa y las guardas pasan:

```text
-- Found devicetree overlay: .../etapas/e03-device-tree/boards/esp32s3_devkitc_esp32s3_procpu.overlay
```

**native_sim:** el devicetree se genera bien (ya no se aplica el overlay del ESP32-S3) y el build se corta en `dt_props.c` con mi mensaje:

```text
.../src/dt_props.c:10:2: error: #error "Falta el alias 'switch-boot' o su nodo no esta en okay: definilo en boards/<board>.overlay"
ninja: build stopped: subcommand failed.
```

Es el único error de ese archivo. La guarda que actúa es la del alias, no la de `i2c0`: `native_sim` sí tiene un `i2c0`
en `okay` (emulado, `zephyr,i2c-emul-controller`).

### Mediciones
| Métrica | native_sim | ESP32-S3 | Método / comando |
| --- | --- | --- | --- |
| FLASH | no compila (esperado: actúa la guarda) | 135172 B (igual que e03.5) | salida de `west build` |

Las guardas se resuelven en compilación y no suman FLASH.

### Evidencia
- [03.6-dt-guards.md](evidencias/e03/03.6-dt-guards.md) — build correcto en ESP32-S3 y build de `native_sim` cortado por el `#error`

### Qué aprendí y pendiente
- **Aprendizaje:** `#error` no frena el análisis del resto del archivo, por eso el código que usa `DT_PROP` va en el `#else`:
  si no, a mi mensaje se le sumarían los errores de macro que quería evitar. Uso `#if` + `#error` para decidir si el código
  se compila (existencia del nodo) y `BUILD_ASSERT` para validar valores dentro de código que ya se compila. Lo que depende
  de una placa va en `boards/<board>.overlay`, y `app.overlay` queda para lo común a todas.
- **Pendiente:**
  - (opcional) Si falta `label`, sale mi mensaje pero también el error de macro del `DT_PROP` de la línea siguiente:
    `BUILD_ASSERT` no evita que se compile el resto. Se arregla con el mismo patrón `#if`/`#else` que usé para los nodos.
- **Resuelto:**
  - Guardas que faltaba probar, compiladas para ESP32-S3 sobre copias de la app con el overlay modificado: `i2c0` en
    `disabled` y `clock-frequency = <500>` cortan el build solo con mi mensaje; sin `label`, ver el pendiente.
  - Regla de los dos targets: no se agrega `boards/native_sim.overlay`, porque el checkpoint de 3.6 pide que `native_sim`
    se corte con mi mensaje.
  - Criterios de aceptación y defensa de la etapa (ver "Defensa e03").

## e03.5 — Bus I2C habilitado con pines propios vía `pinctrl`

**Fecha:** 2026-12-22 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.5: bus i2c0 habilitado con pines propios` (24ec356)
**Estado:** ✅ checkpoint verificado

### Objetivo
Habilitar `i2c0` desde el overlay y asignarle pines elegidos por mí mediante un grupo propio en `pinctrl`.
Checkpoint: el nodo del bus queda `status = "okay"` y con los pines que elegí.

### Qué hice
1. Listé las combinaciones posibles de I2C0 en el header de macros de pinmux del SoC (en lugar de escribir el valor en hexa):
   ```bash
   grep -E "define I2C0_(SDA|SCL)_GPIO" ~/zephyrproject/zephyr/include/zephyr/dt-bindings/pinctrl/esp32s3-pinctrl.h
   ```
2. Busqué conflictos en los archivos de la placa para cada GPIO candidato. GPIO10 lo usa `spi2`, que está
   habilitado (`SPIM2_CSEL_GPIO10`). GPIO15 y GPIO16 están libres:
   ```bash
   grep -n "GPIO15>" ~/zephyrproject/zephyr/boards/espressif/esp32s3_devkitc/*.dtsi
   ```
3. Escribí el overlay: un grupo nuevo `i2c0_custom` dentro de `&pinctrl`, y `&i2c0` con `status = "okay"`
   apuntando a ese grupo:
   ```dts
   #include <zephyr/dt-bindings/pinctrl/esp32s3-pinctrl.h>

   &i2c0 {
       status = "okay";
       pinctrl-0 = <&i2c0_custom>;
       pinctrl-names = "default";
   };

   &pinctrl {
       i2c0_custom: i2c0_custom {
           group1 {
               pinmux = <I2C0_SDA_GPIO15>, <I2C0_SCL_GPIO16>;
               bias-pull-up;
               drive-open-drain;
               output-high;
           };
       };
   };
   ```
4. Compilé desde cero y revisé `i2c0`, `i2c0_custom` y `spi2` en `build/zephyr/zephyr.dts`:
   ```bash
   west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/
   grep -n -A12 "i2c0:" build/zephyr/zephyr.dts
   grep -n -A12 "i2c0_custom:" build/zephyr/zephyr.dts
   ```

Archivos tocados: `etapas/e03-device-tree/app.overlay`, `docs/evidencias/e03/03.5-dt-enable-i2c-bus.md`

### Resultado
```text
372:  status = "okay";               /* in .../app.overlay:10 */
373:  pinctrl-0 = < &i2c0_custom >;  /* in .../app.overlay:11 */
374:  pinctrl-names = "default";     /* in .../app.overlay:12 */
...
1000:   pinmux = < 0x2d168f >,
1001:            < 0x2c9650 >;
```

En e03.4, `i2c0` estaba `disabled`. Ahora queda `okay`, y el comentario de origen apunta a mi overlay.
Para comprobar que los pines son los que elegí, decodifiqué el `pinmux` con `ESP32_PINMUX(pin, sig_in, sig_out)`
de `esp-pinctrl-common.h` (pin en los bits 0–5, señal de entrada en los bits 6–14, señal de salida en los bits 15–23):

| Valor | Pin | Señal (in/out) | Macro |
| --- | --- | --- | --- |
| `0x2d168f` | 15 | 90 / 90 = `ESP_I2CEXT0_SDA` | `I2C0_SDA_GPIO15` |
| `0x2c9650` | 16 | 89 / 89 = `ESP_I2CEXT0_SCL` | `I2C0_SCL_GPIO16` |

### Mediciones
| Métrica | native_sim | ESP32-S3 | Método / comando |
| --- | --- | --- | --- |
| FLASH | no compila (pendiente de 3.3) | 135172 B (igual que e03.4) | salida de `west build` |

FLASH no cambió porque `CONFIG_I2C` no está activado (`# CONFIG_I2C is not set` en `build/zephyr/.config`).
El nodo `okay` genera las macros del DT, pero el driver solo se compila si además está activado su Kconfig.
En la práctica, el bus todavía no existe en runtime.

### Evidencia
- [03.5-dt-enable-i2c-bus.md](evidencias/e03/03.5-dt-enable-i2c-bus.md) — búsqueda de macros y de conflictos, build, nodos `i2c0`, `i2c0_custom`, `spi2` y `spim2_default` del `zephyr.dts`

### Problemas y diagnóstico
- **Síntoma:** el primer borrador del overlay tenía `&i2c0 { }` dentro de `soc { }`, `&pinctrl { }` dentro de `/ { }`,
  `pinctrl-names = "custom_pins"`.
- **Causa raíz:** un bloque `&label { }` modifica un nodo existente, así que va en el nivel raíz del archivo
  y no dentro de otro nodo. Los nombres de estado de `pinctrl-names` son fijos (`"default"` y,
  opcionalmente, `"sleep"`), y el driver busca `"default"`.
- **Arreglo:** pasé los dos bloques `&...` al nivel raíz, puse `pinctrl-names = "default"`
  y usé macros de `esp32s3-pinctrl.h` con su `#include`.
- **Síntoma 2:** la primera elección, GPIO10/GPIO11, choca con `spi2`, que la placa habilita por defecto.
- **Causa raíz:** Zephyr no detecta dos periféricos que usan el mismo pin. El build compila sin errores
  y, al arrancar, gana el driver que se inicializa último.
- **Método para la próxima vez:** antes de elegir un pin, buscar `GPIO<n>>` en los `.dtsi` de la placa
  y confirmar en `zephyr.dts` si ese periférico está `okay`. Las alternativas son deshabilitar el periférico
  que molesta (`&spi2 { status = "disabled"; };`) o usar otro pin.

### Particularidades de la placa
- `spi2` viene `okay` en `esp32s3_devkitc` con CS en GPIO10 y MOSI en GPIO11.
- Pines del ESP32-S3 que conviene evitar: los de strapping (0, 3, 45, 46), los de USB (19, 20) y los de la flash/PSRAM (26–32,
  y 33–37 en módulos con PSRAM octal).

### Qué aprendí y pendiente
- **Aprendizaje:** cambiar los pines de un periférico tiene dos partes. Primero se define un grupo en `&pinctrl` con
  macros `<PERIF>_<SEÑAL>_GPIO<n>`, que salen de `dt-bindings/pinctrl/<soc>-pinctrl.h`. Después se apunta
  `pinctrl-0` del periférico a ese grupo, manteniendo `pinctrl-names = "default"`. Los conflictos de pines no los
  detecta nadie, así que hay que buscarlos a mano. `status = "okay"` no basta para tener el bus: también hace falta `CONFIG_I2C=y`.
- **Pendiente:** activar `CONFIG_I2C` cuando se use el bus (etapa de sensores) y verificar en runtime con
  `device_is_ready()`. Sigue abierto el `native_sim` de 3.3/3.4, que cubre 3.6.

## e03.4 — Propiedades del DT leídas desde C

**Fecha:** 2026-12-13 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.4: propiedades del DT leidas desde C` (815fc00)
**Estado:** ✅ checkpoint verificado

### Objetivo
Leer desde C una propiedad numérica y un string del devicetree.
Checkpoint: los valores impresos coinciden con el `.dts`.

### Qué hice
1. Creé el módulo `dt_props` (`include/dt_props.h` + `src/dt_props.c`) y lo sumé a `target_sources` en `CMakeLists.txt`.
2. Elegí dos propiedades de nodos que ya conocía de 3.1–3.3:
   - **Numérica:** `clock-frequency` de `i2c0`, accedida por node label.
   - **String:** `label` del botón BOOT, accedida por mi alias `switch-boot` de 3.3.
3. Llamé a `dt_props_print()` desde `main()`, compilé, flasheé y comparé la salida con `build/zephyr/zephyr.dts`.

```c
#include <zephyr/devicetree.h>

#define I2C0_NODE     DT_NODELABEL(i2c0)
#define SWITCH_NODE   DT_ALIAS(switch_boot)   /* alias "switch-boot": guiones → '_' */

DT_PROP(I2C0_NODE, clock_frequency);   /* "clock-frequency" → clock_frequency */
DT_PROP(SWITCH_NODE, label);
```

```bash
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/
west flash
west espressif monitor -p /dev/ttyUSB0
grep -n -A5 "button0:" build/zephyr/zephyr.dts
grep -n -A12 "i2c0:" build/zephyr/zephyr.dts
```

Archivos tocados: `etapas/e03-device-tree/include/dt_props.h`, `etapas/e03-device-tree/src/dt_props.c`,
`etapas/e03-device-tree/src/main.c`, `etapas/e03-device-tree/CMakeLists.txt`,
`docs/evidencias/e03/03.4-dt-props-from-c.md`

### Resultado
Salida en la placa:

```text
I2C0 speed: 100000
Switch boot label: BOOT Button
```

Contra `build/zephyr/zephyr.dts`:

```text
372:	clock-frequency = < 0x186a0 >;   /* in .../esp32s3_devkitc_procpu.dts:82 */
1013:	label = "BOOT Button";           /* in .../esp32s3_devkitc_procpu.dts:39 */
```

Los dos coinciden (0x186A0 = 100000). El build compiló sin warnings.

Algo que no esperaba: `i2c0` está `status = "disabled"` (línea 371) y aun así `DT_PROP` devuelve
su `clock-frequency`. Las macros de propiedades se generan para el nodo aunque esté deshabilitado,
así que `status` no impide leer el DT. Lo que cambia es si se instancia el driver.

### Mediciones
| Métrica | native_sim | ESP32-S3 | Método / comando |
| --- | --- | --- | --- |
| FLASH | no compila (pendiente de 3.3) | 135172 B (+48 B vs e03.3: 135124 B) | salida de `west build` |

### Evidencia
- [03.4-dt-props-from-c.md](evidencias/e03/03.4-dt-props-from-c.md) — build, flash, salida de consola y los nodos `button0` e `i2c0` del `zephyr.dts`

### Qué aprendí y pendiente
- **Aprendizaje:** `DT_PROP` no lee nada en runtime. Arma el nombre de una macro que ya existe en `devicetree_generated.h` y la expande a una constante: un entero para `clock-frequency` y un string literal para `label`. Los nombres del DT pasan a C en minúsculas y con `_` en lugar de `-` (`switch-boot` → `switch_boot`, `clock-frequency` → `clock_frequency`). Que un nodo esté `disabled` no impide leer sus propiedades.
- **Pendiente (arrastrado de 3.3):** `native_sim` sigue sin compilar por `&button0` en `app.overlay`. Además, `dt_props.c` usa `i2c0` y `switch_boot` sin verificar que existan: al arreglar el overlay, `native_sim` va a fallar en este archivo. Eso es justo lo que tiene que cubrir 3.6.

## e03.3 — Primer overlay: alias propio `switch-boot`

**Fecha:** 2026-12-13 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.3: primer overlay con alias propio` (fddd841)
**Estado:** ✅ checkpoint verificado

### Objetivo
Escribir el primer overlay de la app agregando un alias propio que apunte a un nodo existente.
Checkpoint: el alias aparece en `build/zephyr/zephyr.dts`, comparado contra la compilación sin overlay.

### Qué hice
1. Creé `app.overlay` en la raíz de la app con un alias `switch-boot` apuntando al nodo `button0` (el mismo que usa `sw0`, encontrado en 3.2).
2. Recompilé en limpio y busqué el bloque `aliases` en el árbol final.
3. Generé el árbol sin overlay en otra carpeta (solo CMake, con un overlay vacío en `DTC_OVERLAY_FILE` para que no tome `app.overlay`) y lo comparé con `diff`.

```dts
/ {
    aliases {
        switch-boot = &button0;
    };
};
```

```bash
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/
grep -n -A7 "aliases {" build/zephyr/zephyr.dts
: > /tmp/vacio.overlay
west build -p always --cmake-only -d /tmp/build-sin-overlay -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/ -- -DDTC_OVERLAY_FILE=/tmp/vacio.overlay
diff -u -b /tmp/build-sin-overlay/zephyr/zephyr.dts build/zephyr/zephyr.dts
```

Archivos tocados: `etapas/e03-device-tree/app.overlay`, `docs/evidencias/e03/03.3-dt-first-overlay.md`

### Resultado
CMake detectó el overlay solo, sin pasar `DTC_OVERLAY_FILE`:

```text
-- Found devicetree overlay: /home/uki/Documentos/codigos/learn-zephyr/etapas/e03-device-tree/app.overlay
```

`diff -u -b` entre el `zephyr.dts` sin overlay y con overlay: en todo el archivo hay una sola línea agregada.

```diff
@@ -27,6 +27,7 @@
 		sw0 = &button0;        /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:22 */
+		switch-boot = &button0; /* in ../Documentos/codigos/learn-zephyr/etapas/e03-device-tree/app.overlay:3 */
 	};
```

Sin `-b`, las otras líneas de `aliases` también aparecen como cambiadas, pero solo porque se corrió la alineación de los comentarios.

El comentario `/* in ...app.overlay:3 */` confirma que la propiedad viene del overlay. `sw0` sigue
existiendo: ahora hay dos alias para el mismo nodo `button0`.

### Evidencia
- [03.3-dt-first-overlay.md](evidencias/e03/03.3-dt-first-overlay.md) — salida del build con el overlay, bloque `aliases` antes y después, y `diff` real del `zephyr.dts` sin y con overlay

### Qué aprendí y pendiente
- **Aprendizaje:** un overlay agrega o pisa propiedades sobre el árbol de la board sin tocar Zephyr. Si se llama `app.overlay` y está en la raíz de la app, el build lo toma solo. Tambien puede haber overlays especificos por placa dentro de `boards/<BOARD>.overlay`. En `zephyr.dts` los comentarios `/* in archivo:línea */` permiten ver qué propiedad vino de cada archivo.
- **Pendiente (bloquea 3.6 y la regla de los dos targets):** `app.overlay` se aplica a todas las placas y `native_sim` no tiene la etiqueta `button0`. Al compilar para `native_sim` el build se corta en CMake con `devicetree error: /aliases: undefined node label 'button0'`, antes de que pueda aparecer mi propio mensaje de error. Solución prevista: mover el alias a un overlay específico de la placa (`boards/esp32s3_devkitc_procpu.overlay`, confirmando el nombre con `Found devicetree overlay:`).

## e03.2 — Alias y pin reales del nodo `gpio-keys`

**Fecha:** 2026-12-13 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.2: alias y pin del boton BOOT` (154e51c)
**Estado:** ✅ checkpoint verificado

### Objetivo
Encontrar el nodo `gpio-keys` y anotar el nombre real de su alias y su pin, sin asumir `sw0`.
Checkpoint: citar la línea del `.dts` de la board donde está definido.

### Qué hice
1. En el árbol final (`build/zephyr/zephyr.dts`) busqué el nodo con `compatible = "gpio-keys"` y su hijo.
2. Busqué en `aliases` qué alias apunta a ese hijo (`&button0`).
3. Seguí los comentarios `/* in archivo:línea */` hasta el `.dts` de la board y confirmé las líneas en la fuente.

```bash
grep -n -B1 -A8 "gpio-keys" build/zephyr/zephyr.dts
grep -n -A6 "aliases {" build/zephyr/zephyr.dts
grep -n -A7 -B1 ".*gpio-keys" ~/zephyrproject/zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts
grep -n -A5 "aliases {" ~/zephyrproject/zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts
```

Archivos tocados: `docs/evidencias/e03/03.2-dt-switch-alias.md`

### Resultado

| Dato | Valor | Fuente (`boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts`) |
| --- | --- | --- |
| Nodo `gpio-keys` | `/buttons` | línea 35 (`compatible = "gpio-keys";`) |
| Nodo hijo | `button0: button_0`, `label = "BOOT Button"` | líneas 37 y 39 |
| Pin | `<&gpio0 0 (GPIO_PULL_UP \| GPIO_ACTIVE_LOW)>` → GPIO0 | línea 38 |
| Alias | `sw0 = &button0;` | línea 22 |

```text
22-		sw0 = &button0;
35:		compatible = "gpio-keys";
37-		button0: button_0 {
38-			gpios = <&gpio0 0 (GPIO_PULL_UP | GPIO_ACTIVE_LOW)>;
```

En esta placa el alias sí es `sw0`, pero ahora está verificado en la fuente, no asumido.

### Evidencia
- [03.2-dt-switch-alias.md](evidencias/e03/03.2-dt-switch-alias.md) — greps sobre `zephyr.dts` y sobre el `.dts` de la board, con las líneas citadas

### Particularidades de la placa
- El botón BOOT es GPIO0, un pin de strapping: mantenerlo apretado durante el reset entra al bootloader ROM.
- En `zephyr.dts` los flags aparecen ya resueltos (`0x11` = `GPIO_PULL_UP` `0x10` | `GPIO_ACTIVE_LOW` `0x1`); en la fuente aparecen con los nombres de los macros.

### Qué aprendí y pendiente
- **Aprendizaje:** el alias es la vía portable para llegar al botón, y su nombre depende de la board: hay que leerlo en `aliases`, no suponerlo. Los comentarios `/* in ...:línea */` del `zephyr.dts` dicen directamente qué línea citar. `grep -B N` muestra el contexto previo (acá, el nombre del nodo padre `buttons {`).
- **Pendiente:** 3.3, overlay con un alias propio que apunte a un nodo existente.

## e03.1 — Mapa de nodos del `zephyr.dts` de la placa

**Fecha:** 2026-12-12 · **Sesiones:** 3 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b66`) · **Commit:** `e03.1: mapa de nodos del devicetree` (227a134)
**Estado:** ✅ checkpoint verificado

### Objetivo
Leer `build/zephyr/zephyr.dts` y mapear los nodos relevantes: consola, controladores GPIO, buses I2C/SPI y el nodo `gpio-keys` del botón BOOT.
Checkpoint: `docs/evidencias/e03/dt-mapa.md` con el árbol relevante.

### Lectura dirigida
- **Qué problema resuelve:** el Devicetree describe *qué hardware existe y cómo está conectado*, separado del código. Se procesa en build time y se convierte en macros de C (`devicetree_generated.h`): no hay parsing en runtime. No se programa contra el DT, sino contra las macros que genera.
- **APIs / opciones centrales (2–3):**
    - `build/zephyr/zephyr.dts`: el árbol final ya fusionado (SoC `.dtsi` + placa `.dts` + overlays), con comentarios `/* in archivo:línea */` que dicen de dónde salió cada propiedad.
    - `chosen` y `aliases`: puntos de entrada que eligen nodos por rol (`zephyr,console = &uart0`, `sw0 = &button0`).
    - `pinctrl-0` / `pinmux`: en el ESP32-S3 la GPIO matrix permite sacar casi cualquier señal por casi cualquier pin, así que el pinctrl define el ruteo señal ↔ GPIO.
- **Limitación que menciona la doc:** 
    - [Build Time]: Si deshabilitas un nodo padre asignándole `status = "disabled";`, sus nodos hijos **no se deshabilitan automáticamente**.
    - [Build Time]: Dado que la API de `zephyr/devicetree.h` se basa en la expansión en cascada de macros del preprocesador, un error de sintaxis o un identificador incorrecto puede generar mensajes de error de compilación extremadamente largos e indescifrables.
    - [C Programming]: **Los identificadores de nodo no son valores ni variables:** Un *node identifier* (como `DT_NODELABEL(i2c1)`) es una macro de preprocesador C, no una variable, dirección de memoria o tipo de dato.
- **Fuentes leídas:** [Cuaderno NotebookLM](https://notebook.google.com/notebook/f26a63d8-ac5b-4c68-923d-04f407143172), contrastado con la doc oficial:
    - [Syntax and structure → `status`](https://docs.zephyrproject.org/latest/build/dts/intro-syntax-structure.html): «a child node is not implicitly disabled when its parent node is disabled».
    - [Troubleshooting → Do not track macro expansion](https://docs.zephyrproject.org/latest/build/dts/troubleshooting.html): «Compiler messages for devicetree errors can sometimes be very long».
    - [API usage → Node identifiers](https://docs.zephyrproject.org/latest/build/dts/api-usage.html): «Node identifiers are not values».

### Qué hice
1. Compilé la app de la etapa para generar el `zephyr.dts`.
2. Partí de `chosen` para encontrar la consola (`zephyr,console = &uart0`) y después busqué por `compatible` cada tipo de nodo.
3. Seguí cada `pinctrl-0` hasta su nodo en `pin-controller` y decodifiqué los `pinmux` con `ESP32_PINMUX` (`esp-pinctrl-common.h`), verificando contra los macros del `esp32s3_devkitc-pinctrl.dtsi`.
4. Decodifiqué `gpios` del botón BOOT (`#gpio-cells = 2` → pin + flags).

```bash
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e03-device-tree/
grep -n -A11 'chosen {' build/zephyr/zephyr.dts
grep -n 'compatible = ".*uart' build/zephyr/zephyr.dts   # idem .*gpio, .*i2c, .*spi, gpio-keys
grep -n -A15 '<label>_default:' build/zephyr/zephyr.dts  # nodos pinctrl
```

Archivos tocados: `etapas/e03-device-tree/*` (copia de la app de e02), `docs/evidencias/e03/*`

### Resultado

| Nodo | Estado | Pines (de `pinmux` / `gpios`) |
| --- | --- | --- |
| `uart0` (consola, 115200) | okay | TX = GPIO43 (`output-high`), RX = GPIO44 (`bias-pull-up`) |
| `gpio0` / `gpio1` | okay | 32 + 22 pines |
| `i2c0` | disabled | SDA = GPIO1, SCL = GPIO2 (open-drain, pull-up) |
| `i2c1` | disabled | SDA = GPIO4, SCL = GPIO5 (open-drain, pull-up) |
| `spi2` (FSPI) | okay | MISO = GPIO13, SCLK = GPIO12, CS0 = GPIO10, MOSI = GPIO11 (`output-low`) |
| `spi3` | okay | MISO = GPIO40, SCLK = GPIO21, CS0 = GPIO14, MOSI = GPIO41 (`output-low`) |
| `button0` (`gpio-keys`) | — | `<&gpio0 0 0x11>` → GPIO0, `GPIO_PULL_UP \| GPIO_ACTIVE_LOW` |

### Evidencia
- [dt-mapa.md](evidencias/e03/dt-mapa.md) — árbol relevante con los pines decodificados (checkpoint)
- [03.1-dt-map-gen.md](evidencias/e03/03.1-dt-map-gen.md) — compilación, greps por nodo y sección "Decodificación de `pinmux`" con tablas por periférico

### Particularidades de la placa
- GPIO matrix del ESP32-S3: los macros `SPIM2_MOSI_GPIO11` etc. existen para cada combinación señal/pin; el valor numérico empaqueta `pin | sig_i << 6 | sig_o << 15`, con `0x1FF` = sin señal.
- SPI2 aparece como **FSPI** en el mapa de señales (`esp32s3-gpio-sigmap.h`).
- GPIO33-37 se evitan para SPI3 porque los usa la PSRAM octal.
- Botón BOOT = GPIO0 (pin de strapping), activo en bajo con pull-up interno.

### Qué aprendí y pendiente
- **Aprendizaje:** el `zephyr.dts` es el árbol final y sus comentarios `/* in ...:línea */` llevan directo a la fuente. En ESP32 el `pinmux` es un número empaquetado que se decodifica a mano. Un nodo pinctrl tiene varios grupos cuando sus pines necesitan propiedades eléctricas distintas (`output-high`, `bias-pull-up`, `output-low`). Las celdas de una referencia (`gpios`) las fija el `#xxx-cells` del proveedor.
- **Pendiente:** por qué el `.dtsi` pone `output-low` solo en MOSI no está documentado en la fuente (hipótesis: nivel de reposo conocido). El alias real del botón y su pin se formalizan en 3.2.

## Defensa e02

**Entregable:** `Kconfig` propio (`etapas/e02-kconfig/Kconfig`) + tres variantes de `prj.conf` con tamaños medidos y `rom_report`: [02-entregable-variantes.md](evidencias/e02/02-entregable-variantes.md). Resumen de la medición (FLASH, ESP32-S3):

| Variante | FLASH |
| --- | --- |
| A — `LOG=y`, `USE_LOG=y` | 136308 B |
| B — `LOG=y`, `USE_LOG=n` | 136276 B |
| C — `LOG=n` | 135124 B |

**Regla de los dos targets:** las tres variantes también compilan sin warnings en `native_sim` y corren con la misma salida (`LOG_INF` en A, `printk` en B y C). Detalle en la sección `native_sim` del entregable.

**1. ¿Cuál es la diferencia entre `default y` y `select`?**

Respuesta: El default es un valor sugerido inicial para una configuracion si el usuario no especifica nada, se puede modificar por `prj.conf` o por cmake y respeta las dependencias `depends on` (se ignora el default si no se cumplen). Select es una dependencia inversa, la config que la ejecuta activa una opcion externa, idependientemente de si sus dependencias estan activas y no es modificable por el usuario.

**2. ¿Por qué `#ifdef CONFIG_FOO` puede ocultar errores que `IS_ENABLED()` no oculta?**

Respuesta: Porque `#ifdef CONFIG_FOO` remueve el bloque de codigo si no esta definida la macro, antes de que el compilador de C la vea, por lo que hasta que la MACRO no este definida, escapa al chequeo del compilador y un cambio de api del codigo removido en la precompilacion puede ser ignorado hasta el momento eventual donde se active esa config.

**3. ¿Dónde buscás todas las opciones disponibles de un subsistema?**

Respuesta: las busco  en menuconfig en informacion del simbolo `west build -b <board> -t menuconfig`. Busco el subsistema  con la `/NOMBRE_SISTEMA` y te muesta todas la configuraciones asociadas, dependencias y valores actuales. Otra opcion es el buscador oficial en la doc de zephyr [Kconfig Searcher](https://docs.zephyrproject.org/latest/kconfig.html)

## e02.6 — Provocar "mi opción quedó en `n`" y diagnosticarlo con método

**Fecha:** 2026-11-27 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e02.6: diagnostico de opcion en n` (b8f28b3)
**Estado:** ✅ checkpoint verificado

### Objetivo
Provocar a propósito el caso en que una opción asignada a `y` queda en `n`, y escribir un procedimiento para diagnosticarlo.
Checkpoint: el procedimiento de diagnóstico queda escrito en la bitácora.

### Qué hice
- Dejé `CONFIG_LOG=n` en `prj.conf` y agregué `CONFIG_FEATURE_CONDITIONAL_USE_LOG=y`, una opción cuya dependencia (`LOG`) no se cumple.
- Compilé, flasheé y miré el monitor:

```bash
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig
grep -E "FEATURE_CONDITIONAL" build/zephyr/.config
west flash && west espressif monitor -p /dev/ttyUSB0
west build -t menuconfig     # buscar con /FEATURE_CONDITIONAL_USE_LOG
```

Archivos tocados: `etapas/e02-kconfig/prj.conf` (experimento; ver Pendiente)

### Resultado
- Kconfig emitió un warning, pero el build **no abortó** y el binario se generó y se flasheó (FLASH 135124 B):

```text
warning: FEATURE_CONDITIONAL_USE_LOG (defined at .../etapas/e02-kconfig/Kconfig:48) was assigned
the value 'y' but got the value 'n'. Check these unsatisfied dependencies: LOG (=n).
```

- `USE_LOG` no aparece en `build/zephyr/.config`.
- El firmware imprime `Feature conditional is enabled with PRINTK!`, o sea que la opción no tuvo efecto.
- En menuconfig, *Symbol information* muestra `Value: n` y `Direct dependencies (=n): FEATURE_CONDITIONAL(=y) && LOG(=n)`.

### Procedimiento de diagnóstico: "asigné `CONFIG_X=y` y no tuvo efecto"
1. **Leer los warnings de Kconfig del build.** `was assigned the value 'y' but got the value 'n'` más `unsatisfied dependencies: ...` apunta directo a la causa. Solo aparece si la opción fue asignada en un `.conf` o con `-D`; que no haya warning no descarta el problema.
2. **Mirar el `.config` final** (`build/zephyr/.config`):
   - el símbolo **no aparece** → está oculto por una dependencia no satisfecha;
   - `# CONFIG_X is not set` → es visible y está en `n` (ver e02.5, corrida con `LOG=y` y `USE_LOG=n`).
3. **Abrir menuconfig y buscar el símbolo con `/`.** Leer *Symbol information*: en `Direct dependencies (=n)` cada dependencia muestra su valor actual, y la que está en `=n` es la que bloquea.
4. **Si las dependencias se cumplen, buscar quién pisa el valor en las fuentes** (no en el `.config`). El log del build lista qué se cargó y en qué orden, y el último gana: defconfig de la placa, `prj.conf`, otros `.conf` (`boards/<placa>.conf`, `EXTRA_CONF_FILE`) y `-DCONFIG_...` (queda en `build/CMakeCache.txt`).
5. **Arreglar:** activar la dependencia (aquí `CONFIG_LOG=y`) o corregir el `.conf` que pisa el valor.
6. **Verificar:** recompilar y comprobar que el warning desapareció y que `.config` muestra `CONFIG_X=y`.

Si el símbolo no existe en absoluto (no solo está en `n`), mirar `build/Kconfig/` y `build/zephyr/kconfig/sources.txt` para ver si el Kconfig que lo define se cargó.

### Evidencia
- `docs/evidencias/e02/02.6-option-no-setted.md` — build, flash y monitor de la corrida provocada, y el procedimiento paso a paso con la salida de cada paso

### Qué aprendí y pendiente
- **Aprendizaje:** una opción asignada a `y` puede quedar en `n` sin que falle nada: el warning de Kconfig es la única señal, y no aborta el build (a diferencia del valor fuera de `range` de e02.3). Por eso el primer paso es leer los warnings y el segundo mirar el `.config`, no el `prj.conf`. El `.config` es el resultado; las fuentes son los `.conf`.
- **Pendiente:**
  - (opcional) El paso 4 del procedimiento no se ejercito en esta corrida (las dependencias no se cumplían). Falta probarlo con un caso donde otro `.conf` o un `-D` pise el valor.
- **Resuelto:** `rom_report` del entregable y defensa de la etapa (ver "Defensa e02").

## e02.5 — Opción propia que depende de un símbolo del sistema (`depends on LOG`)

**Fecha:** 2026-11-26 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e02.5: depends on de un subsistema (LOG)` (8c0aa0a)
**Estado:** ✅ checkpoint verificado

### Objetivo
Hacer que una opción mía dependa de un subsistema de Zephyr (`LOG`) y ver qué pasa cuando esa dependencia no se cumple.
Checkpoint: con `LOG=n` la opción desaparece de menuconfig y queda en `n` en `.config`; con `LOG=y` se puede elegir y cambia la salida.

### Qué hice
- `Kconfig`: nueva `FEATURE_CONDITIONAL_USE_LOG` (`bool`, `default n`, `depends on FEATURE_CONDITIONAL && LOG`).
- `feat_conditional.c`:
  - con `CONFIG_FEATURE_CONDITIONAL_USE_LOG`, `LOG_MODULE_REGISTER(feat_conditional, LOG_LEVEL_INF)` y `log_with_log()` (formatea con `vsnprintk` en un buffer de 96 B y emite con `LOG_INF`);
  - sin ella, `log_with_printk()` usa `vprintk`;
  - un puntero a función `feature_conditional_logger` elige una de las dos, y `feature_conditional()` / `feature_conditional_config()` lo usan en vez de llamar a `printk`;
  - el mensaje de `feature_conditional()` cambia según `IS_ENABLED(CONFIG_FEATURE_CONDITIONAL_USE_LOG)` ("with LOG!" / "with PRINTK!").
- `prj.conf`: agregué `CONFIG_LOG=n` como base.
- Tres corridas, cambiando solo `prj.conf`:

```bash
# 1. LOG=y, USE_LOG=y   2. LOG=y, USE_LOG=n   3. LOG=n
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig
grep -E "FEATURE_CONDITIONAL" build/zephyr/.config
west flash && west espressif monitor -p /dev/ttyUSB0
```

Archivos tocados: `etapas/e02-kconfig/Kconfig`, `etapas/e02-kconfig/prj.conf`, `etapas/e02-kconfig/src/feat_conditional.c`

### Resultado
| Corrida | Config | `.config` | Salida en monitor |
| --- | --- | --- | --- |
| 1 | `LOG=y`, `USE_LOG=y` | `CONFIG_FEATURE_CONDITIONAL_USE_LOG=y` | `<inf> feat_conditional: Feature conditional is enabled with LOG!` (más Baudrate y Timeout, con timestamp) |
| 2 | `LOG=y`, `USE_LOG=n` | `# CONFIG_FEATURE_CONDITIONAL_USE_LOG is not set` | `Feature conditional is enabled with PRINTK!` |
| 3 | `LOG=n` | el símbolo no aparece | `Feature conditional is enabled with PRINTK!` |

- En la corrida 3 la opción no se puede habilitar en menuconfig. En *Symbol information* figura `Value: n` y las dependencias directas `FEATURE_CONDITIONAL(=y) && LOG(=n)`.
- En la corrida 1 los mensajes de log salen con una línea en blanco entre sí, porque el texto ya termina en `\n` y el subsistema de log agrega el suyo.

### Mediciones
| Métrica | ESP32-S3 | Método / comando |
| --- | --- | --- |
| FLASH, `LOG=y`, `USE_LOG=y` | 136308 B | tabla "Memory region" de `west build` |
| FLASH, `LOG=y`, `USE_LOG=n` | 136276 B | idem |
| FLASH, `LOG=n` | 135124 B | idem |
| dram0_0_seg, `LOG=y` / `LOG=n` | 52176 B / 40720 B | idem (corridas 1 y 3) |

Habilitar `LOG` cuesta ~1,1 KB de FLASH y ~11,4 KB de dram0 aunque ningún módulo lo use; usarlo desde `feat_conditional` suma solo 32 B más de FLASH.

### Evidencia
- `docs/evidencias/e02/02.5-system-dependency.md` — build, `.config`, flash y monitor de las tres corridas, y menuconfig con *Symbol information* de la corrida 3
- `docs/evidencias/e02/02.5-logger-on.prj.conf`, `02.5-logger-off.prj.conf`, `02.5-logger-disabled.prj.conf` — `prj.conf` de cada corrida

### Qué aprendí y pendiente
- **Aprendizaje:** `depends on` también puede apuntar a símbolos de Zephyr, no solo a los míos. Si la dependencia está en `n`, mi opción queda oculta y vale `n`, sin error ni warning. La salida por consola no cambió en la corrida 3 porque el código cae al camino de `printk`. Habilitar un subsistema tiene costo de memoria aunque no se use.
- **Pendiente:** En 2.6, diagnosticar opciones que quedan en `n` por dependencias.

## e02.4 — Opciones Kconfig usadas desde C (`IS_ENABLED()` y `CONFIG_` numérico)

**Fecha:** 2026-11-25 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b66 · **Commit:** `e02.4: Usando Kconfig desde el codigo` (aa0c206)
**Estado:** ✅ checkpoint verificado

### Objetivo
Usar mis opciones Kconfig en C con `IS_ENABLED()` y con valores numéricos `CONFIG_*`.
Checkpoint: cambiar el valor cambia el comportamiento sin editar código.

### Qué hice
- `main.c`: reemplacé `#ifdef CONFIG_FEATURE_CONDITIONAL` por `if (IS_ENABLED(CONFIG_FEATURE_CONDITIONAL)) {...} else {...}`. El header `feat_conditional.h` se incluye siempre.
- `feat_conditional.c`: nueva `feature_conditional_config()` que imprime `CONFIG_FEATURE_CONDITIONAL_BAUDRATE` y `CONFIG_FEATURE_CONDITIONAL_TIMEOUT`.
- Tres corridas sin tocar el código entre una y otra, solo la configuración:

```bash
# 1. prj.conf: 115200 baud y timeout 200
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig
# 2. valores inyectados por línea de comandos
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig -- -DCONFIG_FEATURE_CONDITIONAL_921600_BAUD=y -DCONFIG_FEATURE_CONDITIONAL_TIMEOUT=500
# 3. módulo deshabilitado
west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig -- -DCONFIG_FEATURE_CONDITIONAL=n
# en cada una: west flash && west espressif monitor -p /dev/ttyUSB0
```

Archivos tocados: `etapas/e02-kconfig/src/main.c`, `etapas/e02-kconfig/src/feat_conditional.c`, `etapas/e02-kconfig/include/feat_conditional.h`

### Resultado
| Corrida | Config | Salida en monitor |
| --- | --- | --- |
| 1 | 115200 / 200 | `Feature Baudrate: 115200` / `Feature Timeout: 200` |
| 2 | 921600 / 500 | `Feature Baudrate: 921600` / `Feature Timeout: 500` |
| 3 | `FEATURE_CONDITIONAL=n` | `Feature conditional is disabled!` (rama `else`) |

Con el mismo código, cambiar la configuración cambió el comportamiento del firmware.

Con `=n` Kconfig emitió dos warnings: `FEATURE_CONDITIONAL_TIMEOUT was assigned the value '200' but got ''` y `choice symbol FEATURE_CONDITIONAL_115200_BAUD was selected (set =y), but no symbol ended up as the choice selection`. Ambos vienen de que `prj.conf` asigna símbolos cuya dependencia (`FEATURE_CONDITIONAL`) está en `n`. Son esperados en este escenario; se retoman en 2.6.

### Mediciones
| Métrica | ESP32-S3 | Método / comando |
| --- | --- | --- |
| FLASH, `FEATURE_CONDITIONAL=y` (115200 / 200) | 135108 B | tabla "Memory region" de `west build` |
| FLASH, `FEATURE_CONDITIONAL=y` (921600 / 500) | 135108 B | idem |
| FLASH, `FEATURE_CONDITIONAL=n` | 135060 B | idem |

### Evidencia
- `docs/evidencias/e02/02.4-kconf-options-from-code.md` — build, flash y monitor de las tres corridas, incluidos los warnings de la corrida con `=n`

### Qué aprendí y pendiente
- **Aprendizaje:** `IS_ENABLED()` deja ambas ramas visibles para el compilador y elimina la que no aplica, a diferencia de `#ifdef`. Un `CONFIG_<int>` es una constante de compilación; para un `choice`, el `int` auxiliar traduce la elección a número. `-DFEATURE_X=y` sin `CONFIG_` es solo una variable de CMake: Zephyr traslada a Kconfig únicamente `CONFIG_*`, y el síntoma es el warning `Manually-specified variables were not used`.
- **Pendiente:** 2.5 (`depends on` de un subsistema) y diagnóstico de opciones en `n` en 2.6.

## e02.3 — `choice` de velocidad y `range` de timeout en Kconfig

**Fecha:** 2026-11-23 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e02.3: choice de velocidad y range de timeout` (a841090)
**Estado:** ✅ checkpoint verificado

### Objetivo
Agregar a mi `Kconfig` un `choice` de velocidad de comunicación y un `int` con `range` para el timeout, ambos dependientes de `FEATURE_CONDITIONAL`.
Checkpoint: las opciones aparecen en menuconfig solo con el módulo activo, el valor llega a `build/zephyr/.config` y un valor fuera de rango es rechazado.

### Qué hice
- Agregué en `etapas/e02-kconfig/Kconfig` un `choice FEATURE_CONDITIONAL_SPEED_COMM` con tres opciones (9600, 115200, 921600 baud), con `depends on FEATURE_CONDITIONAL` y `default FEATURE_CONDITIONAL_9600_BAUD`.
- Agregué `FEATURE_CONDITIONAL_TIMEOUT` (`int`, `range 50 1000`, `default 100`, `depends on FEATURE_CONDITIONAL`).
- Seleccioné en `prj.conf` el baudrate con `CONFIG_FEATURE_CONDITIONAL_115200_BAUD=y` y fijé `CONFIG_FEATURE_CONDITIONAL_TIMEOUT=200`.
- Verifiqué en `menuconfig` con el módulo en `y` y en `n`, y en `build/zephyr/.config` con `grep`.
- Probé un valor fuera de rango (`CONFIG_FEATURE_CONDITIONAL_TIMEOUT=2000`) para ver cómo reacciona Kconfig.

```bash
$ west build -t menuconfig
$ grep -E "FEATURE_CONDITIONAL" build/zephyr/.config
```

Archivos tocados: `etapas/e02-kconfig/Kconfig`, `etapas/e02-kconfig/prj.conf`

### Resultado
Con `FEATURE_CONDITIONAL=y` aparecen el choice (115200 baud) y el timeout (200). Con `n` desaparecen ambos, lo que confirma el `depends on`.

```text
CONFIG_FEATURE_CONDITIONAL=y
# CONFIG_FEATURE_CONDITIONAL_9600_BAUD is not set
CONFIG_FEATURE_CONDITIONAL_115200_BAUD=y
# CONFIG_FEATURE_CONDITIONAL_921600_BAUD is not set
CONFIG_FEATURE_CONDITIONAL_BAUDRATE=115200
CONFIG_FEATURE_CONDITIONAL_TIMEOUT=200
```

Con `TIMEOUT=2000` Kconfig descartó el valor, volvió al default (100) y **abortó la configuración**: "ignored due to being outside the active range ([50, 1000]) -- falling back on defaults" y "Aborting due to Kconfig warnings". menuconfig también rechaza ese valor al editarlo.

### Evidencia
- [02.3-choice-range.md](evidencias/e02/02.3-choice-range.md) — capturas de menuconfig con el módulo en `y`/`n`, `.config` resultante y log del error de rango

### Problemas y diagnóstico
- **Síntoma:** `west build -t menuconfig` falló al parsear el `Kconfig`:
  `Kconfig:23: error: couldn't parse 'value 9600': syntax error`
- **Hipótesis descartadas:** ninguna probada; el mensaje apuntaba directo a la línea.
- **Causa raíz:** dos errores de modelo. (1) `value` no es una palabra clave de Kconfig. (2) Un `choice` solo admite símbolos `bool` (o `tristate`), no `int`, así que no se puede elegir un número directamente.
- **Arreglo:** las tres opciones del choice pasaron a `bool`, y agregué un `int` sin prompt, `FEATURE_CONDITIONAL_BAUDRATE`, que traduce la opción elegida a un número con `default 9600 if ...`, `default 115200 if ...`, etc. También saqué `optional` del choice, porque con un `default` definido no tenía sentido.
- **Segundo error (en `prj.conf`):** había escrito `CONFIG_FEATURE_CONDITIONAL_SPEED_COMM=FEATURE_CONDITIONAL_115200_BAUD`. Un choice no se asigna por su nombre: se activa la opción elegida con `CONFIG_FEATURE_CONDITIONAL_115200_BAUD=y`.
- **Método para la próxima vez:** ante un error de parseo de Kconfig, ir a la línea que indica el mensaje y revisar que cada palabra sea una palabra clave válida (`bool`, `int`, `default`, `depends on`, `range`, `help`, `choice`...).

### Qué aprendí y pendiente
- **Aprendizaje:** un `choice` selecciona entre símbolos `bool`; para obtener un valor numérico a partir de la elección se usa un `int` auxiliar con `default <valor> if <opción>`. Un valor fuera de `range` no se aplica en silencio: en Zephyr es un warning que aborta la configuración.
- **Pendiente:** el código C todavía no consume `CONFIG_FEATURE_CONDITIONAL_BAUDRATE` ni `CONFIG_FEATURE_CONDITIONAL_TIMEOUT`; `feature_conditional()` solo imprime un mensaje fijo. Falta agregar un `printk` con ambos valores y comprobar la salida por consola con otra combinación (p. ej. 921600 y timeout 500).

## e02.2 — Mi Kconfig y opcion de configuracion en menuconfig

**Fecha:** 2026-11-23 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e02.2: Kconfig y mi propia opcion de configuracion` (77263d1)
**Estado:** ✅ checkpoint verificado

### Objetivo
Creá un `Kconfig` en tu app con un `bool` que habilita una feature
Checkpoint: la opción aparece en menuconfig bajo tu menú.

### Qué hice
- Modifique el archivo `Kconfig` en la raiz de la app que traia de la e01.6 y le agregue a `FEATURE_CONDITIONAL` una dependencia y la linea de ayuda
- `depends on PRINTK` porque la unica funcion del modulo lo utiliza
- `help` Que explica la razon de ser de esta nueva opcion
- Finalmente para crear la entrada en el menu use `menu "Mi aplicacion"` y envolvi toda la declaracion con un `endmenu` al final (si no aparecia en el top menu de menuconfig)

```bash
$ west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig/
$ west build -t menuconfig
$ west build -t rom_report
```

Archivos tocados: `etapas/e02-kconfig/prj.conf`, `etapas/e02-kconfig/Kconfig`

### Resultado

Opcion visible en menuconfig y modulo activado desde `prj.conf` con `CONFIG_FEATURE_CONDITIONAL=y`

```text
    Mi aplicacion  --->
    Devicetree Info  ----
    Modules  --->
    Board Options  --->
    Hardware Configuration  --->
    XTENSA Options  --->
    General Architecture Options  --->
[ ] Support code/data section relocation
...

```

Salida de `rom_report` para comprobar la inclusion en el arbol de compilacion del modulo activado por la opcion `CONFIG_FEATURE_CONDITIONAL`

```bash
├── /                                                                                              67   0.11%  - 
│   └── home                                                                                       67   0.11%  - 
│       └── uki                                                                                    67   0.11%  - 
│           ├── Documentos                                                                         47   0.08%  - 
│           │   └── codigos                                                                        47   0.08%  - 
│           │       └── learn-zephyr                                                               47   0.08%  - 
│           │           └── etapas                                                                 47   0.08%  - 
│           │               └── e02-kconfig                                                        47   0.08%  - 
│           │                   └── src                                                            47   0.08%  - 
│           │                       ├── feat_conditional.c                                         14   0.02%  - 
│           │                       │   └── feature_conditional                                    14   0.02%  0x4200036c .text
│           │                       ├── main.c                                                     19   0.03%  - 
│           │                       │   └── main                                                   19   0.03%  0x42000348 .text
│           │                       └── saludos.c                                                  14   0.02%  - 
│           │                           └── saludo_base                                            14   0.02%  0x4200035c .text
│           └── zephyr-sdk-1.0.1                            
```

### Evidencia
- [02.2-custom-kconfig.md](evidencias/e02/02.2-custom-kconfig.md) — salida completa de info de menuconfig + vista de opciones

### Qué aprendí y pendiente
- **Aprendizaje:** Aprendi a hacer mi propia entrada en las opciones de menuconfig y activar o desactivar el modulo desde el CLI 
- **Pendiente:** ninguno

## e02.1 — Navegar menuconfig y buscar opciones conocidas

**Fecha:** 2026-11-22 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e02.1: Búsqueda de opciones con menuconfig` (7094e4a)
**Estado:** ✅ checkpoint verificado

### Objetivo
Navegar `west build -t menuconfig` y encontrar tres opciones que ya venías usando; leer su ayuda y sus dependencias.
Checkpoint: sabés usar la búsqueda del menuconfig.

### Lectura dirigida
- **Qué problema resuelve:** En lugar de compilar un kernel gigantesco y genérico, Zephyr utiliza Kconfig para incluir únicamente las librerías, drivers y componentes del sistema operativo que tu aplicación necesita explícitamente. Todo aquello que no habilites es **eliminado en tiempo de compilación**
- **APIs / opciones centrales (2–3):**
    - `$ west build -b <BOARD> -t menuconfig` CLI de búsqueda de opciones de Kconfig
    - `Depends on: CONFIG_MY_FEAT` Genera una dependencia de una opción respecto de otra
    - `default` valor por defecto de la opción si no se le asigna valor
- **Limitación que menciona la doc:** Falla en activar ciertas configuraciones: una asignación en `prj.conf` no es una orden imperativa, sino una
    **petición de configuración**. Kconfig evalúa una estructura de árbol con reglas de dependencia (`depends on`). Si las dependencias previas de una opción **no están satisfechas**, Kconfig descartará silenciosamente la asignación y quedará el valor por default
- **Fuentes leídas:**
    - [Kconfig — Configuration System](https://docs.zephyrproject.org/latest/build/kconfig/index.html)
    - [Kconfig Tips and Best Practices](https://docs.zephyrproject.org/latest/build/kconfig/tips.html)

### Qué hice
- Compilé el proyecto normalmente para la placa de trabajo y luego el target menuconfig.
- Busqué con /NOMBRE_DE_OPCION + ?. En menuconfig se busca con /, y ? muestra la ayuda de un ítem.

```bash
$ west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig/
$ west build -t menuconfig
```

Archivos tocados: `etapas/e02-kconfig/*`

### Resultado

| Opción | Valor efectivo | Depende de | Define |
| --- | --- | --- | --- |
| `CONFIG_MAIN_STACK_SIZE` | 3072 (`prj.conf`) | ninguna | kernel/Kconfig:140 |
| `CONFIG_PRINTK` | y | ninguna | subsys/debug/Kconfig:152 |
| `CONFIG_FEATURE_CONDITIONAL` | n | ninguna | etapas/e02-kconfig/Kconfig:1 |

### Evidencia
- `docs/evidencias/e02/02.1-menuconfig.md` — capturas/salida de las 3 opciones con su ayuda y dependencias

### Qué aprendí y pendiente
- **Aprendizaje:** Uso de menuconfig, barra de búsqueda, acceso a info y lectura de su salida
- **Pendiente:** Visualizar una opción con dependencias (`depends on` no vacío)
- **Resuelto:** `MAIN_STACK_SIZE` se define una sola vez (`kernel/Kconfig:140`, con prompt); SoCs, placas y arquitecturas solo agregan `default` condicionales sin prompt. Se usa el primero cuya condición se cumple: en ESP32-S3 es 4096 (`soc/espressif/esp32s3/Kconfig.defconfig:16`), y `prj.conf` lo sobrescribe a 3072.

## Defensa e01
*Respondida el 2026-11-20, sin consultar documentación ni notas.*

**1. ¿En qué orden se mergean `prj.conf`, `boards/<target>.conf` y los defaults de la board?**

Respuesta: El orden es similar al del log de compilacion de `west`. Default de la placa -> `prj.conf` -> `boards/<placa>.conf`
Donde la fuente de la izquierda es pisada por la de la derecha. El default de la placa esta compuesta por kconfig del kernel y librerias de zephyr y _defconfig de las placas provistas por el fabricante (tambien con orden de superposicion de izquiera a derecha).

**2. ¿Por qué `zephyr.dts` no es igual al `.dts` de la board?**

Respuesta: porque zephyr.dts es el devicetree final resultante de la fusion de los dts del board, los dtsi del soc y la arquitectura, y los overlays de la aplicacion. El .dts de la board es la especificacion de hardware tal como viene de fabrica 

**3. ¿Qué diferencia hay entre poner `CONFIG_X=y` en `prj.conf` y pasarlo como `-DCONFIG_X=y`?**

Respuesta: Pasarlo por linea de comando va directo a la cache de cmake y tiene mayor prioridad en la cadena de generacion/fusion de kconfig.
Por otro lado, no queda versionado ya que se aloja en el build de cmake, mientras que en el prj.conf forma parte del codigo fuente del proyecto.
Es importante aclarar que pasar una variable por línea de comandos `-DCONFIG_X=y` **no fuerza la opción mágicamente ignorando las reglas de Kconfig**:

* Kconfig procesa la petición y valida sus dependencias.
* Si `CONFIG_X` requiere de otra opción que no está activa, o si depende de un nodo de hardware que está desactivado en el Devicetree (`status = "disabled";`), Kconfig emitirá un aviso (*warning*) durante la fase de configuración de CMake y **descartará el valor solicitado**,

#### Autoevaluación
| Pregunta | ¿Respondida correctamente? | Qué me faltó |
| --- | --- | --- |
| 1 | parcial | Distinguir los `default` de los símbolos en `Kconfig`/`Kconfig.defconfig` de board y SoC del `<board>_defconfig`, y que este último lo mantiene el proyecto Zephyr, no el fabricante. |
| 2 | sí | |
| 3 | sí | |

**Resultado:** ✅ aprobada (2 sí + 1 parcial)
**Dudas que quedaron:** Diferencias entre `_defconfig` y `Kconfig.defconfig`

## e01.6 — Compilacion condicional

**Fecha:** 2026-11-16 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.6: Archivo fuente condicional segun opcion Kconfig` (c5aedc2)
**Estado:** ✅ checkpoint verificado

### Objetivo
Compilar condicionalmente un fuente para que se incluya o no en el binario final
Checkpoint: ver aparecer y desaparecer el modulo en el rom_report segun si la opcion de configuracion esta activa o no.

### Qué hice
- Cree un fuente y su correspondiente cabecera `feat_conditional.c` y `feat_conditional.h`
- Cree un archivo nuevo `Kconfig` en la raiz de la app con una opcion nueva desactivada por default `FEATURE_CONDITIONAL`
- Agregue en el `CMakeLists.txt` la compilacion condicionada a la opcion anterior con `target_sources_ifdef(CONFIG_FEATURE_CONDITIONAL app PRIVATE src/feat_conditional.c)` (Kconfig agrega el prefijo `CONFIG_` al simbolo `FEATURE_CONDITIONAL`; el nombre completo lo escribo yo explicitamente en CMake)
- En `main.c` incluyo y llamo a la funcion del modulo condicional solo si la macro correspondiente esta definida `#ifdef CONFIG_FEATURE_CONDITIONAL`. Esta macro es generada automaticamente en `autoconf.h` por zephyr
- Compile 2 veces, una usando `-- -DCONFIG_FEATURE_CONDITIONAL=y` y otra sin nada con `west` y genere en ambos casos el `rom_report`

```bash
$ west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e01-app-layout/ -- -DCONFIG_FEATURE_CONDITIONAL=y
$ west build -t rom_report

$ west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e01-app-layout/
$ west build -t rom_report
```

Archivos tocados: `etapas/e01-app-layout/include/feat_conditional.h`, `etapas/e01-app-layout/src/feat_conditional.c`, `etapas/e01-app-layout/src/main.c`, `etapas/e01-app-layout/Kconfig`

### Resultado

Se pudo encontrar en la rama `src` que aparecio en un build y desaparecio en el otro segun la `CONFIG`

```bash
── /                                                                                              67   0.11%  - 
│   └── home                                                                                       67   0.11%  - 
│       └── uki                                                                                    67   0.11%  - 
│           ├── Documentos                                                                         47   0.08%  - 
│           │   └── codigos                                                                        47   0.08%  - 
│           │       └── learn-zephyr                                                               47   0.08%  - 
│           │           └── etapas                                                                 47   0.08%  - 
│           │               └── e01-app-layout                                                     47   0.08%  - 
│           │                   └── src                                                            47   0.08%  - 
│           │                       ├── feat_conditional.c                                         14   0.02%  - 
│           │                       │   └── feature_conditional                                    14   0.02%  0x4200036c .text
│           │                       ├── main.c                                                     19   0.03%  - 
│           │                       │   └── main                                                   19   0.03%  0x42000348 .text
│           │                       └── saludos.c                                                  14   0.02%  - 
│           │                           └── saludo_base                                            14   0.02%  0x4200035c .text

```

### Evidencia
- [01.6-compilacion-condicional.md](evidencias/e01/01.6-compilacion-condicional.md) — salida completa de las compilaciones + fragmento del `rom_report` 

### Particularidades de la placa
- Dado que se demostro en el micropaso anterior que el reporte no funciona con `native_sim`, el `rom_report` solo se realizo para la placa real `esp32s3` (FLASH: 135060 B con la opcion en `y` vs 135028 B en `n`, +32 B)
- Por la regla de los dos targets, verifique tambien `native_sim`: compila sin warnings con la opcion en `y` y en `n`; con `y` el `.config` tiene `CONFIG_FEATURE_CONDITIONAL=y` y se imprime "Feature conditional is enabled!", con `n` no se imprime

### Qué aprendí y pendiente
- **Aprendizaje:** Crear opcion de `Kconfig` e inyectarla como parametro en la compilacion con west. Ademas se podria usar los archivos `prj.conf` o `boards/*.conf` para habilitarla de forma permanente
- **Pendiente:** ninguno

## e01.5 — Reportes de memoria ROM/RAM en ambos targets

**Fecha:** 2026-11-15 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.5: Reportes rom_report y ram_report en ambos targets` (ada19ef)
**Estado:** ✅ checkpoint verificado

### Objetivo
Correr `west build -t rom_report` y `-t ram_report` en los dos targets e interpretar qué componente ocupa más.
Checkpoint: saber leer el árbol del reporte y decir qué parte de la memoria es de la app y cuál es del SoC/HAL.

### Qué hice
- Corrí `rom_report` y `ram_report` sobre `esp32s3_devkitc/esp32s3/procpu` con el build ya configurado (`-t` es el target de CMake, la placa se elige con `-b`).
- Repetí ambos reportes con `-b native_sim` (`-p always` en el primero para cambiar de placa).
- Leí `build/rom.json` y `build/ram.json` para ordenar el árbol por tamaño, y para el RAM del ESP32-S3 revisé además `build/zephyr/zephyr_final.map` y `readelf -SW zephyr.elf`.

```bash
west build -t rom_report
west build -t ram_report
west build -p always -b native_sim -t rom_report ./etapas/e01-app-layout/
west build -b native_sim -t ram_report ./etapas/e01-app-layout/
```

Archivos tocados: ninguno de la app (solo evidencia en `docs/evidencias/e01/`).

### Resultado

**ESP32-S3.** ROM total 58 292 B, repartido así:

| Componente | Bytes | % |
| --- | --- | --- |
| HAL de Espressif (`WORKSPACE/modules/hal/espressif`) | 34 288 | 58.8 |
| Zephyr propio (`ZEPHYR_BASE`) | 14 754 | 25.3 |
| `(hidden)` | 6 998 | 12.0 |
| `(no paths)` (incluye `__l_vfprintf`, 1 416 B) | 2 200 | 3.8 |

Dentro del HAL: `esp_hw_support` 9 808 B, `spi_flash` 7 956 B, `esp_hal_mspi` 5 301 B. Dentro de Zephyr: `drivers` 6 812 B, `kernel` 3 363 B.

RAM: el JSON suma 123 160 B, pero el 90.3 % es `(hidden)` (111 224 B), un nodo sin hijos. Lo que se pudo atribuir con nombre, confirmado en el `.map`:

| Símbolo | Bytes |
| --- | --- |
| `kheap__system_heap` (`mempool.c`) | 4 164 |
| `z_interrupt_stacks` (`init.c`, `ISR_STACK_SIZE=2048`) | 2 048 |
| `z_main_stack` (`init.c`, `MAIN_STACK_SIZE=1024`) | 1 024 |
| stack idle (`init.c`, `IDLE_STACK_SIZE=1024`) | 1 024 |

Las secciones de datos del enlazador (`.dram0.data` + `.dram0.noinit` + `.dram0.bss`) suman unos 15.5 KB, que es la RAM real de la app. Del `(hidden)`, `.dram0.dummy` (22.5 KB) y el IRAM (~38 KB) explican unos 60 KB; **el resto no lo pude atribuir**.

**native_sim.** ROM 10 642 B y RAM 5 557 B, con ~94 % y ~89 % en `(hidden)`. Lo único con nombre es `__udivmoddi4` (453 B), `native_sim` (125 B) y archivos de pocos bytes. El reporte no sirve para medir tamaño: la app es un ejecutable de Linux, sin regiones de flash/RAM, y el runtime del host no entra en el análisis.

### Mediciones
| Métrica | native_sim | ESP32-S3 | Método / comando |
| --- | --- | --- | --- |
| ROM (flash) | 10 642 B (no comparable) | 58 292 B | `west build -t rom_report` |
| RAM | 5 557 B (no comparable) | 123 160 B en el JSON; ~15.5 KB en secciones de datos | `west build -t ram_report` |

### Evidencia
- [01.5-reports.md](evidencias/e01/01.5-reports.md) — salida completa de los cuatro reportes

### Problemas y diagnóstico
- **Síntoma:** en `native_sim` ambos reportes salen casi vacíos (`(hidden)` ~90 %). En el ESP32-S3, el RAM también tiene un `(hidden)` enorme.
- **Hipótesis descartadas:** que fuera un error de mi build. Los nodos con nombre coinciden con el `.map` en el ESP32-S3, así que el reporte está bien armado.
- **Causa raíz:** en `native_sim` no hay imagen de firmware; en el ESP32-S3, el origen de los 111 KB de `(hidden)` queda sin verificar (hay relleno `.dram0.dummy` y código en IRAM, pero no cubre todo).
- **Arreglo:** no hay arreglo; el método es usar una placa con firmware real y cruzar con el `.map`.
- **Método para la próxima vez:** nunca leer el total del reporte; mirar los nodos con nombre de archivo y verificarlos en `zephyr_final.map`.

### Particularidades de la placa
- El RAM total del reporte del ESP32-S3 incluye IRAM y relleno del enlazador, por eso no es el consumo real de la app.

### Qué aprendí y pendiente
- **Aprendizaje:** `-t` es el target de CMake y la placa va con `-b`. Los reportes se leen de arriba hacia abajo por componente, y `native_sim` no sirve para medir memoria.
- **Pendiente:** el ROM del reporte (58 292 B) no coincide con el `FLASH` de la tabla del build (135 028 B en 01.4); no sé aún por qué. Tampoco sé qué contiene el `(hidden)` de 111 KB del RAM.

## e01.4 — Consola del sistema en device tree

**Fecha:** 2026-11-14 · **Sesiones:** 1 · **Target:** esp32s3
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.4: Identificado la consola del sistema en dts final` (a2022e1)
**Estado:** ✅ checkpoint verificado

### Objetivo
Encontrar el nodo chosen en el device tree final `build/zephyr/zephyr.dts` e identificar cual es la consola del sistema
Checkpoint: sabés qué periférico y qué puerto USB estás usando para ver los logs.

### Qué hice

Compile nuevamente la aplicacion para el target `esp32s3_devkitc_procpu` y utilice `grep` para buscar el nodo chosen en el device tree final resultante del build.
Con eso pude ver todo el contenido del nodo chosen, que es utilizado para mapear caracteristicas del sistema con un periferico especifico, que cumplira una labor global en el sistema (no es un nodo de hardware ordinario)

```bash
$ grep -A 10 "chosen {" build/zephyr/zephyr.dts
    chosen {
        zephyr,canbus = &twai;                    /* in zephyr/dts/xtensa/espressif/esp32s3/esp32s3_common.dtsi:22 */
        zephyr,entropy = &trng0;                  /* in zephyr/dts/xtensa/espressif/esp32s3/esp32s3_common.dtsi:23 */
        zephyr,flash-controller = &flash;         /* in zephyr/dts/xtensa/espressif/esp32s3/esp32s3_common.dtsi:24 */
        zephyr,sram = &sram1;                     /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:26 */
        zephyr,console = &uart0;                  /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:27 */
        zephyr,shell-uart = &uart0;               /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:28 */
        zephyr,flash = &flash0;                   /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:29 */
        zephyr,code-partition = &slot0_partition; /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:30 */
        zephyr,bt-hci = &esp32_bt_hci;            /* in zephyr/boards/espressif/esp32s3_devkitc/esp32s3_devkitc_procpu.dts:31 */
    };
```

### Resultado

Se encontro que los nodos `zephyr,console` y `zephyr,shell-uart` utilizan ambos la `uart0` del micro que esta fisicamente mapeado con el bridge UART/USB en la placa, y que el puerto nativo es el que Zephyr tiene mapeado al OTG. El bloque Serial/JTAG está deshabilitado en el DT de esta board.

```bash
    zephyr,console = &uart0;
    zephyr,shell-uart = &uart0;
```

### Evidencia
- [01.4-consola-dts.md](evidencias/e01/01.4-consola-dts.md) — el entregable

### Qué aprendí y pendiente
- **Aprendizaje:** los nodos standar del sistema tienen el prefijo `zephyr,` y se concentran dentro de `chosen`.
- **Pendiente:** con usb_otg activo, ¿sigue funcionando el JTAG del puerto nativo?

## e01.3 — Configuracion de software orden de precedencia en .conf

**Fecha:** 2026-11-12 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.3: Precedencia prj.conf vs boards/<board>.conf` (dfe94d6)
**Estado:** ✅ checkpoint verificado

### Objetivo
Encontrar el valor resultante de la opcion configurada en la config final `build/zephyr/.config` en cada target.
Checkpoint: definir el orden de precedencia de la configuracion

### Qué hice

- Agregué una nueva entrada en la config de software del proyecto `prj.conf` con distinto valor de la misma opción `CONFIG_MAIN_STACK_SIZE=3072`. Quiero ver cuál prevalece
- Compilé para ambos targets con `-p always` 
- Finalmente ejecuté el comando `$ grep -E "^(CONFIG_MAIN_STACK_SIZE=|# CONFIG_MAIN_STACK_SIZE is not set)" build/zephyr/.config` para ver el valor post-merge. 

El sistema de compilación de Zephyr resuelve las variables de Kconfig evaluándolas en el siguiente orden estricto de menor a mayor prioridad (donde cada capa posterior sobrescribe las anteriores)

1. Defaults del árbol Kconfig `(Kconfig / Kconfig.defconfig base)` [ Nivel 1: Menor prioridad ] 
2. defconfig de la placa `(boards/.../<BOARD>_defconfig)`
3. `prj.conf` (Configuración global de la aplicación)
4. `boards/<BOARD>.conf` (Configuración específica por placa en la app) [ Nivel 4: Mayor prioridad ]

*Se pudo obtener el orden de precedencia del log de west durante la compilación*

Archivos tocados: `etapas/e01-app-layout/prj.conf`

### Resultado

Se observó coincidencia con el presupuesto teorico y pudimos comprobar: 

1- **Config global del proyecto `prj.conf` pisa a `Kconfig` base y `boards/.../<BOARD>_defconfig` de la placa**
2- **Config de la placa del proyecto `boards/<board>.conf` pisa a config global del proyecto `prj.conf` y por ende a los otros 2 archivos de configuracion**

*El orden entre `kconfig` y `<board>_defconfig` no se comprueba aqui, ya que escapa los objetivos de este micropaso*

```bash
# Resultado native_sim
$ grep -E "^(CONFIG_MAIN_STACK_SIZE=|# CONFIG_MAIN_STACK_SIZE is not set)" build/zephyr/.config
CONFIG_MAIN_STACK_SIZE=2048

# Resultado esp32s3
$ grep -E "^(CONFIG_MAIN_STACK_SIZE=|# CONFIG_MAIN_STACK_SIZE is not set)" build/zephyr/.config
CONFIG_MAIN_STACK_SIZE=1024

# Resultado para prj.conf (sin conf por board)
$ grep -E "^(CONFIG_MAIN_STACK_SIZE=|# CONFIG_MAIN_STACK_SIZE is not set)" build/zephyr/.config
CONFIG_MAIN_STACK_SIZE=3072
```

> También se puede observar desde el log de west durante la compilación

```bash
# Ejemplo native_sim
Parsing /home/uki/zephyrproject/zephyr/Kconfig
Loaded configuration '/home/uki/zephyrproject/zephyr/boards/native/native_sim/native_sim_defconfig' # kconfig placa soportada por zephyr
Merged configuration '/home/uki/Documentos/codigos/learn-zephyr/etapas/e01-app-layout/prj.conf' # kconfig general del proyecto
Merged configuration '/home/uki/Documentos/codigos/learn-zephyr/etapas/e01-app-layout/boards/native_sim.conf' # kconfig de la placa dentro del proyecto
Configuration saved to '/home/uki/Documentos/codigos/learn-zephyr/build/zephyr/.config' # Resultado
Kconfig header saved to '/home/uki/Documentos/codigos/learn-zephyr/build/zephyr/include/generated/zephyr/autoconf.h'

# Ejemplo native_sim sin boards/
Parsing /home/uki/zephyrproject/zephyr/Kconfig
Loaded configuration '/home/uki/zephyrproject/zephyr/boards/native/native_sim/native_sim_defconfig'
Merged configuration '/home/uki/Documentos/codigos/learn-zephyr/etapas/e01-app-layout/prj.conf'
Configuration saved to '/home/uki/Documentos/codigos/learn-zephyr/build/zephyr/.config'
Kconfig header saved to '/home/uki/Documentos/codigos/learn-zephyr/build/zephyr/include/generated/zephyr/autoconf.h'
```

### Evidencia
- [01.3-conf-precedencia.md](evidencias/e01/01.3-conf-precedencia.md) — el entregable

### Qué aprendí y pendiente
- **Aprendizaje:** como se aplican las diferentes partes de la config de software (`kconfig`) y como buscar simbolos en el kconfig final con `grep`.
- **Pendiente:** ninguno

## e01.2 — Configuracion de software .conf segun target (board)

**Fecha:** 2026-11-11 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.2: Configs de software distintas segun board` (b094084)
**Estado:** ✅ checkpoint verificado

### Objetivo
Crear 2 archivos `<board>.conf` dentro de `/boards` y configurar la misma opcion con valores distintos en cada target
Checkpoint: el `build/zephyr/.config` resultante luego de la compilacion difiere en dicha opcion

### Qué hice

- Cree ambos archivos `boards/*.conf` con distinto valor de la misma opción `CONFIG_MAIN_STACK_SIZE`.
- Compile para ambos targets con `-p always` y guardando el `build/zephyr/.config` generado en cada caso.
- Finalmente ejecute el comando `$ diff` entre ambos archivos y busque el valor de la opcion en la salida de la consola.

Archivos tocados: `etapas/e01-app-layout/boards/`

### Resultado
Se observo la diferencia esperada con los 2 valores configurados dentro de `boards/*.conf`

> Se observan mas diferencias en el diff debido a que ambas boards tienen **distinta arquitectura** y por lo tanto su kconfig base es distinto

```bash
$ diff docs/evidencias/e01/native.conf docs/evidencias/e01/esp32s3.conf

...
...
38c34
< CONFIG_MAIN_STACK_SIZE=2048
---
> CONFIG_MAIN_STACK_SIZE=1024
45,46c41,42
...
...
```

### Evidencia
- [01.2-boards-conf.md](evidencias/e01/01.2-boards-conf.md) — el entregable
- [native.conf](evidencias/e01/native.conf) — config resultante luego del merge para native_sim
- [esp32s3.conf](evidencias/e01/esp32s3.conf) — config resultante luego del merge para esp32s3

### Qué aprendí y pendiente
- **Aprendizaje:** Donde buscar el resultado luego de la compilacion de la configuracion de software `build/zephyr/.config`.
- **Pendiente:** ninguno

## e01.1 — Construir app desde cero

**Fecha:** 2026-11-10 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e01.1: app layout desde cero` (572a68e)
**Estado:** ✅ checkpoint verificado

### Objetivo
Crear una app con 2 archivos fuentes y un header file. Modificar cmake file en consecuencia
Checkpoint: la app compila para ambas placas

### Lectura dirigida
- **Qué problema resuelve:** compilacion basada en la aplicacion, zephyr se recompila con tu app para lograr el binario con huella de flash mas pequeña segun tu configuracion. Desacopla app de la placa, biblotecas y arquitectura del soc, permitiendo personalizar configuraciones y librerias utilizadas sin tocar el framework ni el RTOS.
- **APIs / opciones centrales (2–3):** CMakeLists.txt:
    - Vincular el build system de tu app con el de zephyr: `find_package(Zephyr REQUIRED HINTS $ENV{ZEPHYR_BASE})`
    - Agregar directorios de busqueda de header files: `target_include_directories(app PRIVATE include)`
    - Agregar fuentes a la compilacion: `target_sources(app PRIVATE src/main.c src/saludos.c)`
- **Limitación que menciona la doc:** 
    - Orden de las llamadas en CMakeLists.txt: project() y target_sources(app ...) deben ir después de find_package(Zephyr). project() va después para no interferir con project(Zephyr-Kernel), y app es un target que define find_package().
    - El build system recompila solo lo que cree afectado por los cambios, y a veces falla y no recompila archivos necesarios. En ese caso hay que forzar una compilación desde cero (west build -p always). Es lo que me pasó al cambiar de app
- **Fuentes leídas:** 
    - [Cuaderno propio NotebookLM](https://notebook.google.com/notebook/f26a63d8-ac5b-4c68-923d-04f407143172)

### Qué hice

En primer lugar cree el `CMakeLists.txt`, procurando la vinculacion de mi app con zephyr a traves de `find_package()` e incluir en el target lib de zephyr tanto los fuentes con `target_sources()`, como los directorios de busqueda de headers files `target_include_directories()`.

En segundo lugar cree el `prj.conf` para habilitar la escritura por consola (libreria `printk`) en el proyecto, por lo que es necesario habilitar un paquete de software a traves de kconfig.

Luego cree los fuentes en `src/*` con el punto de entrada de la app (`main.c`) y un modulo para realizar saludos (`saludos.c`). Finalmente cree el header file para el modulo de saludos en `include/saludos.h`.

Archivos tocados: `etapas/e01-app-layout/`

### Resultado
Se observo el saludo en la consola para ambas placas, por lo que se pudo comprobar el correcto funcionamiento del `CMakeLists.txt` y `prj.conf`

### Evidencia
- [01.1-crear-app.md](evidencias/e01/01.1-crear-app.md) — el entregable

### Problemas y diagnóstico
- **Síntoma:** `west build` se negó a compilar:

```bash
$ west build -b native_sim etapas/e01-app-layout/
ERROR: Build directory "/home/uki/Documentos/codigos/learn-zephyr/build" is for application "/home/uki/Documentos/codigos/learn-zephyr/etapas/e00-entorno/hello_world", but source directory "/home/uki/Documentos/codigos/learn-zephyr/etapas/e01-app-layout" was specified; please clean it, use --pristine, or use --build-dir to set another build directory
FATAL ERROR: refusing to proceed without --force due to above error
```

- **Causa raíz:** `build/` quedó configurado para la app de e00 (`hello_world`) y west no permite reutilizarlo para otra aplicación.
- **Arreglo:** `$ west build -p always -b native_sim etapas/e01-app-layout/`
- **Método para la próxima vez:** usar siempre `-p always` al cambiar de app o de target, o un `--build-dir` distinto por etapa.

### Particularidades de la placa
- **Puerto USB:** `west flash` autoseleccionó `/dev/ttyACM0` (USB-Serial/JTAG), pero el monitor lo abrí en `/dev/ttyUSB0` y mostró los logs. Hay que determinar en 1.4 cuál es la consola real y por qué.
- **Warning de arranque:** `SHA-256 comparison failed ... Attempting to boot anyway...`. La app arranca igual; no lo investigué en este micro-paso.

### Qué aprendí y pendiente
- **Aprendizaje:** la estructura correcta del `CMakeLists.txt`
- **Pendiente:** ninguno

## Defensa e00
*Respondida el 2026-11-09, sin consultar documentación ni notas.*

**1. ¿Qué diferencia hay entre el repo `zephyr` y el workspace de west?**

Respuesta:
### Zephyr
Es un repositorio ubicado *dentro* del west workspace, cuyo principal proposito es proveer el codigo fuente del kernel del RTOS y las reglas de compilacion con sus scripts auxiliares.
Ademas contiene drivers de dispositivos, descripcion de arquitectura de procesadores, subsistemas, test y ejemplos.

### West workspace
Es el `top dir` (directorio, no repositorio) del ecosistema y alberga la config de west, el repositorio de zephyr, librerias de terceros y HALs de fabricantes en `modules/`, herramientas en `/tools` y bootloaders como mcuBoot en `bootloader/`.
Se encarga de coordinar todos estos repositorios y sincronizar con sus versiones correctas para lograr una compilacion coherente

El manifest repository es aquel que contiene el archivo `west.yml` en su raiz y fija que modulos y versiones requiere el ecosisma, los cuales son sincronizados con `west update`.
El workspace es definido con el directorio oculto `.west` donde se aloja ademas la config de west

**2. ¿Por qué Espressif distribuye los blobs de RF por separado y qué implica para tu proyecto?**

Respuesta:

Los blobs son archivos binarios ya compilados que en este caso Espressif distribuye empaquetado. Habilitan el uso de RF, tanto WiFi como bluetooth. No estan como codigo fuente en el repo del hal porque se considera ventaja comercial de la empresa y porque al tener certificaciones de RF sobre su SOC, es mas facil mantenerlas si el codigo certificado no es modificable por el usuario final. En la practica, cada vez que se hace un west update -> hay que repetir la descarga de los blobs a demanda con `west blobs fetch` o sus funcionalidades asociadas pueden dejar de funcionar o tener errores de compilacion o linker por simbolos no definidos que cambiaron.

**3. ¿Qué pasa si no borrás `build/` tras cambiar `prj.conf`?**

Respuesta:

Tus cambios en el proj.conf pueden no impactarse, dado que en `/build` se guarda una cache de CMake y de .config que es el resultado de la consolidacion final jerarquica de todas las reglas Kconfig (tu app, la placa, valores por defecto, etc).
Una forma de evitar este problema es, a la hora de compilar, utilizar la opcion `-p always` pero solo cuando se se cambia de board, de app u opciones de prj.conf. No es necesario para cambio en el codigo fuente del proyecto y con `-p auto` puede detectar cuando se requiere un borrado de la misma o hacer compilacion incremental

#### Autoevaluación
| Pregunta | ¿Respondida correctamente? | Qué me faltó |
| --- | --- | --- |
| 1 | sí | Falta decir que `zephyr` es el manifest repository de *este* workspace (`west init -m`)|
| 2 | parcial | "Ventaja comercial" y "certificaciones de RF" están afirmados sin fuente: son hipótesis, no hechos. Falta el motivo documentado (licencia de los binarios distinta a la del árbol de Zephyr). Lo de "símbolos no definidos tras `west update`" es plausible pero no lo reprodujiste. |
| 3 | parcial | La idea central es correcta, pero la afirmación "los cambios de `prj.conf` pueden no impactarse" es imprecisa y no está probada. Falta distinguir qué detecta CMake solo y qué no (p. ej. archivos nuevos como `boards/*.conf` u overlays, cambio de board/app con el mismo `build/`). |

**Resultado:** ✅ aprobada (1 sí + 2 parciales; las correcciones de 2 y 3 quedan como pendiente)
**Dudas que quedaron:** fuente documentada del motivo de los blobs; experimento para la pregunta 3 (cambiar `prj.conf` sin `-p always` y comprobar en `build/zephyr/.config`).

## e00.7 — Documentar el entorno (`docs/setup.md`)

**Fecha:** 2026-11-03 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 (`bc5d59d1b6657cfeef30124b818c8fbd69da68ac`) · **Commit:** `e00.7: setup.md para reproducir el entorno` (0b372b4)
**Estado:** 🟡 parcial (documento escrito, reproducción desde cero sin probar)

### Objetivo
Escribir `docs/setup.md` con comandos exactos, versiones y el commit de Zephyr en uso.
Checkpoint: otra persona podría reproducir el entorno.

### Qué hice
Redacté `docs/setup.md` a partir de las evidencias 00.1 a 00.6 y de consultas de solo lectura al
entorno real para completar las versiones. No compilé ni flasheé nada en este micro-paso.

```bash
$ west --version; west list zephyr; west list hal_espressif
$ cd ~/zephyrproject/zephyr && git rev-parse HEAD && git describe --tags --always && cat VERSION
$ cat ~/zephyr-sdk-1.0.1/sdk_version
$ python3 --version; pip --version; pip freeze
$ cmake --version; ninja --version; dtc --version; gcc --version
$ dpkg-query -W -f='${Package} ${Version}\n' <paquetes apt de 0.1>
$ lsb_release -d; uname -r; id -nG
```

Archivos tocados: `docs/setup.md`, `docs/bitacora.md`

### Resultado
`setup.md` cubre: tabla de versiones, dependencias apt, venv y west, workspace y SDK, fijado del
commit de Zephyr, blobs, variables de sesión (`ZEPHYR_BASE`), build/run/flash en ambos targets,
particularidades de la placa, permisos (`dialout`) y `pip freeze` completo (179 paquetes).

### Evidencia
- [setup.md](setup.md) — el entregable
- Las versiones salen de [00.1](evidencias/e00/00.1-entorno.md) a [00.6](evidencias/e00/00.6-out_of_tree.md) y de las consultas listadas arriba (no guardadas como archivo).

### Problemas y diagnóstico
- **Hallazgo:** `west init --mr main` sigue una rama que se mueve; repetir los comandos hoy no da el mismo árbol. `west list zephyr` muestra `HEAD` (el manifest repo no tiene rev fija), por eso el commit se obtiene con `git rev-parse HEAD` dentro de `zephyr/`.
- **Arreglo:** `setup.md` indica `git checkout <commit>` en `zephyr/` antes de `west update`.
- **Sin verificar:** ese procedimiento de fijado no lo corrí. Tampoco hay evidencia de cuándo se agregó el usuario al grupo `dialout`.

### Qué aprendí y pendiente
- **Aprendizaje:** reproducibilidad real = versión de cada herramienta + commit exacto de Zephyr + lista de paquetes Python (las dependencias de Zephyr no están pineadas con `==`).
- **Pendiente:** probar `setup.md` en un directorio/usuario limpio para pasar el estado a ✅; decidir si investigo las advertencias de SHA-256/tamaño de flash (arrastrado de 0.5); 0.8 (opcional, `west debug`).

## e00.6 — Compilar hello world como Out of Tree

**Fecha:** 2026-11-03 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e00.6: Hello world como app out of tree` (14d95b9)
**Estado:** ✅ checkpoint verificado

### Objetivo
Compilar y flashear `samples/hello_world` en ambos targets desde un directorio fuera del workspace de zephyr
Checkpoint: Salida de consola con saludo propio y nombre de la placa para ambos targets

### Qué hice

```bash
$ cp -r ~/zephyrproject/zephyr/samples/hello_world/ ./etapas/e00-entorno/
$ export ZEPHYR_BASE=~/zephyrproject/zephyr

# Compilacion y flasheo en native_sim
$ west build -p always -b native_sim ./etapas/e00-entorno/hello_world/
$ west build -t run
-- west build: running target run
[2/3] cd /home/uki/Documentos/codigos/learn-zephyr/build && /home/uki/Documentos/codigos/learn-zephyr/build/zephyr/zephyr.exe
*** Booting Zephyr OS build v4.5.0-rc3-10-gbc5d59d1b665 ***
Hello World desde mi código! native_sim/native

...

# Compilacion y flaseo en esp32s3_devkitc/esp32s3/procpu
$ west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e00-entorno/hello_world/
$ west flash
$ west espressif monitor -p /dev/ttyUSB0

...

*** Booting Zephyr OS build v4.5.0-rc3-10-gbc5d59d1b665 ***
Hello World desde mi código! esp32s3_devkitc/esp32s3/procpu
```

Archivos tocados: `~/Documentos/codigos/learn-zephyr/etapas/e00-entorno/hello_world/*`

### Resultado
Compilacion y ejecucion exitosa del ejemplo, pudiendo visualizar la salida por consola desde el monitor
para ambos targets

### Evidencia
- [00.6-out_of_tree.md](evidencias/e00/00.6-out_of_tree.md)

### Problemas y diagnóstico
- **Síntoma:** no pude compilar desde mi directorio
```bash
  usage: west [-h] [-z ZEPHYR_BASE] [-v] [-q] [-V] <command> ...
  west: unknown command "build"; do you need to run this inside a workspace?.
```
- **Causa raíz:** west no encontraba el comando build por que estaba siendo ejecutado desde fuera de un workspace
- **Arreglo:** definir la variable de entorno `ZEPHYR_BASE` -> asi busca ahi el directorio `.west/` y por ende detecta el workspace
- **Método para la próxima vez:** lanzar `source ~/zephyrproject/zephyr/zephyr-env.sh` luego de activar el entorno virtual para exportar `ZEPHYR_BASE`.

### Qué aprendí y pendiente
- **Aprendizaje:** tres tipos de app segun donde se ubique el repositorio de la app respecto el repositorio de zephyr. **Repository app** (dentro de `~/zephyrproject/zephyr/`) - **Workspace app** (dentro de west workspace pero fuera de `~/zephyrproject/zephyr/`)- **Freestanding app** (fuera de west).

> - `west zephyr-export` es para que CMake encuentre Zephyr por su cuenta.
> - `ZEPHYR_BASE` es para West encuentre el workspace cuando corre fuera del mismo.
>
> Lo busca subiendo desde el directorio actual hasta un `.west`y sino subiendo desde `ZEPHYR_BASE`

- **Pendiente:** 0.7 (crear archivo para reproduccion del entorno con versiones exactas de cada herramienta)

## e00.5 — Compilar hello world en target real

**Fecha:** 2026-11-01 · **Sesiones:** 1 · **Target:** esp32s3_devkitc/esp32s3/procpu
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e00.5: Compilar y correr hello world en target real` (83bef76)
**Estado:** ✅ checkpoint verificado

### Objetivo
Compilar y flashear `samples/hello_world` en la placa real (esp32s3_devkitc/esp32s3/procpu) y monitorear la consola desde el host.
Checkpoint: Salida de consola con saludo y nombre de la placa

### Qué hice

```bash
$ cd ~/zephyrproject/zephyr
$ west build -p always -b esp32s3_devkitc/esp32s3/procpu samples/hello_world/

$ west flash
$ west espressif monitor -p /dev/ttyUSB0

...
...

*** Booting Zephyr OS build v4.5.0-rc3-10-gbc5d59d1b665 ***
Hello World! esp32s3_devkitc/esp32s3/procpu
```

Archivos tocados: `-`

### Resultado
Compilacion y ejecucion exitosa del ejemplo, pudiendo visualizar la salida por consola desde el monitor

```bash
(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ west espressif monitor -p /dev/ttyUSB0
--- idf_monitor on /dev/ttyUSB0 115200 ---
--- Quit: Ctrl+] | Menu: Ctrl+T | Help: Ctrl+T followed by Ctrl+H ---
ESP-ROM:esp32s3-20210327
Build:Mar 27 2021
rst:0x1 (POWERON),boot:0x18 (SPI_FAST_FLASH_BOOT)
SPIWP:0xee
Octal Flash Mode Enabled
For OPI Flash, Use Default Flash Boot Mode

...
...

*** Booting Zephyr OS build v4.5.0-rc3-10-gbc5d59d1b665 ***
Hello World! esp32s3_devkitc/esp32s3/procpu
```

### Evidencia
- [00.5-target_real.md](evidencias/e00/00.5-target_real.md)

### Problemas y diagnóstico
- **Síntoma:** al enchufar la placa no aparecía en `lsusb` ni `/dev/ttyACM*`/`/dev/ttyUSB*`. `journalctl -k` mostraba:
  `usb 1-1: device descriptor read/64, error -71` y `usb usb1-port1: unable to enumerate USB device`.
- **Hipótesis descartadas:** puerto de la placa (falló igual en `UART` y en `USB`) y puerto de la PC (`port1` y `port2`). Drivers, permisos y Zephyr no aplican: el fallo ocurre antes de cargar drivers.
- **Causa raíz:** el cable. Con otro cable la placa enumeró de inmediato.
- **Arreglo:** cambiar el cable por uno que transfiera datos.
- **Método para la próxima vez:** `journalctl -k -f` mientras se enchufa. `error -71` = problema eléctrico/de protocolo del bus (cable, puerto), no de software. Ver `lsusb` y `ls -l /dev/serial/by-id/`.
- **Advertencias en el arranque (no resueltas):** el bootloader imprime `SHA-256 comparison failed ... Attempting to boot anyway` y `Detected size(32768k) larger than the size in the binary image header(8192k)`. Arranca igual. El build dijo `SHA256 digest is not appended`, lo que encaja con el hash esperado de ceros; es una hipótesis, no la verifiqué.

### Particularidades de la placa
- **Dos puertos USB:** `USB` (nativo, Espressif USB-Serial/JTAG, `303a:1001`, `/dev/ttyACM0`) y `UART` (Silicon Labs CP2102N, `10c4:ea60`, `/dev/ttyUSB0`).
- **Consola:** `zephyr,console = &uart0` en `esp32s3_devkitc_procpu.dts` y `CONFIG_ESP_CONSOLE_UART_NUM=0`, por eso la salida de la aplicación sale por el puerto `UART`. El bootloader sí se ve por el puerto `USB`.
- **Flasheo:** `west flash` autoseleccionó `/dev/ttyACM0` (puerto `USB`).
- **`--reset-type watchdog-reset`:** no hizo falta. `west flash` normal reinició y arrancó solo.
- Los números `ttyACM*`/`ttyUSB*` pueden cambiar entre conexiones; `/dev/serial/by-id/` es estable.

### Qué aprendí y pendiente
- **Aprendizaje:** el puerto `USB` sirve para flashear, y cuando Zephyr toma el control los mensajes de la aplicación salen por `UART`. Necesito ambos puertos conectados para flashear y ver el hello world, y especificar con `-p /dev/ttyUSB0` el puerto del monitor. Ante un error de enumeración USB, lo primero a descartar es el cable.
- **Pendiente:** 0.6 (`hello_world` en ambos targets desde directorio local, fuera del árbol de Zephyr). Decidir si investigo las advertencias de SHA-256 y tamaño de flash.

## e00.4 — Compilar hello world en native_sim

**Fecha:** 2026-10-28 · **Sesiones:** 1 · **Target:** native_sim
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e00.4: Compilar y correr hello world en native_sim` (4ae5857)
**Estado:** ✅ checkpoint verificado

### Objetivo
Primera compilacion en zephyr. Se compila un ejemplo en placa native_sim que corre en el host
Checkpoint: Salida de consola con saludo y nombre de la placa

### Qué hice

```bash
$ cd ~/zephyrproject/zephyr

$ west build -p always -b native_sim samples/hello_world/

$ west build -t run
```

Archivos tocados: `-`

### Resultado
Compilacion y ejecucion exitosa del ejemplo, pudiendo visualizar la salida por consola

```bash
(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ west build -t run
-- west build: running target run
[2/3] cd /home/uki/zephyrproject/zephyr/build && /home/uki/zephyrproject/zephyr/build/zephyr/zephyr.exe
*** Booting Zephyr OS build v4.5.0-rc3-10-gbc5d59d1b665 ***
Hello World! native_sim/native
```

### Evidencia
- [00.4-native_sim.md](evidencias/e00/00.4-native_sim.md)

### Qué aprendí y pendiente
- **Aprendizaje:** Native_sim es una plataforma donde se compila zephyr y la aplicacion con el tooling de host. Genera un binario standar ejecutable desde la pc que permite testear y depurar con herramientas de host facilmente.
- **Pendiente:** 0.5 (`hello_world` en placa real `esp32s3_devkitc/esp32s3/procpu`).

## e00.3 — Blobs de Espressif

**Fecha:** 2026-10-26 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e00.3: Descarga de blobs de Espressif` (75acaba)
**Estado:** ✅ checkpoint verificado

### Objetivo
Descargar los binarios de Espressif. Por que son necesarios? Para el uso de RF (WiFi, BLE)
Checkpoint: Blobs descargados

### Qué hice

```bash
$ cd ~/zephyrproject

$ source .venv/bin/activate

$ west blobs fetch hal_espressif
```

Archivos tocados: `-`

### Resultado
Ahora se puede usar las funciones de RF: WiFi y BLE
A significa presente (M es fallo de hash y D es ausente).

```bash
(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject$ west blobs list hal_espressif
hal_espressif A lib/esp32c5/libble_app.a lib /home/uki/zephyrproject/modules/hal/espressif/zephyr/blobs/lib/esp32c5/libble_app.a

...
...

hal_espressif A lib/esp32s3/libcoexist.a lib /home/uki/zephyrproject/modules/hal/espressif/zephyr/blobs/lib/esp32s3/libcoexist.a
```

### Evidencia
- [00.3-blobs.md](evidencias/e00/00.3-blobs.md)

### Qué aprendí y pendiente
- **Aprendizaje:** Siempre activar el entorno de python venv, si no west no existe. Cada vez que se hace un `$ west update` se debe descargar los blobs porque al no estar en el repositorio del modulo `hal_espressif` no se sincroniza automaticamente `west update`. 
- **Pendiente:** 0.4 (`hello_world` en `native_sim`).

## e00.2 — Inicializar workspace y tooling

**Fecha:** 2026-10-25 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** v4.5.0-rc3-10-gbc5d59d1b665 · **Commit:** `e00.2: Workspace west inicializado y HAL de Espressif presente` (5a1c4c2)
**Estado:** ✅ checkpoint verificado

### Objetivo
Inicializar el workspace y herramientas de python usadas por west
Checkpoint: HAL de Espressif instalado

### Qué hice

```bash
$ cd ~/zephyrproject
$ west init -m https://github.com/zephyrproject-rtos/zephyr --mr main . # --mr main sigue el branch main y no un tag (reproducibilidad de 0.7)
$ west update

$ west packages pip --install
$ west zephyr-export

$ cd ~/zephyrproject/zephyr
$ west sdk install
```

Archivos tocados: `-`

### Resultado
`west init`, `west update`, `west packages pip --install`, `west zephyr-export` y `west sdk install` terminaron sin errores (`All done.` al final de la instalación del SDK).

```bash
(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ west list | grep hal_espressif
hal_espressif modules/hal/espressif        cc81db00233af6020f2fea9fbb0d0098fb3d0d86 https://github.com/zephyrproject-rtos/hal_espressif

(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ cat VERSION
VERSION_MAJOR = 4
VERSION_MINOR = 5
PATCHLEVEL = 0
VERSION_TWEAK = 0
EXTRAVERSION = rc3

(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ git rev-parse HEAD
bc5d59d1b6657cfeef30124b818c8fbd69da68ac

(.venv) uki@uki-HP-Laptop-15-dy2xxx:~/zephyrproject/zephyr$ git describe --tags --always
v4.5.0-rc3-10-gbc5d59d1b66
```

```bash
$ cat ~/zephyr-sdk-1.0.1/sdk_version
1.0.1
```

Zephyr SDK instalado: **1.0.1** (`~/zephyr-sdk-1.0.1`).

### Evidencia
- [00.2-workspace.md](evidencias/e00/00.2-workspace.md)

### Qué aprendí y pendiente
- **Aprendizaje:** zephyr es el manifest repository y no un módulo más, por eso la versión en uso se obtiene dentro de `zephyr/` con `cat VERSION` y `git describe --tags --always`.
- **Pendiente:** 0.3 (`west blobs fetch hal_espressif`) y 0.4 (`hello_world` en `native_sim`).

## e00.1 — Dependencias de host y west

**Fecha:** 2026-10-25 · **Sesiones:** 1 · **Target:** ambos
**Zephyr:** n/a (workspace sin inicializar, se hace en 0.2) · **Commit:** `e00.1: Instalacion de host deps y west` (b3b9240)
**Estado:** ✅ checkpoint verificado

### Objetivo
Instalar las dependencias de host, west y entorno de python funcionando.
Checkpoint: CLI de west y cmake responden al comando de version

### Lectura dirigida
- **Qué problema resuelve:** provisionamiento del framework, administracion de sus paquetes y modulos, herramientas de desarrollo, flasheo y depuracion.
Desacopla hardware, de drivers, librerias e IDE, utilizando build system nativos de C y cross compilation
- **APIs / opciones centrales (2–3):** CLI west:
    - Compilacion desde cero para correr en host: `$ west build -p always -b native_sim <ruta/app>`
    - Ejecucion de binario nativo de host: `$ west build -t run`
    - Grabar en un microcontrolador fisico el binario generado: `$ west flash`
- **Limitación que menciona la doc:** siempre activar el entorno virtual de python antes de arrancar una sesion de trabajo
- **Fuentes leídas:** 
    - [Cuaderno propio NotebookLM](https://notebook.google.com/notebook/f26a63d8-ac5b-4c68-923d-04f407143172)
    - [Getting Started de Zephyr](https://docs.zephyrproject.org/latest/develop/getting_started/index.html)

### Qué hice

```bash
$ sudo apt install --no-install-recommends -y git cmake ninja-build gperf ccache dfu-util device-tree-compiler wget python3-dev python3-venv python3-pip make gcc gcc-multilib g++-multilib libsdl2-dev libmagic1

$ mkdir ~/zephyrproject
$ cd ~/zephyrproject/

$ python3 -m venv .venv
$ source .venv/bin/activate

$ pip install --upgrade pip
$ pip install west
```

Archivos tocados: `-`

### Resultado
Todo instalado con normalidad 

```bash
$ west --version
West version: v1.5.0

$ cmake --version
cmake version 3.28.3

CMake suite maintained and supported by Kitware (kitware.com/cmake).
```

### Evidencia
- [00.1-entorno.md](evidencias/e00/00.1-entorno.md)

### Qué aprendí y pendiente
- **Aprendizaje:** Instalacion del entorno y varios conceptos del ecosistema (build system, cross compiler, virtual env de python)
- **Pendiente:** Instalacion de SDK, requiere `$ west init` que se pide en el 0.2 y luego `$ west sdk install` (resuelto en e00.2, SDK 1.0.1)
