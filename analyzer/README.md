# Analizador serial de dos canales con PIC18F2550

El PIC18F2550 observa ambos sentidos entre el **AXE027** y el **PICAXE 20M2 original**. Los pines de captura permanecen como entradas. El analizador registra cambios de nivel con marcas de tiempo y los reporta por su EUSART a un **adaptador USB-TTL aparte**, compatible con lógica de 5 V y **500000 baudios, 8N1**. El AXE027 conserva su propio puerto COM para PICAXE Editor 6. El firmware usa un **cristal de 20 MHz** en OSC1/OSC2 (pines 9 y 10) con dos condensadores a GND. [Hoja de datos del PIC18F2550](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/39632e.pdf) · [Circuito del AXE027](https://picaxe.com/docs/axe027.pdf#page=7)

## Cableado DIP-28

[Ver diagrama pictográfico del montaje](diagrama-cableado.html).

| Pin del PIC18F2550 | Función | Conexión |
| --- | --- | --- |
| 25, RB4 | Entrada `pc_to_pic` | Salida TX del AXE027 del lado del conector, antes de los 22 kΩ hacia Serial In del 20M2 |
| 26, RB5 | Entrada `pic_to_pc` | Serial Out del 20M2, pin 19 |
| 17, RC6/TX | Datos hacia Windows | RX del USB-TTL |
| 18, RC7/RX | Control desde Windows | TX del USB-TTL |
| 20, VDD | Alimentación | 5 V |
| 8 y 19, VSS | Tierra | Tierra común del 20M2, AXE027 y adaptador USB-TTL |
| 1, MCLR/VPP | Reset y VPP | 10 kΩ a VDD y VPP del programador ICSP |
| 2, RA0 | LED de actividad | 330 Ω al ánodo del LED; cátodo a GND. En reposo parpadea a 1 Hz; capturando queda encendido y se apaga cuando hay flancos |
| 27, RB6/PGC | ICSP reloj | PGC del programador |
| 28, RB7/PGD | ICSP datos | PGD del programador |

Coloca un capacitor de desacoplo de 100 nF entre VDD y VSS cerca del PIC18F2550. Si el adaptador USB-TTL trabaja a 3.3 V, adapta niveles en ambos sentidos entre el adaptador y el PIC. El USB nativo de RC4/RC5 queda sin usar en esta versión. [Pinout y alimentación del PIC18F2550](https://ww1.microchip.com/downloads/aemDocuments/documents/OTH/ProductDocuments/DataSheets/39632e.pdf#page=4)

## Compilar y capturar

1. Ejecuta `./build.ps1 -Target Analyzer2550` con XC8 v4.00. El HEX queda en `build/pic18f2550-serial-analyzer.hex`. Puedes grabarlo por ICSP como proyecto **Prebuilt** de MPLAB X. Para compilar desde el IDE, crea un proyecto para **PIC18F2550** y añade `analyzer/main.c`.
2. Identifica en Windows el COM del **USB-TTL del analizador** y selecciona el COM del **AXE027** en PICAXE Editor 6. Por ejemplo, si el analizador aparece como `COM7`, ejecuta en PowerShell:

   ```powershell
   .\analyzer\capture.ps1 -Port COM7 -Seconds 15 -Output 20m2-check-firmware.vcd
   ```

3. Cuando PowerShell muestre `Capturando`, pulsa **Check Firmware** sobre el 20M2 original. Guarda la versión que muestre PE6. Para la segunda captura, abre `blink-20m2.bas`, usa otro nombre de salida y pulsa **Program** dentro de la ventana de captura.

   ```powershell
   .\analyzer\capture.ps1 -Port COM7 -Seconds 20 -Output 20m2-program-blink.vcd
   ```

El script guarda el `.vcd` y el `.bin` original. Las marcas de tiempo tienen una unidad nominal de **0.4 µs**. La precisión en los flancos depende de la frecuencia real del oscilador y del bucle de lectura del firmware. Si la cola se llena, el script conserva el `.bin` y avisa de la pérdida. Los flancos más rápidos que el bucle de lectura pueden pasar inadvertidos. Para verificar el montaje antes de registrar a PE6, captura una señal serial de velocidad conocida y comprueba en el VCD la polaridad, el tiempo de bit y el canal.

Se verificaron la compilación con XC8 v4.00 y la conversión a VCD con datos de prueba que cruzan el desbordamiento de Timer1. Queda pendiente medir la captura en el PIC18F2550 físico.
