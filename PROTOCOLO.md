# Protocolo de descarga observado en un PICAXE 20M2 (firmware 8.A)

Medido el 2026-12-24 con PICAXE Editor 6 y el analizador de [analyzer/](analyzer/README.md). Serial a **4800 baudios, 8N1, invertido** (reposo en 0 V).

| Paso | Sentido | Bytes |
| --- | --- | --- |
| 1 | PC → PICAXE | Línea activa (*break*) alrededor de 1 s mientras busca el chip |
| 2 | PICAXE → PC | `F0` × 64, `A5`, `8A` |
| 3 | PC → PICAXE | `AA N` (sin eco), `N` de 0 a 4 |
| 4 | PC → PICAXE | 768 + 512·N bytes, uno cada ~16 ms; el PICAXE devuelve eco de cada uno |
| 5 | PC → PICAXE | `69` (sin eco) |

El eco empieza unas 2 ms después del inicio de cada byte, es decir, al terminar de recibir sus 8 bits.

## Comprobado en el PIC16F1829

`firmware/loader20m2.c` (`./build.ps1 -Target 20M2Loader`) reproduce la secuencia: en `16f1829-program-blink-205309.vcd` PE6 hace un borrado y una descarga de `blink`, y el chip responde con 66 bytes de saludo y 768 de eco en cada uno, sin errores de trama. Después guarda el programa en Flash y lo ejecuta. La ejecución se comprobó en el simulador de MPLAB; en el chip está por probar.

## Formato del programa

Obtenido comparando 38 descargas hechas con el compilador 3.4. El bloque de 768 bytes es un `00` seguido de palabras de 16 bits, con los 2 bits altos a cero y 14 útiles. La primera palabra es el número de bits del programa más 24. Las siguientes forman una sola secuencia de bits, el más significativo primero.

| Orden | Bits |
| --- | --- |
| `high` pin | `000001` + número |
| `low` pin | `000011` + número |
| `toggle` pin | `001001` + número + `000` |
| `pause` ms | `011111` + número |
| `goto` | `11001` + 14 bits: posición del destino en bits + 22 |
| fin | `011011` |

Número: `00`+1 bit, `01`+4 bits, `10`+8 bits o `11`+16 bits. Pines: `B.0`–`B.7` son 0–7 y `C.0`–`C.7` son 8–15. No se han estudiado las demás órdenes, las variables, los datos ni los programas de más de 768 bytes.

## Reparto de los bytes

Medido en el 20M2 original con programas de 5, 753, 1410 y 2028 bytes; los cuatro se reconstruyen byte a byte.

1. `N` bloques de 512 bytes, del último al primero (bytes 512·N a 512·N+511 de la imagen, …, 512 a 1023).
2. Los primeros 512 bytes de la imagen.
3. 256 bytes de datos EEPROM.

La imagen es un `00` seguido de las palabras de 16 bits, así que las palabras cruzan de un bloque al siguiente. El eco induce a veces un `FF` espurio en la línea del PC, unos 2,7 ms después de un byte; hay que descartarlo al decodificar capturas.

El cargador guarda hasta 2560 bytes de imagen en `0x1B00`–`0x1FFF`. Borra la primera fila al empezar y la escribe tras recibir el `69`, así que una descarga cortada deja el chip sin programa. Los datos EEPROM se reciben y se descartan.

## Sin confirmar

- Que `8A` sea la versión: coincide con el «v8.A» que muestra PE6.
- La secuencia de **Check Firmware** por separado.

## Capturas

`20m2-clear-memory.vcd` y `20m2-program-blink.vcd` (completas); `20m2-program-parcial.vcd` (cortada). Para decodificar: `python analyzer/decode.py <archivo>.vcd`.
