# Protocolo de descarga observado en un PICAXE 20M2 (firmware 8.A)

Medido el 2026-12-24 con PICAXE Editor 6 y el analizador de [analyzer/](analyzer/README.md). Serial a **4800 baudios, 8N1, invertido** (reposo en 0 V).

| Paso | Sentido | Bytes |
| --- | --- | --- |
| 1 | PC → PICAXE | Línea activa (*break*) alrededor de 1 s mientras busca el chip |
| 2 | PICAXE → PC | `F0` × 64, `A5`, `8A` |
| 3 | PC → PICAXE | `AA N` (sin eco), `N` de 0 a 6 |
| 4 | PC → PICAXE | 768 + 512·N bytes, uno cada ~16 ms; el PICAXE devuelve eco de cada uno |
| 5 | PC → PICAXE | `69` (sin eco) |

El eco empieza unas 2 ms después del inicio de cada byte, es decir, al terminar de recibir sus 8 bits.

## Comprobado en el PIC16F1829

`firmware/loader20m2.c` (`./build.ps1 -Target 20M2Loader`) reproduce la secuencia: en `pruebas/capturas/16f1829-program-blink-205309.vcd` PE6 hace un borrado y una descarga de `blink`, y el chip responde con 66 bytes de saludo y 768 de eco en cada uno, sin errores de trama. Después guarda el programa en Flash y lo ejecuta. Qué está comprobado y qué falta: `ESTADO.md`.

## Formato del programa

Obtenido comparando 38 descargas hechas con el compilador 3.4. El bloque de 768 bytes es un `00` seguido de palabras de 16 bits, con los 2 bits altos a cero y 14 útiles. La primera palabra es el número de bits del programa más 24. Las siguientes forman una sola secuencia de bits, el más significativo primero.

| Orden | Bits |
| --- | --- |
| `high` pin | `000001` + número |
| `low` pin | `000011` + número |
| `toggle` pin | `001001` + número + `000` |
| `pause` ms | `011111` + número |
| `goto` | `11001` + 14 bits: posición del destino en bits + 22 |
| `gosub` | `01110` + número de llamada (8 bits) + destino (14 bits, como `goto`) |
| `return` | `11011`; vuelve según la tabla de retornos |
| `on…goto`, `branch` | `11010` + `0000` + clave (operando) + primer destino (14 bits) + por cada otro `1` + destino + `0` |
| `end`, y final del programa | `011011` + `11` |
| `let v = x` | `01010` + operando + variable |
| `let` con operaciones, `inc`, `dec` | `10101` + operando + variable + operación (4 bits) + «sigue» (1 bit); si sigue, otro operando y otra operación |
| `next` | `10111` + paso + variable + sentido (1 sube, 0 baja) + mayor + menor + destino |
| `if` | `11000` + términos (operando derecho + variable izquierda + 5 bits) + destino |
| `sertxd` | `10011` + `10001101000011` + por cada valor `1` + operando + `#` (1 = número en texto) + `0` |
| `read` | `01011` + dirección (operando) + variable + `0` |
| `write` | `01100` + dirección (operando) + valor (operando) + `0` |
| `peek` | como `read`, pero termina en `10` |
| `poke` | como `write`, pero termina en `10` |
| `lookup`, `lookdown` | `11010` + `0001` o `0010` + clave (operando) + variable + primer valor (operando) + por cada otro `1` + operando + `0` |
| `random` | `10000` + variable |
| `reset` | `01101` + `110`; `end` es `01101` + `111` |
| `disconnect`, `reconnect` | `01101` + `000` y `001` (8 bits) |
| `disabletime`, `enabletime` | `11111` + `11000011000` + `11000` o `11001` |
| `-x` | operación `0000`: cambia el signo del operando |
| `stop` | `goto` a sí mismo |
| `readadc`, `readadc10` | `00111` + pata (operando) + `0` (8 bits) o `1` (10 bits) + variable |
| `pwmout` | `10110` + pata + periodo + ciclo (operandos) + `0` + valor de `T2CON` (operando: 4, 5, 7 = ×1, ×4, ×64; 0 apaga) |
| `pwmduty` | secuencia `11111` que escribe registros del 20M2; ver debajo |
| `readtable` | `11010` + `1110` + dirección (operando) + `1` + variable |
| `tablecopy` | `11111` + `11001110101` + inicio (operando) + cantidad (operando) |

Otras operaciones de `let` (código de 4 bits): `0101` `**`, `1000` `andnot`, `1001` `and`, `1010` `ornot`, `1011` `or`, `1100` `xnor`, `1101` `xor`, `1110` `min`, `1111` `max`. `nand` y `nor` se compilan como `and` u `or` seguido de `xor 65535`. El compilador del 20M2 rechaza `*/`.

`swap` no tiene orden propia: marca la dirección 36 con una escritura de marca `11`, pasa los valores por la variable temporal `0x71` y vuelve a marcar 36. El cargador ignora la marca y no toca esa RAM.

`lookup` toma el valor número «clave», desde 0; `lookdown` devuelve el número del **último** valor igual a la clave. Si no hay, la variable no cambia. `random` desplaza la variable a la izquierda y mete la paridad de sus bits 1, 2, 4 y 15; el 0 cuenta como 1. `select case` se compila como `if` y `goto`.

En `if`, los 5 bits son 2 de unión (`00` último término, `10` `and`, `11` `or`) y 3 de comparación (`001` <, `010` >, `011` <>, `100` =, `101` <=, `110` >=). Los términos se agrupan por la derecha (`a and b or c` = `a and (b or c)`; medido en el original con 3 términos). Salta si se cumple; los bloques `then`/`else`/`endif` se compilan con la condición negada y `goto`, y `do…loop` con `if` y `goto`. Un pin de entrada es una variable de tipo `00` (`pinC.6` = `0001110`).

Variables especiales: `bit0`–`bit31` son de tipo `01` (número = índice + 16 × banco) y `time` es `0111111`. `bcdtoascii` y `bintoascii` se compilan como divisiones y restos; `not x`, como `xor 65535`. El 20M2 no admite `dig`, `<<`, `>>`, `rev`, `sqr`, `sin`, `setbit`, `push` ni `pop`.

Un **operando** es `1` + constante o `0` + variable. Una **variable** son 7 bits: 1 de banco (`b14` a `b27`), 2 de tipo (`10` byte, `11` palabra) y 4 con el índice dentro del banco más 2. Operaciones: `0001` =, `0010` -, `0011` +, `0100` *, `0110` //, `0111` /. `for` es un `let` del inicio; `next` cierra el ciclo.

La RAM son 512 bytes y los 28 primeros son `b0`–`b27`. Las direcciones y `bptr` dan la vuelta en 512. Códigos especiales de variable: `bptr` `1110111`, `@bptr` `1111001`, `@bptrinc` `1111011`, `@bptrdec` `1111101`.

`wait n` se compila como `pause` n×1000. La tabla de retornos empieza 16 bits después del final del programa; la entrada `n` (desde 1) ocupa 14 bits y vale la posición de retorno + 22. `gosub #n` vuelve ahí, no a la orden siguiente: `on…gosub` es un `goto` a un `on…goto` que salta a una tabla de `gosub` con el mismo número. El cargador anida hasta 8. `exit` es un `goto`.

Número: `00`+1 bit, `01`+4 bits, `10`+8 bits o `11`+16 bits. Pines: `B.0`–`B.7` son 0–7 y `C.0`–`C.7` son 8–15. `read` y `write` con `word` o con varias variables llegan como órdenes sueltas. No se han estudiado las demás órdenes.

## Reparto de los bytes

Medido en el 20M2 original con programas de 5, 753, 1410 y 2028 bytes; los cuatro se reconstruyen byte a byte.

1. `N` bloques de 512 bytes, del último al primero (bytes 512·N a 512·N+511 de la imagen, …, 512 a 1023).
2. Los primeros 512 bytes de la imagen.
3. 256 bytes de datos EEPROM.

La imagen es un `00` seguido de las palabras de 16 bits, así que las palabras cruzan de un bloque al siguiente. El eco induce a veces un `FF` espurio en la línea del PC, unos 2,7 ms después de un byte; hay que descartarlo al decodificar capturas.

### Tareas en paralelo

El primer byte de la imagen (`00` sin tareas) lleva un bit por cada `startN:`. El código de todas va seguido; la entrada `n` (1 a 7) de la tabla de retornos es el comienzo de la tarea `n`, y los retornos de `gosub` pasan a la entrada número + 7. `suspend`, `resume` y `restart` son `00100` + tarea (operando) + `111`, `110` o `101` (`toggle` termina en `000`). `task` es la variable `0110001`.

Medido en el original: ejecuta una orden de cada tarea por turnos; `end` en cualquiera detiene todo; `pause` sigue contando en una tarea suspendida y, con varias tareas, va a saltos de unos 20 ms. El cargador guarda el mapa de tareas en la fila `0x18E0`.

### `pwmduty`

El compilador lo convierte en una secuencia fija de accesos a registros, entre dos marcas en la dirección 36. Solo cambian 11 bits tras el primer `11111`, que identifican la pata (`0x6D3` = `B.1`, `0x6DA` = `C.2`, `0x6BA` = `C.3`, `0x6B3` = `C.5`), y el ciclo, que aparece dos veces como operando. El cargador reconoce la secuencia; no emula los registros.

### Datos `table`

Los 512 bytes viajan en las páginas 5 (direcciones 0–255) y 6 (256–511) de la imagen, un byte por palabra: la dirección `a` de una página está en su byte `2a`. El PC solo envía hasta la última página que usa, así que un programa sin `table` deja la tabla como estaba; dentro de una página enviada, lo no declarado vale 0. `readtable` más allá de 511 da la vuelta; `tablecopy` se corta en 511 y copia cada byte a la misma dirección de RAM.

El cargador guarda hasta 3584 bytes de imagen en `0x1900`–`0x1FFF`, más la fila del mapa de tareas. Borra la primera fila al empezar y la escribe tras recibir el `69`, así que una descarga cortada deja el chip sin programa. Los 256 bytes de datos (la orden `eeprom` del programa) se graban en la EEPROM del PIC, byte `i` en la dirección `i`.

`setint` es `11100` + entrada (operando) + máscara (operando) + 1 bit (`1` = `not`); `or` lo convierte el compilador en `not` con la entrada invertida y `off` es máscara 0. La dirección de `interrupt:` son los 16 bits que siguen al programa: `11` y la posición + 22.

`hsersetup`, `hserin` y `hserout` son `11010` con clase `1010`, `1011` y `1100`. `hsersetup`: divisor (operando, el de 4 MHz o el de la frecuencia del programa; `0` = `off`), `1`, modo (operando; bit 1 invierte la salida). `hserin`: el código de la variable, sin marca de operando; lee un byte. `hserout`: `break` (operando) y, por dato, valor (operando), bit `#` y bit «hay más».

`readadc` con canal 29, 30 o 31 es el sensor de temperatura, `readdac` y `calibadc`. `fvrsetup`, `dacsetup`, `daclevel` y `calibfreq` son escrituras de registro: `11111`, `11` bits (`0x600` + banco·32 + posición), `1` y el operando; con `0` y una variable, lectura. `adcsetup` es `let` sobre la variable `0x7F`.

`tune` es el código `00011`: pata, velocidad, un operando siempre `0` y, por nota, valor (operando) y bit «hay más». Nota: bits 7-6 duración (negra, corchea, redonda, blanca), 5-4 octava (central, aguda, grave, aguda), 3-0 nota (`12`-`15` silencio). La negra dura velocidad × 65,8 ms y detrás de cada nota hay 1/8 de silencio. `play` es un `tune`.

`serrxd` es un `serin` con pata `13` y modo `0x87`: el bit 7 indica la entrada de descarga. `calibfreq` escribe `OSCTUNE` y añade `pause 2`.

## Sin confirmar

- Que `8A` sea la versión: coincide con el «v8.A» que muestra PE6.
- La secuencia de **Check Firmware** por separado.

## Capturas

`20m2-clear-memory.vcd` y `20m2-program-blink.vcd` (completas); en `pruebas/capturas/`. Para decodificar: `python analyzer/decode.py <archivo>.vcd`.
