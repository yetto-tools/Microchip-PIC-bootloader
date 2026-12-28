# Pruebas

| Ruta | Contenido |
| --- | --- |
| `programas/*.bas` | Programas que se descargan al chip |
| `programas/*.esperado` | Líneas que deben salir por `sertxd`; las respondió un 20M2 original |
| `variantes.json` | Fragmentos de BASIC y el código de bits que genera el compilador |
| `capturas/` | Capturas del analizador de la primera fase (`.bin` original y `.vcd`) |
| `comparar.ps1` | Descarga a un chip real y compara la salida |
| `capturar.py` | Compila fragmentos, los captura con el analizador y los añade a `variantes.json` |
| `desensamblar.py` | Muestra las órdenes de un fragmento capturado |
| `fragmentos/` | Listas de fragmentos para `capturar.py` |
| `simular.py` | Ejecuta el intérprete en el simulador de MPLAB, sin hardware |
| `ORDENES.md` | Todas las órdenes del 20M2 y su estado; lo genera `ordenes.py` |

## Con un chip real

Montaje: USB-TTL + 74HC04 en el adaptador de programación (ver `analyzer/diagrama-cableado.html`). Cierra cualquier terminal que use el puerto.

```
./pruebas/comparar.ps1 -Port COM7                    # eeprom, ram y sertxd_calculos
./pruebas/comparar.ps1 -Port COM7 -Programa if_then  # descarga y se mira el LED
```

Sirve igual para el 20M2 original y para el PIC16F1829: así se compara.

| Programa | Qué analiza | Qué se debe ver |
| --- | --- | --- |
| `sertxd_calculos` | Aritmética de 16 bits, desbordes, orden de evaluación | `12345 7 7 8571 100 251 65531` cada segundo |
| `eeprom` | `eeprom`, `read`, `write`, `word` | Primera línea con `0` en la dirección 50; después `123` |
| `ram` | `peek`, `poke`, `bptr`, vuelta en 512, `b0` = dirección 0 | Una línea de 15 valores |
| `listas_select` | `lookup`, `lookdown`, `select case`, índices fuera de la lista | Dos líneas, iguales al `.esperado` |
| `random` | Secuencia de `random` en palabra y byte | Cuatro líneas, iguales al `.esperado` |
| `saltos` | `on…goto`, `on…gosub`, `branch`, `exit` | `abcx A.B.. PQ- 123 4 5 nnmnnmnnm` |
| `control` | `//`, `inc`, `dec`, comparaciones, `and`/`or`, `for` con `step`, `do…loop`, `end` | Cuatro líneas, iguales al `.esperado`; nunca `MAL` |
| `operaciones` | `and`, `or`, `xor`, `nand`, `nor`, `xnor`, `andnot`, `ornot`, `**`, `max`, `min`, `swap` | Tres líneas, iguales al `.esperado` |
| `table` | `table`, `readtable`, `tablecopy` | Dos líneas, iguales al `.esperado` |
| `table_conserva`, `table_parcial` | Que la tabla se conserve. Ejecutar **después** de `table` | Una línea, igual al `.esperado` |
| `entradas` | Lectura de `pinC.6` | Con un pulsador a 0 V ([montaje](diagramas/entradas-pulsador.svg)): `B.2` pulsado, `B.3` suelto y `pulsado n` por serie |
| `analogicas` | `readadc`, `readadc10`, `pwmout`, `pwmduty` | Con el [montaje](diagramas/analogicas.svg): el LED sigue al potenciómetro y salen lecturas cada 0,5 s |
| `analogicas_fluido` | Lo mismo sin pausa | El brillo cambia de forma continua |
| Medida del PWM | Frecuencia y ciclo en `B.1` | Con el analizador en la pata 17 ([montaje](diagramas/medir-pwm.svg)): mismo periodo y ciclo que el 20M2 |
| `calculo` | `reset`, variables de bit, `-x`, `not`, `bcdtoascii`, `bintoascii`, `time` | Seis líneas, iguales al `.esperado` |
| `tareas_orden` | Reparto entre dos tareas | `0a12b345cdef` |
| `tareas_control` | `suspend`, `resume`, `restart`, `task`, `end`, `gosub` en tareas | La primera línea, igual al `.esperado` |
| `blink` | `toggle`, `pause`, `goto` | `B.2` y `B.3` alternan cada medio segundo |
| `gosub` | `gosub`, `return`, `wait` | `B.2` y `B.3` alternan |
| `for_next` | `for` subiendo y bajando | `sube 1`–`6`, `baja 10`–`1` y `fin 7 0`, iguales al `.esperado`; `B.2` 3 destellos, `B.3` 5 |
| `frecuencias` | `setfreq` con `pause` y `time` | `m4 4`, `m8 2`, `m16 4`, `m32 8`, iguales al `.esperado` |
| `velocidades` | `setfreq` con `sertxd` | `velocidad mX` a 4800, 9600, 19200 y 38400 baudios; escuchar a cada una |
| `borrado` | Borrar la memoria desde PE6 | `B.1`, `B.2` y `B.3` encendidos; al borrar se apagan |
| `directivas` | `#define`, `#macro`, `#include`, `#ifdef` (compilar desde PE6) | `inicio`, `destello 1`, `destello 2`, `incluido`, `def ok` |
| `if_then` | `if`, `else`, `for` | `then 1` a `else 6` y `fin`, iguales al `.esperado`; `B.2` 3 destellos, `B.3` 3 |
| `grande_1968_bytes` | Programa casi lleno | Alterna solo si llegó entero (el parpadeo está al final) |

## Sin chip

```
python pruebas/simular.py
```

Necesita MPLAB X 5.50 y XC8 4.00 (`MPLABX_DIR`, `XC8_DIR` si están en otra ruta). Compila `firmware/picaxe_run.h` con los programas de `variantes.json` que tienen `espera` y comprueba cambios de pines, variables y salida serie. No prueba la descarga, la Flash, la EEPROM real ni los tiempos.

## `variantes.json`

Cada entrada es un fragmento compilado con el compilador oficial y capturado con el analizador:

| Campo | Significado |
| --- | --- |
| `fuente` | BASIC compilado |
| `bits` | Longitud del programa |
| `palabras` | Primera palabra = bits + 24; el resto, el flujo de 14 bits por palabra |
| `espera` | Opcional: `pulsos` de pines, `vars` (byte → valor) y `serie` |
| `comparado_con_20m2` | `true` si ese resultado salió también de un 20M2 original |

Las entradas sin `espera` son evidencia del formato. En las demás con `comparado_con_20m2: false`, el resultado esperado es **nuestra lectura de las reglas de PICAXE**, no una medición.

## Añadir una prueba

1. Escribe el `.bas` en `programas/` y haz que informe con `sertxd`. Empieza con `pause 3000` para no perder la primera línea.
2. Ejecútalo en un **20M2 original** y guarda su respuesta como `.esperado`.
3. Repítelo en el PIC16F1829 con `comparar.ps1`.
4. Anota el resultado en `ESTADO.md`.

## Velocidad

`./pruebas/medir.ps1 -Port COM7 -Programa velocidad -Letras ABCDEF` (y `velocidad_tareas` con `ABCD`). Medido el 25/12/2026, en segundos:

| Bloque | 20M2 original | PIC16F1829 |
|---|---|---|
| 10 000 ciclos vacíos | 16,7 | 13,8 |
| 3 000 cálculos | 11,2 | 9,3 |
| 3 000 `toggle` | 6,5 | 5,7 |
| 3 000 `if` + `gosub` | 18,8 | 11,5 |
| `pause 5000` | 5,0 | 5,0 |
| 10 000 ciclos vacíos, con 2 tareas | 8,0 | 9,7 |
| 3 000 cálculos, con 2 tareas | 5,1 | 6,6 |

Con tareas el cargador sube a 32 MHz; ahí `pwmout` saldría al doble de frecuencia (sin comparar con el original).

`python pruebas/ciclos.py f5 t1` cuenta en el simulador los ciclos que gasta el intérprete por orden.
