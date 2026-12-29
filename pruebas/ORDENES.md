# Órdenes del PICAXE 20M2 en el PIC16F1829

Generado por `python pruebas/ordenes.py`. La lista sale del índice del manual 2 de PICAXE (v7.9.2) y cada línea de ejemplo se comprobó con el compilador oficial del 20M2 (`-s`).

De **100** entradas que el compilador acepta: 45 comparada con el original, 7 probada en el chip, 4 solo en simulador, 0 parcial, 44 pendiente.

Una orden pendiente **detiene el programa**, salvo que el compilador la traduzca a otras ya implementadas, lo que no se ha comprobado.

## Pines

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| high | probada en el chip | `high B.1` |
| low | probada en el chip | `low B.1` |
| toggle | probada en el chip | `toggle B.1` |
| input | **pendiente** | `input B.1` |
| output | **pendiente** | `output B.1` |
| reverse | **pendiente** | `reverse B.1` |
| switch on/off | **pendiente** | `switchon B.1` |
| let pins | **pendiente** | `let pinsB = 5` |
| let dirs | **pendiente** | `let dirsB = 255` |
| pullup | **pendiente** | `pullup %00000001` |
| leer pinX.n | comparada con el original | `b0 = pinC.6` |
| button | **pendiente** | `main: : button C.1,0,200,100,b0,1,main` |

## Tiempo

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| pause | probada en el chip | `pause 10` |
| wait | probada en el chip | `wait 1` |
| pauseus | **pendiente** | `pauseus 10` |
| nap | **pendiente** | `nap 1` |
| sleep | **pendiente** | `sleep 1` |
| halt | **pendiente** | `halt A` |
| setfreq | comparada con el original | `setfreq m8` |
| disabletime / enabletime | comparada con el original | `disabletime` |

## Control

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| goto | probada en el chip | `main: : goto main` |
| gosub / return | probada en el chip | `gosub s : end : s: : return` |
| if…then / else / endif | comparada con el original | `if b0 = 1 then : inc b0 : else : dec b0 : endif` |
| and / or en if | comparada con el original | `if b0 = 1 and b1 = 2 then : end : endif` |
| for…next | comparada con el original | `for b0 = 1 to 3 : next b0` |
| do…loop, while, until | comparada con el original | `do while b0 < 3 : inc b0 : loop` |
| exit | comparada con el original | `do : exit : loop` |
| select case | comparada con el original | `select case b0 : case 1 : inc b1 : else : dec b1 : endselect` |
| on…goto | comparada con el original | `main: : on b0 goto main,main` |
| on…gosub | comparada con el original | `on b0 gosub s,s : end : s: : return` |
| branch | comparada con el original | `main: : branch b0,(main,main)` |
| end | comparada con el original | `end` |
| stop | solo en simulador | `stop` |
| reset | comparada con el original | `reset` |
| run | **pendiente** | `run 0` |
| setint (interrupciones) | **pendiente** | `setint %00000010,%00000010 : end : interrupt: : return` |
| tareas start0: … start7: | comparada con el original | `start0: : goto start0 : start1: : goto start1` |
| suspend / resume | comparada con el original | `start0: : suspend 1 : resume 1 : goto start0 : start1: : goto start1` |
| restart | comparada con el original | `start0: : restart 1 : goto start0 : start1: : goto start1` |

## Datos

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| let + - * / | comparada con el original | `b0 = b1 + 2 * 3 / 4` |
| let // | comparada con el original | `b0 = b1 // 2` |
| let and / or / xor, nand, nor, xnor, andnot, ornot | comparada con el original | `b0 = b1 and 3` |
| let max / min | comparada con el original | `b0 = b1 max 3` |
| let ** | comparada con el original | `w0 = w1 ** 3` |
| let -x / not x | comparada con el original | `w0 = not w1` |
| let & \| ^ | comparada con el original | `b0 = b1 & 3` |
| inc / dec | comparada con el original | `inc b0` |
| symbol | comparada con el original | `symbol x = b0 : x = 1` |
| swap | comparada con el original | `swap b0,b1` |
| bit0…bit31 | comparada con el original | `bit0 = 1` |
| random | comparada con el original | `random w0` |
| lookup | comparada con el original | `lookup b0,(1,2,3),b1` |
| lookdown | comparada con el original | `lookdown b0,(1,2,3),b1` |
| bcdtoascii | comparada con el original | `bcdtoascii b0,b1,b2` |
| bintoascii | comparada con el original | `bintoascii b0,b1,b2,b3` |
| peek / poke | comparada con el original | `poke 50,1 : peek 50,b0` |
| bptr / @bptr | comparada con el original | `bptr = 50 : @bptrinc = 1` |
| peeksfr / pokesfr | **pendiente** | `peeksfr $0C,b0` |
| time | comparada con el original | `w0 = time` |

## Memoria

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| eeprom / data | comparada con el original | `eeprom 0,(1,2,3)` |
| read / write | comparada con el original | `write 1,2 : read 1,b0` |
| table | comparada con el original | `table 0,(1,2,3)` |
| readtable | comparada con el original | `readtable 0,b0` |
| tablecopy | comparada con el original | `tablecopy 0,4` |

## Serie

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| sertxd | comparada con el original | `sertxd("a")` |
| serout | solo en simulador | `serout B.1,T4800_4,("a")` |
| serin | solo en simulador | `serin C.1,T4800_4,b0` |
| serrxd | **pendiente** | `serrxd b0` |
| hsersetup / hserin / hserout | **pendiente** | `hsersetup B9600_4,%00 : hserout 0,("a")` |
| debug | **pendiente** | `debug` |
| disconnect / reconnect | solo en simulador | `disconnect : reconnect` |

## Analógico y PWM

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| readadc | comparada con el original | `readadc C.1,b0` |
| readadc10 | comparada con el original | `readadc10 C.1,w0` |
| adcconfig / adcsetup | **pendiente** | `adcsetup = %0` |
| calibadc | **pendiente** | `calibadc w0` |
| fvrsetup | **pendiente** | `fvrsetup FVR2048` |
| daclevel / dacsetup / readdac | **pendiente** | `dacsetup %10100000 : daclevel 10` |
| touch / touch16 | **pendiente** | `touch C.1,b0` |
| pwmout / pwmduty | comparada con el original | `pwmout C.5,49,100` |
| hpwm | **pendiente** | `hpwm 0,0,0,49,100` |
| srlatch / srset / srreset | **pendiente** | `srset` |

## Sonido, servo y motores

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| sound | **pendiente** | `sound B.1,(50,50)` |
| tune | **pendiente** | `tune B.1,4,($6B)` |
| play | **pendiente** | `play B.1,1` |
| servo / servopos | **pendiente** | `servo B.1,150` |
| forward / backward | **pendiente** | `forward A` |

## Sensores y periféricos

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| count | **pendiente** | `count C.1,100,w0` |
| pulsin | **pendiente** | `pulsin C.1,1,w0` |
| pulsout | **pendiente** | `pulsout B.1,10` |
| readtemp / readtemp12 | **pendiente** | `readtemp C.1,b0` |
| readinternaltemp | **pendiente** | `readinternaltemp IT_4V5,0,w0` |
| readowsn / readowclk | **pendiente** | `readowsn C.1` |
| hi2csetup / hi2cin / hi2cout | **pendiente** | `hi2csetup i2cmaster,$A0,i2cslow,i2cbyte : hi2cout 0,(1)` |
| i2cslave / readi2c / writei2c | **pendiente** | `readi2c 0,(b0)` |
| infrain / irin | **pendiente** | `irin C.1,b0` |
| infraout / irout | **pendiente** | `irout B.1,1,1` |
| kbin / kbled | **pendiente** | `kbin b0` |
| rfin / rfout | **pendiente** | `rfout B.1,(1,2,3,4,5,6,7,8)` |

## Sistema

| Orden | Estado | Ejemplo compilado |
| --- | --- | --- |
| enablebod / disablebod | **pendiente** | `disablebod` |
| calibfreq | **pendiente** | `calibfreq 0` |

## El compilador no aceptó el ejemplo

Puede que el 20M2 no tenga la orden o que el ejemplo esté mal escrito; revisar en el manual.

| Orden | Ejemplo | Error |
| --- | --- | --- |
| inputtype | `inputtype 0, 0, 0` | Error: syntax error |
| doze | `doze 1` | Error: 'Doze' command not supported by this chip! |
| hibernate | `hibernate 1` | Error: 'hibernate' command not supported by this chip! |
| settimer | `settimer t1s_4` | Error: 'settimer' command not supported by this chip! |
| setintflags | `setintflags %0,%1` | Error: 'setintflags' command not supported by this chip! |
| hintsetup | `hintsetup %0` | Error: 'hintsetup' command not supported by this chip! |
| let << >> | `b0 = b1 << 2` | Error: syntax error |
| let / dig ncd dcd rev | `b0 = w1 dig 1` | Error: syntax error |
| unarias sqr sin inv not | `b0 = sqr w1` | Error: unary mathematics command not supported by this chip! |
| setbit / clearbit / togglebit | `setbit b0,1` | Error: 'setbit' command not supported by this chip! |
| push / pop | `push b0` | Error: 'push' command not supported by this chip! |
| readmem / writemem | `readmem 0,b0` | Error: 'Readmem' command not supported by this chip! |
| compsetup | `compsetup %0,%0` | Error: 'compsetup' command not supported by this chip! |
| pwm | `pwm C.0,150,20` | Error: 'pwm' command not supported by this chip! |
| 1-Wire owin / owout | `owout C.1,0,($CC)` | Error: 'owout' command not supported by this chip! |
| shiftin / shiftout (SPI) | `shiftout B.1,B.2,MSBFirst,(b0)` | Error: 'shiftout' command not supported directly, use routines within manual |
| hspiin / hspiout | `hspiout (1)` | Error: 'hspiout' command not supported by this chip! |
| uniin / uniout | `uniout C.1,%10100000,UNI_WRITE,0,0,(1)` | Error: 'uniout' command not supported by this chip! |
| readfirmware / readsilicon | `readfirmware b0` | Error: 'readfirmware' command not supported by this chip! |
