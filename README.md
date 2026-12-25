# Firmware para compatibilidad con PICAXE

El primer objetivo de compatibilidad es [PICAXE 20M2 sobre PIC16F1829](20M2.md). **Qué funciona y qué falta: [ESTADO.md](ESTADO.md); cómo repetirlo: [pruebas/](pruebas/README.md).** El trabajo anterior en 40X2 queda documentado a continuación.

## PICAXE 40X2 sobre PIC18F45K22

La primera instalación graba un único HEX por ICSP en un **PIC18F45K22** con **MPLAB X y XC8 v4.00**. El HEX contiene el cargador serial y el intérprete BASIC. Después, **PICAXE Editor 6** compila cada `.bas` y lo descarga por **AXE027** mediante su botón **Program**. El cargador guarda el programa tokenizado en Flash y el intérprete lo ejecuta. El editor y su compilador oficial participan en cada descarga BASIC. [PICAXE 40X2](https://picaxe.com/hardware/picaxe-chips/picaxe-40x2-microcontroller/) · [Descarga tokenizada](https://picaxe.com/faqs/programming-techniques/)

## Conexiones de referencia para DIP-40

| Función | Pin físico | Señal del PIC18F45K22 |
| --- | --- | --- |
| Serial In desde AXE027 | 6 | RA4 |
| Serial Out hacia AXE027, llamado `A.4` en BASIC | 7 | RA5 |
| LED de prueba, `B.0` en BASIC | 33 | RB0 |
| Reset externo e ICSP VPP | 1 | MCLR/VPP |
| ICSP reloj y datos | 39 y 40 | RB6/PGC y RB7/PGD |
| Alimentación y tierra | VDD 11 y 32, VSS 12 y 31 | VDD y VSS |

El diagnóstico usa `MCLRE = EXTMCLR` para replicar el reset físico del 40X2. Conectar el pin 1 a VDD mediante **4.7 kΩ** y un pulsador normalmente abierto entre el pin 1 y GND. Al presionar, el PIC queda en reset. Al soltar, vuelve a arrancar. El mismo pin recibe VPP al grabar por ICSP. [Circuito de reset de PICAXE](https://www.picaxe.com/docs/picaxe_manual1.pdf#page=47) · [Hoja de datos del PIC](https://www.microchip.com/en-us/product/pic18f45k22)

Usar el circuito AXE027 de referencia, con tierra común, 22 kΩ en serie hacia Serial In y 10 kΩ a tierra del lado del conector. Si se capturan señales de 5 V con un RP2040, adaptar los niveles a sus entradas. [Pinout PICAXE](https://www.picaxe.com/docs/picaxe_manual1.pdf#page=40) · [AXE027](https://picaxe.com/docs/axe027.pdf) · [Hoja de datos RP2040](https://datasheets.raspberrypi.com/rp2040/rp2040-datasheet.pdf)

Si se usa un PICkit 3 para ICSP, MPLAB X v6.20 es la última versión compatible con ese programador. El primer ensayo de compilación y grabación debe confirmar la combinación concreta de IDE, XC8 v4.00 y paquete del dispositivo. [Compatibilidad de PICkit 3](https://support.microchip.com/s/article/PICkit3-troubleshooting) · [XC8 v4.00](https://www.microchip.com/en-us/tools-resources/microcontroller-microprocessor-tools/mplab-xc-compilers/xc8)

## Diagnóstico inicial en placa

`firmware/main.c` arranca con el oscilador interno a 8 MHz. Cambia RB0 cada 500 ms y devuelve un byte por RA5 por cada byte válido que recibe en RA4. Esta prueba usa UART invertida por software a **9600 baudios, 8N1**, para intercambiar un carácter a la vez. La identificación, la descarga BASIC y la escritura en Flash corresponden a los hitos siguientes.

En Proteus, asignar `build/picaxe-bringup.hex` a **Program File** y **8 MHz** a **Clock Frequency** de U1. El firmware selecciona la fuente interna con `FOSC = INTIO67` y conserva `SCSx` en su valor de arranque. [Configuración de reloj en Proteus](https://www.labcenter.com/compilers/) · [Hoja de datos del PIC](https://www.microchip.com/en-us/product/pic18f45k22)

1. En **MPLAB X**, crear un **Standalone Project** para `PIC18F45K22`, seleccionar el programador ICSP y **XC8 v4.00** y añadir `firmware/main.c` a **Source Files**. Usar el paquete `PIC18F-K_DFP` y seleccionar **Make and Program Device**; después liberar el reset para ejecutar la prueba. Para grabar el HEX ya compilado, crear un proyecto **Prebuilt (Hex, Loadable Image)** y seleccionar `build/picaxe-bringup.hex`. Grabar este diagnóstico en el PIC18F45K22 en blanco que se usará para el desarrollo. [Crear un proyecto en MPLAB X](https://onlinedocs.microchip.com/oxy/GUID-F0E070EE-D218-46F4-BC6C-FD4A542C9765-en-US-3/GUID-B3A1FF11-3C6B-43AE-A865-84583A403A32.html) · [Proyectos precompilados](https://onlinedocs.microchip.com/oxy/GUID-D79ACEBE-41BD-43EF-8E1B-9462847AE13E-en-US-12/GUID-A5603394-B5B8-403C-9949-07B7D2D94753.html)
2. Confirmar que el LED con su resistencia en RB0 (pin 33) alterna aproximadamente cada 500 ms. Mantener presionado el pulsador de reset y comprobar que el LED deja de alternar. Al soltarlo debe empezar un nuevo ciclo desde la salida baja.
3. Conectar el AXE027, seleccionar su puerto COM en el terminal de PE6 y fijar 9600 baudios. En modo ASCII, enviar `U` como un solo carácter sin sufijo de fin de línea. En el panel de recepción debe aparecer `U`. Repetir con `?`. Si se mide con analizador, buscar reposo bajo y aproximadamente 104 µs por bit en ambas líneas. [Terminal de PE6](https://picaxe.com/docs/pe6.pdf#page=16)
4. En el **40X2 original**, capturar `Check Firmware` y la descarga de `blink.bas` como operaciones separadas. Registrar versión de PE6, modelo y versión del 40X2. Etiquetar ambos canales por dirección (`Editor → PICAXE` y `PICAXE → Editor`) y conservar la captura original con sus tiempos.

El build de referencia usa optimización `-O1`. Para reproducirlo fuera del IDE con PowerShell 7 y `xc8-cc` en `PATH`, ejecutar `./build.ps1`. El script utiliza por defecto el paquete `PIC18F-K_DFP` 1.17.312 de la carpeta vecina `PyxPic/DFP_atpack`. Con `-DevicePack` acepta otro archivo `.atpack` o la raíz de un paquete ya extraído. Genera el HEX y el mapa en `build/`.

## Hitos y pruebas de aceptación

| Hito | Trabajo | Criterio de aceptación |
| --- | --- | --- |
| 1. Referencia 40X2 | En un 40X2 original basado en PIC18F45K22, registrar la versión de PE6 y del firmware. Capturar ambos sentidos de una comprobación de firmware y de descargas normales. Medir polaridad, velocidad, tiempos y respuestas. Un 20X2 puede validar el montaje de captura. | PE6 identifica el 40X2 de referencia y descarga `blink.bas`. Hay una captura etiquetada de cada operación. |
| 2. Firmware y enlace serial | Crear el proyecto MPLAB X para PIC18F45K22, configurar reloj y pines y grabar por ICSP. Implementar el enlace serial por software en RA4/RA5 y la secuencia de identificación medida. | **Check Firmware** en PE6 identifica el firmware experimental como 40X2. |
| 3. Recepción y Flash | Implementar el intercambio de descarga observado y un área de datos para el slot 0. Validar tamaño y rango antes de borrar, verificar por lectura y registrar la validez al terminar. | **Program** completa la descarga. El contenido persiste tras apagar y encender. Una descarga interrumpida permite volver a cargar por AXE027. |
| 4. Intérprete mínimo | Comparar descargas de programas propios que cambien un pin, una constante o un destino de salto por vez. Usar las capturas para documentar la codificación necesaria para `toggle`, `pause` y `goto`. | `blink.bas` descargado desde PE6 cambia RB0 aproximadamente cada 500 ms y vuelve a ejecutarse al encender. Cambiar `pause 500` por `pause 250` y volver a descargar debe cambiar la frecuencia observada. |
| 5. Ecosistema PICAXE | Verificar la reprogramación durante la ejecución y los casos de `disconnect`, `reconnect` y reset. Ampliar el intérprete con variables, flujo, E/S, temporización, `sertxd`, `debug` y periféricos. Añadir los demás slots y probar aplicaciones generadas por Blockly, compiladores de línea de comandos, AXEpad y PE5 por separado. | Matriz de funciones y herramientas con versión, programa de prueba y resultado observado para cada combinación. |

Las capturas del hito 1 son el insumo para especificar las tramas, las confirmaciones y la codificación BASIC. El 40X2 comercial tiene cuatro slots internos. El primer hito de ejecución usa el slot 0. [Capacidades del 40X2](https://picaxe.com/hardware/picaxe-chips/picaxe-40x2-microcontroller/) · [Detección de descarga y `reconnect`](https://picaxe.com/basic-commands/advanced-picaxe-configuration/reconnect/)

## Decisiones iniciales del firmware

- El reset entra al firmware residente. Atiende primero una solicitud de descarga y, en su ausencia, ejecuta el programa válido. Con el slot vacío o inválido permanece accesible para programación. El cargador y el intérprete comparten los vectores del firmware residente.
- El mapa se cierra con el archivo `.map` del primer build y el tamaño de las cargas observadas. Alinear las regiones de datos y metadatos a bloques de 64 bytes. Las rutinas de escritura operan únicamente dentro de la región autorizada del slot y sus metadatos. Una comprobación de integridad local es independiente de la validación que requiera el protocolo de descarga. [Hoja de datos, sección 6](https://www.microchip.com/en-us/product/pic18f45k22)
- El primer diseño usa un solo almacenamiento para el slot 0. Antes de sobrescribirlo, el firmware invalida el programa anterior. Si se corta la descarga, el cargador queda disponible en el siguiente arranque y el programa anterior puede perderse. El marcador válido se escribe después de verificar el contenido completo.
- El intérprete trata el contenido de Flash como datos. Comprueba límites de lectura y saltos y, ante una instrucción desconocida, detiene el programa y deja disponible la descarga. La implementación de `pause` usa un temporizador, con la semántica de 8 MHz del X2 como referencia para el primer ensayo. [Manual de `pause`](https://picaxe.com/basic-commands/time-delays/pause/)

## Estado de verificación

XC8 v4.00 compiló el diagnóstico para PIC18F45K22 con 530 bytes de Flash de programa y 30 bytes de RAM. El HEX actualizado tiene `MCLRE = 1`. El compilador oficial PICAXE-40X2 v3.4 aceptó `blink.bas` con `-s` y reportó 8 de 4096 bytes. Quedan pendientes la prueba en Proteus, la grabación por ICSP, la prueba de eco en placa y la captura del 40X2 original.
