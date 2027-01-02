# Estado: PIC16F1829 como PICAXE 20M2

**Hito 1 (25-12-2026): PICAXE Editor 6 programa el PIC16F1829 como un 20M2, con la misma memoria de programa, EEPROM y RAM que el original y un primer conjunto de órdenes.** Etiqueta git `hito-1-memoria-20m2`.

Niveles de comprobación usados abajo:

| Marca | Significa |
| --- | --- |
| **Original** | El chip dio la misma salida serie que un 20M2 original |
| **Chip** | Probado en el PIC16F1829, sin comparar con el original |
| **Simulador** | Solo en el simulador de MPLAB (`pruebas/simular.py`) |
| **Sin probar** | El código existe y nada lo ha ejercitado |

## Para continuar (ensamblador, rama `feat/asm`)

**`serrxd`** (31-12-2026): es un `serin` en `C.5` con el bit 7 del modo puesto y lee la entrada de descarga. Pasa en el emulador. **En el PIC** (02-01-2027): `python pruebas/probar_serrxd.py pic-asm` recibe bien `0x5A`, `0x55` y `0xC8`; el 20M2 original da la misma respuesta (`serrxd.bas`, mismo día). `calibfreq` negativo (el compilador lo calcula), `enabletime`/`disabletime` y `^` no necesitaban cambios.

**`tune` y `play`** (`firmware/asm/tune.inc`): el compilador convierte `play` en un `tune` con las notas dentro del programa, así que el cargador no guarda melodías. Referencia del 20M2 en `pruebas/programas/tune.20m2.txt` y `tune2.20m2.txt`. **Medido en el PIC** (31-12-2026): las 22 notas y los silencios coinciden con el 20M2, con menos de 5 µs de diferencia en el semiperiodo y menos de 7 ms en las duraciones.

**Grupo analógico** (31-12-2026, `firmware/asm/analog.inc`): `calibadc`, `calibadc10`, `readdac`, `fvrsetup`, `dacsetup`, `daclevel`, `adcsetup` y `calibfreq` positivo. Referencia en `pruebas/programas/analog.20m2.txt`. **En el PIC** (31-12-2026) los valores salen iguales al 20M2 (±2 de conversión) y `adcsetup` apaga las mismas patas. La única diferencia, que `readadc` devolvía la pata a digital, está corregida y probada en el PIC. Con ese firmware, batería completa 20 de 20. Faltan `readinternaltemp` (conversión aparte del compilador, clase `1101`) y `calibfreq` negativo (compila distinto, sin analizar). Se corrigió un fallo de `readadc`: elegía el canal con el banco equivocado y en el chip habría leído uno al azar; `pruebas/bancos.py` lo vigila al compilar.

**Plan anterior:** — `readinternaltemp`, `calibadc`, `calibadc10`, `fvrsetup`, `adcsetup`, `dacsetup`, `daclevel`, `readdac`. No necesita componentes y de paso prueba el ADC en el chip.

Órdenes que el 20M2 admite (comprobado con `picaxe20m2.exe -s`) y el cargador aún no tiene:

| Grupo | Órdenes | Para probarlo |
| --- | --- | --- |
| Analógico | `readinternaltemp` | nada |
| Depuración | `debug` | nada |
| Potencia y lógica | `hpwm`, `srlatch`, `calibfreq`, `touch`, `touch16` | analizador |
| Infrarrojos | `irin`, `irout`, `infraout` | LED y receptor IR |
| Sensores y bus | `readtemp`, `readtemp12`, `readowsn`, `hi2c…`, `i2cslave` | DS18B20 y memoria I²C |
| Teclado | `kbin`, `kbled` | teclado PS/2 |

El 20M2 no tiene `settimer`, `shiftin`, `shiftout`, `owin`, `owout`, `uniin`, `pwm` ni SPI por hardware.

Sin probar en el chip con el cargador en ensamblador: PWM, `serin` a 4800, `pullup`, `disablebod`/`enablebod`. La página 1 del código está casi llena: lo nuevo va en `code2` (página 2).

## Alcanzado

### Descarga y memoria

| Qué | Comprobación | Evidencia |
| --- | --- | --- |
| PE6 identifica el chip como `PICAXE-20M2 v8.A` | Chip | salida del compilador |
| Programa de hasta 2048 bytes | Chip (1968 bytes, LED) | `pruebas/programas/grande_1968_bytes.bas` |
| El programa sigue tras quitar la alimentación | Chip | observado |
| RAM del cargador: 803 de 1024 bytes; 512 son del programa, como en el 20M2 | Chip (batería completa y 1968 bytes) | las filas de descarga ocupan la RAM del programa |
| EEPROM de 256 bytes (`eeprom`, `read`, `write`) | **Original** | `pruebas/programas/eeprom.bas` |
| RAM de 512 bytes (`peek`, `poke`, `bptr`) | **Original** | `pruebas/programas/ram.bas` |

### Órdenes

| Órdenes | Comprobación |
| --- | --- |
| `high`, `low`, `toggle`, leídos con `pinX.n` en `B.1`–`B.5`, `B.7`, `C.1`–`C.5` y `C.7` | **Original** (`basicas.bas`, con las patas sin nada conectado) |
| `pause`, `wait`: 1 y 5 s | **Original** (`basicas_tiempo.bas` con `medir.ps1`; diferencia máxima 0,02 s) |
| `goto`, `gosub`, `return`, `stop` | **Original** (`basicas.bas`) |
| Variables, `let` con `+ - * /` | **Original** (`sertxd_calculos.bas`) |
| `//`, `inc`, `dec` | **Original** (`control.bas`) |
| `for…next`, ascendente y descendente, `step` distinto de 1 y desbordes | **Original** (`for_next.bas`, `control.bas`) |
| `if…then…else` | **Original** (`if_then.bas`) |
| Todas las comparaciones, `and`/`or`, `do…loop` | **Original** (`control.bas`). `and`/`or` se agrupan por la derecha: `a and b or c` = `a and (b or c)`; medido con 3 términos |
| `sertxd` | **Original** |
| Tareas en paralelo (`start0:`…), `suspend`, `resume`, `restart`, `task` | **Original** (`tareas_orden.bas`, `tareas_control.bas`) con 2 y 3 tareas; con más, sin probar |
| `bit0`–`bit31`, `-x`, `not x`, `bcdtoascii`, `bintoascii`, `time`, `disabletime`, `enabletime`, `reset` | **Original** (`calculo.bas`) |
| `&`, `\|`, `^` | Se compilan igual que `and`, `or`, `xor` |
| Entradas TTL, como el 20M2 (este PIC arranca en Schmitt) | **Chip**: las pruebas en serie siguen pasando; el pulsador, sin repetir |
| `readadc`, `readadc10`: recorrido de 3 a 1023 con potenciómetro en `B.6` | **Original** (`analogicas.bas`); las demás patas, sin probar |
| `pwmout`, `pwmduty`: brillo de un LED en `B.1` | **Original**: periodo 255 y ciclo 235 dan 254,8 µs y 58,8 µs (original 255,2 y 59,2 µs) |
| `pwmout` en `C.2`, `C.3` y `C.5` | **Original** (`pwm_c.bas`, osciloscopio DSO3D12): los dos chips dan 3,90 kHz y 19,6 %, 48,9 % y 78,2 % en alto (la fórmula da 19,5, 48,8 y 78,1 %) |
| `pwmout pwmdiv4` y `pwmdiv16` en `B.1`, `C.2`, `C.3` y `C.5` | **Original** (`pwm_div4.bas`, `pwm_div16.bas`, DSO3D12): los dos chips dan 975–976 Hz y 244 Hz, con el mismo ciclo (diferencia máxima 0,1 %) |
| `table` (512 bytes), `readtable`, `tablecopy`; la tabla se conserva si el programa no la cambia | **Original** (`table*.bas`) |
| `and`, `or`, `xor`, `nand`, `nor`, `xnor`, `andnot`, `ornot`, `**`, `max`, `min`, `swap` | **Original** (`operaciones.bas`) |
| `on…goto`, `on…gosub`, `branch`, `exit` | **Original** (`saltos.bas`) |
| `lookup`, `lookdown`, `select case` | **Original** (`listas_select.bas`) |
| `random`, en variables de byte y de palabra | **Original** (`random.bas`) |
| `end` | **Original** (`control.bas`) |
| `setfreq m4`, `m8`, `m16`, `m32`: `pause`, `time` y `sertxd` a 4800, 9600, 19200 y 38400 baudios | **Original** (`frecuencias.bas`, `velocidades.bas`). `mdefault`, solo en simulador. En `m16` y `m32` este PIC no ejecuta las órdenes más rápido que en `m8` y el PWM queda como en `m8`; la velocidad de ejecución y el PWM no se midieron |
| `#define`, `#macro`, `#include`, `#ifdef` desde PICAXE Editor 6 | **Chip**: las expande el editor; `picaxe20m2.exe` solo no admite `#define` con valor, `#macro` ni `#include` |
| Borrar desde PE6 apaga los LED | **Chip** |
| Leer la entrada `pinC.6`, con pulsador | **Original** (`entradas.bas`) |
| Leer otras entradas (`pinB.n`, resto de `pinC.n`) | **Sin probar** con una señal real |

### Herramientas

- Cargador: `firmware/loader20m2.c`; intérprete: `firmware/picaxe_run.h`.
- Analizador de dos canales con un PIC18F2550: `analyzer/`.
- Formato descifrado: `PROTOCOLO.md`.
- Pruebas repetibles: `pruebas/`.

## Pendiente

### Intérprete en ensamblador (rama `feat/asm`)

Portado todo `picaxe_run.h` a `firmware/asm/` (`core.S`, `ordenes.inc`; `sim.inc` son los dobles del simulador). `python pruebas/simular_asm.py`: **130 programas, 0 fallos**. **No probado en el chip** y sin medir velocidad. Ocupa unas 1800 palabras; el mismo intérprete en C (`-Os`), unas 3070. Una comparación anterior («unas 2500 palabras» para solo el núcleo) estaba mal: se leyeron en hexadecimal tamaños que el mapa da en decimal; el núcleo en C eran 1179.

Capa de hardware y descarga en `hw.inc`; `python firmware/asm/build.py` genera `build/asm20m2.hex`: **2849 palabras** (1863 + 986), frente a 4950 en C. `python pruebas/emu_asm.py` emula el chip y hace de PE6: `v10`, `q1`, `k_control` y `c_cmp` descargan, se graban y envían por `sertxd` lo esperado. **Sin probar:** descarga de más de una página, `serin`, `serout`, patas, ADC, PWM y todo en el chip real.

**En el chip (30-12-2026):** `comparar.ps1` da 16 de 19 iguales y `sertxd_calculos` igual al repetirlo. `frecuencias` se quedaba sin respuesta al pasar a `m16` (el contador de `time` se comparaba con «igual», no con «mayor o igual»): corregido, **falta grabarlo**. `basicas` difiere en `C.1`, que estaba cableada a la prueba de `serin`. Velocidad, medida con `medir.ps1`:

| `velocidad.bas` | ciclo vacío 10000 | cálculo 3000 | `toggle` 3000 | `if`+`gosub` 3000 | `pause 5000` |
| --- | --- | --- | --- | --- | --- |
| PIC, asm | 4,48 s | 3,34 s | 2,04 s | 6,05 s | 5,00 s |
| 20M2 original | 16,71 s | 11,22 s | 6,50 s | 18,84 s | 5,00 s |

El PIC va **3 a 3,7 veces más rápido** que el original (con dos tareas, unas 2 veces: ciclo 4,07 contra 8,00 s y cálculo 2,86 contra 5,08 s). Para el 1:1 no hace falta optimizar velocidad sino espacio; igualar la velocidad del original queda por decidir.

Con el `.hex` corregido, `frecuencias` y `basicas` salen iguales: **los 19 programas coinciden con el original**. `grande_1968_bytes.bas` se descarga sin errores (LED por confirmar). Sin probar en el chip: `serin`, `serout`, ADC y PWM.

**Dos slots, `run` y una `table` por slot** (30-12-2026): protocolo medido en el original (`docs/mapa-asm.md`, `pruebas/capturas/slots.json`). `python pruebas/emu_asm.py slots` reproduce las dos descargas capturadas y da la misma salida que el 20M2; la batería del simulador sigue en 130 de 130. **En el PIC:** `slots_datos_0/1.bas` dan la misma salida que el original y la batería da 18 de 19 (`sertxd_calculos` contado al releerlo). `basicas` difiere solo en `C.1`, con lecturas que cambian entre pasadas (`1000`, `0000`): parece cable en esa pata, como la vez anterior, que sin él salió igual. El firmware ocupa 3030 palabras de 5152.

**`serin` y `serout` en el PIC** (`python pruebas/probar_serin_2400.py pic-asm`, 2400 baudios): 12 de 12 correctos, como el original (la versión en C dio 11 de 12). Falta 4800, ADC y PWM.

Con el montaje de `serie-2-cables.svg`, `C.1` queda unida al punto A y `basicas` no puede usarla como salida: poner 1k en serie entre la pata 9 y el punto A.

**`input`, `output`, `reverse`, `pinsB/C` y `dirsB/C`** (solo ensamblador): referencia del 20M2 en `pruebas/programas/pines.esperado`. **En el PIC** (30-12-2026) coincide por completo. La primera referencia del 20M2 daba 0 en dos lecturas de `B.1` (tras `high`, `input`, `output`, y tras `let pinsB = %00100010`), dos veces seguidas; el mismo día en que se revisó, el 20M2 dio 1 diez veces, con y sin la sonda del analizador en la pata, igual que el PIC. No se sabe qué cambió entre ambas mediciones; `pines.esperado` lleva el valor reproducible. El resto de la batería no tiene regresiones (`C.1` sigue unida al punto A). `pullup` queda pendiente (el compilador la convierte en escrituras a registros).

**`pulsout`, `pauseus`, `pulsin`, `count`, `button`, `sound` y `pullup`** (solo ensamblador, en `firmware/asm/pulsos.inc`): pasan `pruebas/emu_pulsos.py` en el emulador. Referencias del 20M2 en `pruebas/programas/boton.20m2.txt` y `pulsos_entrada.20m2.txt`; las salidas se miden con `pruebas/medir_pulsos.py pulsos_salida`. **En el PIC** (30-12-2026): `button` idéntica en los seis casos; `pulsin` y `count` iguales; `pulsout` sale unos 12-23 µs más corto que en el original; `pauseus` menos (el intérprete tarda ~1,1 ms menos entre órdenes); tonos de `sound` a menos del 1 % salvo la nota 127 (63 frente a 70 µs); batería sin regresiones. `pullup` sin medir en el chip.

**`nap`, `sleep`, `disablebod` y `enablebod`** (solo ensamblador): medidos en el 20M2 con `pruebas/programas/sueno.bas` (`nap n` = 16 ms × 2ⁿ, `sleep n` = n × 2,03 s) y hechos con el watchdog; `sleep 0` duerme para siempre (sin medir). Cambian la configuración (`WDTE`, `BOREN`). En el PIC duran un 8 % más que en el 20M2 (ver `servo`, más abajo).

**`servo` y `servopos`** (solo ensamblador, `firmware/asm/servo.inc`): medido en el 20M2 (valor × 10 µs cada 20,05 ms; `high` y `low` lo detienen; con `setfreq` el original cambia la señal y aquí no). Hecho con la interrupción del Timer0; pasa en el emulador. En el 20M2, acabar un programa con servos en marcha puede bloquear la siguiente descarga. **En el PIC** (30-12-2026): anchos y periodo iguales a los del 20M2 (750/1499/2251/101/2559 µs cada 20,08 ms) y `low` lo detiene; `nap` y `sleep` duran un 8 % más (el watchdog no está calibrado), medidos con `pruebas/programas/sueno_serie.bas`; batería sin regresiones. La primera descarga tras grabar el PIC se cortó una vez y no se repitió.

**`inc`, `dec`, `swap`, `not`, `bit0`–`bit31`, `bintoascii` y `bcdtoascii`** no necesitan órdenes propias (se compilan como `let`): `pruebas/programas/varios.bas` sale bien en el PIC (30-12-2026). El esperado está calculado a mano, no medido en el 20M2.

**`setint`** (solo ensamblador, `firmware/asm/setint.inc`): medido en el 20M2 con `pruebas/programas/setint.bas` (`setint.20m2.txt`): se mira entre órdenes y en las pausas, que se cortan; se desarma al entrar; no se anida. Pasa en el emulador. **En el PIC** (30-12-2026): misma secuencia que el 20M2; batería sin regresiones. `C.1` sale de `basicas`: está unida al punto A y la pelea con el adaptador del PC la hacía fallar.

**`hsersetup`, `hserout` y `hserin`** (solo ensamblador, `firmware/asm/hserial.inc`): con la UART del chip (`C.0` y `B.6`). Referencia del 20M2 en bucle en `pruebas/programas/hserial.20m2.txt`. Pasa en el emulador. Con `setfreq` posterior el original cambia los baudios y aquí no. **En el PIC** (30-12-2026): las diez líneas iguales a las del 20M2. Con ese mismo firmware, la batería completa sale igual: 20 de 20.

Es en buena parte una traducción del C. Pendiente de rediseñar para que ocupe menos.

### El 20M2 tiene dos programas internos

Medido el 29-12-2026 en el 20M2 original (`pruebas/programas/slots_0.bas` y `slots_1.bas`): dos programas de 1996 bytes, grabados con `#slot 0` y `#slot 1`, corren completos y se llaman con `run`. Son **4096 bytes de programa**. El cargador en C guarda uno solo; el de ensamblador, los dos.

### Por comprobar (no requiere programar nada)

- [ ] Fallo aislado de verificación al descargar: `Verification error ... at byte 170`, una vez, y `at byte 456` en la primera de 20 descargas de un programa vacío. Sin causa conocida.
- [ ] Tiempo de arranque: comparar el 20M2 original con el PIC16F1829, desde que se alimenta (o tras `reset`) hasta que se ejecuta la primera orden. Medirlo con el analizador o el osciloscopio.
- [ ] Entradas digitales distintas de `C.6` con una señal real.
- [ ] Velocidad: el programa de cálculos tarda 1125 ms por vuelta y el original 1100 ms (medido con `COM7`, no con el analizador).

### `serin` y `serout` (rama `feat/serin-serout`, a medias)

Implementadas y con el simulador en 129 de 129; **sin probar en ningún chip**. Por hacer:

Referencia del 20M2 original (29-12-2026), montaje `pruebas/diagramas/serie-2-cables.svg`:

- `serout C.2,N4800_4`: salen `hola` y los valores recibidos, byte crudo y `#w1`.
- `serin C.1,N2400_4` (`probar_serin_2400.py`): 12 de 12 correctos en el 20M2, también con bytes seguidos (`A123` → 49 50 51, `B45` → 45, `Bx12y` → 12).
- `serin C.1,N4800_4`: las medidas anteriores salieron de una prueba defectuosa; hay que repetirlas con la respuesta por `serout`.
- PIC16F1829: perdía los bytes seguidos. Con los destinos leídos antes de recibir, 11 de 12 correctos (una pasada de `A123` dio 49 50 230). Falta medir la frecuencia del fallo y probar 4800.

Por hacer:

- [x] `disconnect` y `reconnect` (simulador y compilación; sin probar en chip). El cargador mira la línea de descarga 30 ms al alimentar, antes de ejecutar, para poder regrabar.
- [ ] Grabar el cargador nuevo en el PIC16F1829 con el PICkit y repetir las dos pruebas.

El 20M2 se bloquea si se graba mientras envía por serie (`Verification error ... at byte 0`): se sale con **Clear Hardware Memory** desde PE6 quitando y dando alimentación. El cargador usa el 93,6 % de la RAM.

### Memoria que falta


### Órdenes por implementar

Lista completa, orden por orden, en [`pruebas/ORDENES.md`](pruebas/ORDENES.md): sale del manual 2 de PICAXE y de lo que acepta el compilador del 20M2. Una orden sin implementar **detiene el programa**.

| Grupo | Ejemplos | Hardware para probar |
| --- | --- | --- |
| Reloj | `setfreq k31` a `m2` (se detiene el programa) | analizador |
| Analógico y PWM | `hpwm`, `touch`, `calibadc`, `dacsetup` | potenciómetro, LED |
| Sonido, servo, sensores | `sound`, `tune`, `servo`, `pulsin`, `count` | según el caso |
| Comunicaciones | `serin`, `serout`, I2C, `irin`, `kbin` | según el caso |

Algunas órdenes pendientes las puede traducir el compilador a otras que ya funcionan; hay que capturarlas para saberlo. `symbol` y `#define` los resuelve el compilador.

### Fuera de alcance por ahora

- Más memoria que un 20M2 (exigiría un compilador propio).
- Hacerse pasar por 08M2, 14M2 o 18M2+.

## Siguiente paso sugerido

1. Las comprobaciones pendientes que no necesitan hardware nuevo.
2. Un programa real del usuario, para ver qué órdenes le faltan.
3. Capturar las órdenes de datos y control que no piden hardware.

`pwmout pwmdiv64` apaga la pata: a 16 MHz pediría un prescaler ×256 que el PIC16F1829 no tiene. No está comprobado si en el 20M2 cada pata `pwmout` puede llevar un periodo distinto; aquí `C.3` y `C.5` lo comparten.
