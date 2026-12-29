# Mapa de memoria del núcleo en ensamblador (PIC16F1829 = PICAXE 20M2)

Objetivo: lo que el 20M2 da al usuario son dos programas de 2048 bytes, 512 bytes de `table`, 512 de RAM y 256 de EEPROM.

## Flash (8192 palabras de 14 bits)

| Zona | Uso | Palabras |
| --- | --- | --- |
| `0000`–`14BF` | firmware | 5312 |
| `14C0`–`19BF` | programa, slot 0 | 1280 |
| `19C0`–`1EBF` | programa, slot 1 | 1280 |
| `1EC0`–`1FFF` | `table` empaquetada (293 palabras) y mapa de tareas | 320 |

Un programa de 2048 bytes son 1171 palabras, más la de longitud. Si se confirma que la tabla de retornos cuenta dentro de los 2048 bytes, cada slot puede bajar a 1184 y el firmware gana 192 palabras.

## RAM

| Zona | Uso |
| --- | --- |
| banco 0 (`020`–`06F`) | estado del intérprete |
| común (`070`–`07F`) | lo más usado; visible desde cualquier banco |
| lineal `2050`–`224F` | los 512 bytes del usuario; `b0` es `2050` |
| resto | pilas, tareas, búfer de descarga |

## Sin decidir

- Si `table` es una sola o una por slot en el 20M2 (sin medir).
