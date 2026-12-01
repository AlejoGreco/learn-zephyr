# Entregable e02 — Kconfig propio y tres variantes de `prj.conf`

Target: `esp32s3_devkitc/esp32s3/procpu` · Zephyr v4.5.0-rc3-10-gbc5d59d1b665 · App: `etapas/e02-kconfig`

## Variantes

Las tres variantes son los `prj.conf` guardados en 2.5. Difieren solo en estas dos opciones:

| Variante | `prj.conf` | `CONFIG_LOG` | `CONFIG_FEATURE_CONDITIONAL_USE_LOG` | `.config` resultante |
| --- | --- | --- | --- | --- |
| A — logger on | `02.5-logger-on.prj.conf` | `y` | `y` | `CONFIG_FEATURE_CONDITIONAL_USE_LOG=y` |
| B — logger off | `02.5-logger-off.prj.conf` | `y` | `n` | `# CONFIG_FEATURE_CONDITIONAL_USE_LOG is not set` |
| C — LOG deshabilitado | `02.5-logger-disabled.prj.conf` | `n` | (no definida) | el símbolo no aparece |

El `Kconfig` propio es `etapas/e02-kconfig/Kconfig` (menú "Mi aplicacion").

## Cómo se generó

Un directorio de build por variante (`-d`), pasando el `prj.conf` con `-DCONF_FILE`. En cada build verifiqué en el log que se fusionó el archivo correcto (`Merged configuration '.../02.5-<variante>.prj.conf'`) y que no hubo warnings de Kconfig.

```bash
for v in logger-on logger-off logger-disabled; do
  west build -p always -b esp32s3_devkitc/esp32s3/procpu ./etapas/e02-kconfig \
    -d build-$v -- -DCONF_FILE=$PWD/docs/evidencias/e02/02.5-$v.prj.conf
  west build -d build-$v -t rom_report > rom-$v.txt
done
```

## Tamaños medidos

Tabla "Memory region" de `west build`:

| Variante | FLASH | iram0_0_seg | dram0_0_seg |
| --- | --- | --- | --- |
| A — logger on | 136308 B | 47008 B | 52176 B |
| B — logger off | 136276 B | 47028 B | 52208 B |
| C — LOG deshabilitado | 135124 B | 38904 B | 40720 B |

Total del `rom_report` (`Root`, `west build -t rom_report`):

| Variante | Root | `ZEPHYR_BASE` | `ZEPHYR_BASE/subsys` (logging) | `feat_conditional.c` |
| --- | --- | --- | --- | --- |
| A — logger on | 70528 B | 23780 B | 3297 B | 148 B |
| B — logger off | 70360 B | 23799 B | 3297 B | 85 B |
| C — LOG deshabilitado | 58492 B | 14754 B | no aparece | 85 B |

Diferencias:

| Comparación | FLASH | iram0 | dram0 | `rom_report` Root |
| --- | --- | --- | --- | --- |
| A − B (usar `LOG_INF` en el módulo) | +32 B | −20 B | −32 B | +168 B |
| B − C (habilitar `LOG` sin usarlo) | +1152 B | +8124 B | +11488 B | +11868 B |
| A − C | +1184 B | +8104 B | +11456 B | +12036 B |

## Diferencias coherentes en el `rom_report`

- **El subsistema `logging` aparece solo con `LOG=y`.** `ZEPHYR_BASE/subsys` pesa 3297 B (todo `logging`) en A y B, y no aparece en C.
- **`LOG=y` agrega código en más lugares.** Entre B y C crecen `lib` (5023 B vs 1700 B), `kernel` (4820 B vs 3363 B), `arch` (2128 B vs 1623 B), `drivers` (6996 B vs 6812 B), `include` (318 B vs 39 B) y `modules` (34773 B vs 34288 B).
- **Los símbolos propios del módulo cambian según la variante.** Solo en A existen `log_with_log` (102 B, `.text`) y `log_const_feat_conditional` (8 B, `log_const_area`). En B y C existe `log_with_printk` (39 B).
- **El módulo propio pesa más con logging:** `feat_conditional.c` ocupa 148 B en A y 85 B en B y C.

Extracto del `rom_report` de la variante A:

```text
│   ├── log_const_feat_conditional   8    0.01%  0x3fc917a0 log_const_area
│  │  ├── feat_conditional.c        148   0.21%  -
│  │  │  └── log_with_log           102   0.14%  0x42000438 .text
  └── logging                       3297  4.67%  -
```

Extracto de las variantes B y C:

```text
│  │  ├── feat_conditional.c        85    0.12%  -      (B)   / 0.15% (C)
│  │  │  └── log_with_printk        39    0.06%  0x42000430 .text   (B)
```

## Regla de los dos targets: `native_sim`

Las mismas tres variantes, sin cambiar código, compiladas para `native_sim` (2026-11-30):

```bash
for v in logger-on logger-off logger-disabled; do
  west build -p always -b native_sim ./etapas/e02-kconfig \
    -d build-ns-$v -- -DCONF_FILE=$PWD/docs/evidencias/e02/02.5-$v.prj.conf
  build-ns-$v/zephyr/zephyr.exe --stop_at=1
done
```

| Variante | Build | Warnings | `.config` | Salida |
| --- | --- | --- | --- | --- |
| A — logger on | OK | 0 | `CONFIG_LOG=y`, `CONFIG_FEATURE_CONDITIONAL_USE_LOG=y` | `<inf> feat_conditional: Feature conditional is enabled with LOG!` |
| B — logger off | OK | 0 | `CONFIG_LOG=y`, `# CONFIG_FEATURE_CONDITIONAL_USE_LOG is not set` | `Feature conditional is enabled with PRINTK!` |
| C — LOG deshabilitado | OK | 0 | `# CONFIG_LOG is not set`, `USE_LOG` no aparece | `Feature conditional is enabled with PRINTK!` |

En las tres el log confirma el archivo fusionado (`Merged configuration 'docs/evidencias/e02/02.5-<variante>.prj.conf'`) y las tres imprimen también `Feature Baudrate: 115200` y `Feature Timeout: 200`. El `.config` y el camino de salida (`LOG_INF` vs `printk`) coinciden con los del ESP32-S3: no hay dependencia de hardware en el código de la app.

No medí tamaños en `native_sim`: como se vio en e01.5, `rom_report` no sirve en ese target (el binario es un ejecutable del host, sin regiones de flash/RAM).

## Limitaciones

- **Los totales de `Memory region` y de `rom_report` no son comparables entre sí.** B − C es +1152 B en FLASH pero +11868 B en `rom_report`. No verifiqué la causa; compará cada métrica solo contra sí misma entre variantes.
- **La diferencia entre A y B es muy chica** (32 B de FLASH) y en iram0 y dram0 incluso va al revés (A tiene 20 B y 32 B menos que B). Los tres binarios son distintos, pero la diferencia grande es la de `LOG`, no la de `USE_LOG`.
- **No guardé los reportes completos** (~900 líneas cada uno): solo los extractos de arriba. Se regeneran con los comandos de la sección anterior.
