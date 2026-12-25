# Protocolo de descarga observado en un PICAXE 20M2 (firmware 8.A)

Medido el 2026-12-24 con PICAXE Editor 6 y el analizador de [analyzer/](analyzer/README.md). Serial a **4800 baudios, 8N1, invertido** (reposo en 0 V).

| Paso | Sentido | Bytes |
| --- | --- | --- |
| 1 | PC → PICAXE | Línea activa (*break*) alrededor de 1 s mientras busca el chip |
| 2 | PICAXE → PC | `F0` × 64, `A5`, `8A` |
| 3 | PC → PICAXE | `AA 00` (sin eco) |
| 4 | PC → PICAXE | 768 bytes, uno cada ~16 ms; el PICAXE devuelve eco de cada uno |
| 5 | PC → PICAXE | `69` (sin eco) |

El eco empieza unas 2 ms después del inicio de cada byte, es decir, al terminar de recibir sus 8 bits.

## Comprobado en el PIC16F1829

`firmware/loader20m2.c` (`./build.ps1 -Target 20M2Loader`) reproduce la secuencia: en `16f1829-program-blink-205309.vcd` PE6 hace un borrado y una descarga de `blink`, y el chip responde con 66 bytes de saludo y 768 de eco en cada uno, sin errores de trama. Todavía no guarda ni ejecuta el programa.

## Contenido de los 768 bytes

| Captura | Desde el desplazamiento 0 | Resto |
| --- | --- | --- |
| Borrado | `00 00 1E 1B C0` | ceros |
| `blink-20m2.bas` | `00 00 58 09 48 0F E0 0F A6 10 05 26 F0` | ceros |

Los 11 bytes de `blink` coinciden con los que informa el compilador.

## Sin confirmar

- Que `8A` sea la versión: coincide con el «v8.A» que muestra PE6.
- El reparto de los 768 bytes entre programa, datos y configuración.
- Si un programa mayor envía más bloques (la memoria de programa es de 2048 bytes).
- La secuencia de **Check Firmware** por separado.
- Los dos `00` iniciales del bloque.

## Capturas

`20m2-clear-memory.vcd` y `20m2-program-blink.vcd` (completas); `20m2-program-parcial.vcd` (cortada). Para decodificar: `python analyzer/decode.py <archivo>.vcd`.
