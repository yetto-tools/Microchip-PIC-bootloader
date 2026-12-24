# Traspaso al otro equipo: capturar el 20M2 original

## Objetivo del proyecto

Hacer que un **PIC16F1829 en blanco** se comporte como un **PICAXE 20M2**. PICAXE Editor 6 (PE6) debe identificarlo con **Check Firmware** y descargarle programas BASIC con **Program**. Ya existe un diagnóstico serial (`firmware/main.c`, destino `20M2`) que parpadea `RC0` y responde `RX 0x..` a 4800 baudios. Se probó en Proteus. No se ha probado en placa.

No conocemos el protocolo de identificación ni de descarga de PE6. Hay que **observarlo en un 20M2 original** y especificar el firmware a partir de esas capturas. Este es el hito 1 de [README.md](README.md) aplicado al 20M2.

## Qué se hace en el otro equipo

El otro equipo es el que tiene PE6, el AXE027 y el **20M2 original**. Allí hay que capturar dos sesiones.

1. **Grabar el analizador** en un PIC18F2550 por ICSP. El HEX ya está en el repo: `analyzer/pic18f2550-serial-analyzer.hex`. Para grabarlo, crear un proyecto **Prebuilt** en MPLAB X. No hace falta compilar.
2. **Cablear** según [analyzer/README.md](analyzer/README.md) y [analyzer/diagrama-cableado.html](analyzer/diagrama-cableado.html).
   - `RB4` toma `PC → PICAXE` en la salida del AXE027, antes de los 22 kΩ.
   - `RB5` toma `PICAXE → PC` en el pin 19 del 20M2.
   - GND es común.
   - El USB-TTL va en RC6/RC7, a 5 V y 500000 baudios.
3. **Probar el montaje** antes de capturar a PE6. Meter una señal serial de velocidad conocida y comprobar en el VCD el canal, la polaridad y el tiempo de bit. Esta medición sigue pendiente en el PIC18F2550 físico.
4. **Capturar** con `analyzer/capture.ps1`, cambiando `COM7` por el COM del USB-TTL del analizador:
   - `.\analyzer\capture.ps1 -Port COM7 -Seconds 15 -Output 20m2-check-firmware.vcd`, y pulsar **Check Firmware**.
   - `.\analyzer\capture.ps1 -Port COM7 -Seconds 20 -Output 20m2-program-blink.vcd`, y pulsar **Program** con `blink-20m2.bas` abierto.
5. **Apuntar** la versión de PE6 (en este equipo es 6.2.0.0, y puede variar), el modelo y la versión que muestre Check Firmware, y cualquier mensaje de error.

Antes de pulsar **Program**, hay que tener guardado el código fuente del 20M2 original, porque la descarga lo reemplaza.

## Qué hay que traer de vuelta

- `20m2-check-firmware.vcd` y su `.bin`.
- `20m2-program-blink.vcd` y su `.bin`.
- Las notas de versión del paso 5.
- Si se pierden muestras, el aviso del script y el `.bin` de esa captura.

Con esto se pasa al siguiente paso.

## Qué sigue con las capturas

1. Medir el inicio de trama, el tiempo de bit y la polaridad, y decodificar la UART.
2. Implementar **Check Firmware** en el PIC16F1829. Es el hito 2.
3. Implementar la descarga y la escritura en Flash, y después el intérprete mínimo. Son los hitos 3 y 4.

## Límites conocidos

- La unidad de tiempo del analizador es 0.5 µs nominales, con el oscilador interno a 8 MHz. La precisión en flancos depende de ese reloj.
- Los flancos más rápidos que el bucle de lectura pueden pasar inadvertidos.
- Si la cola del PIC se llena, el script avisa de la pérdida. En ese caso hay que repetir la captura.
