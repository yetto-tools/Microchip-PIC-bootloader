# Mapa de memoria del núcleo en ensamblador (PIC16F1829 = PICAXE 20M2)

Objetivo: lo que el 20M2 da al usuario son dos programas de 2048 bytes, **una `table` de 512 bytes por programa**, 512 de RAM y 256 de EEPROM.

## Flash (8192 palabras de 14 bits)

| Zona | Uso | Palabras |
| --- | --- | --- |
| `0000`–`141F` | firmware | 5152 |
| `1420`–`143F` | mapa de tareas (una palabra por slot) | 32 |
| `1440`–`18DF` | programa, slot 0 | 1184 |
| `18E0`–`1D7F` | programa, slot 1 | 1184 |
| `1D80`–`1EBF` | `table` del slot 0, empaquetada | 320 |
| `1EC0`–`1FFF` | `table` del slot 1, empaquetada | 320 |

Cada `table` son dos mitades de 256 bytes (las páginas 5 y 6 de la descarga) como ristra de bits, en 147 palabras de sus 160: así se escriben por separado y se leen con el mismo lector del programa.

## RAM

| Zona | Uso |
| --- | --- |
| banco 0 (`020`–`06F`) | estado del intérprete y de la plataforma |
| común (`070`–`07F`) | lo más usado; visible desde cualquier banco |
| lineal `2050`–`224F` | los 512 bytes del usuario; `b0` es `2050` |
| lineal `2250`–`22CF` | pilas de las tareas |
| lineal `22D0`–`22DD` | estado de los servos y de `setint` (banco 9) |
| lineal `23E0`–`23EF` | cifras de `sertxd` y profundidad de las pilas |

## Slots, medido en el 20M2

La descarga del slot 0 empieza por `AA` y la del slot 1 por `A8`; la del slot 1 no lleva EEPROM ni `69`. `run n` es `11111` + `11001110100` + operando: conserva variables y patas. Tras descargar un slot arranca ese slot; al alimentar y tras `reset`, el 0.
