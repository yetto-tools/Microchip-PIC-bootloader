# Estado: PIC16F1829 como PICAXE 20M2

**Hito 1 (25-12-2026): PICAXE Editor 6 programa el PIC16F1829 como un 20M2, con la misma memoria que el original y un primer conjunto de órdenes.** Etiqueta git `hito-1-memoria-20m2`.

Niveles de comprobación usados abajo:

| Marca | Significa |
| --- | --- |
| **Original** | El chip dio la misma salida serie que un 20M2 original |
| **Chip** | Probado en el PIC16F1829, sin comparar con el original |
| **Simulador** | Solo en el simulador de MPLAB (`pruebas/simular.py`) |
| **Sin probar** | El código existe y nada lo ha ejercitado |

## Alcanzado

### Descarga y memoria

| Qué | Comprobación | Evidencia |
| --- | --- | --- |
| PE6 identifica el chip como `PICAXE-20M2 v8.A` | Chip | salida del compilador |
| Programa de hasta 2048 bytes | Chip (1968 bytes, LED) | `pruebas/programas/grande_1968_bytes.bas` |
| El programa sigue tras quitar la alimentación | Chip | observado |
| EEPROM de 256 bytes (`eeprom`, `read`, `write`) | **Original** | `pruebas/programas/eeprom.bas` |
| RAM de 512 bytes (`peek`, `poke`, `bptr`) | **Original** | `pruebas/programas/ram.bas` |

### Órdenes

| Órdenes | Comprobación |
| --- | --- |
| `high`, `low`, `toggle`, `pause` | Chip (LED) |
| `goto`, `gosub`, `return`, `wait` | Chip (LED, `gosub.bas`) |
| Variables, `let` con `+ - * /` | **Original** (`sertxd_calculos.bas`) |
| `//`, `inc`, `dec` | Simulador (`inc bptr` e `inc @bptr` sí comparados) |
| `for…next`, ascendente y descendente | Chip (LED, `for_next.bas`); `step` distinto de 1, simulador |
| `if…then…else` | Chip (LED, `if_then.bas`) |
| Todas las comparaciones, `and`/`or`, `do…loop` | Simulador |
| `sertxd` | **Original** |
| `end` | Simulador |
| Leer entradas (`pinC.6`, `pinB.n`) | **Sin probar** con una señal real |

### Herramientas

- Cargador: `firmware/loader20m2.c`; intérprete: `firmware/picaxe_run.h`.
- Analizador de dos canales con un PIC18F2550: `analyzer/`.
- Formato descifrado: `PROTOCOLO.md`.
- Pruebas repetibles: `pruebas/`.

## Pendiente

### Por comprobar (no requiere programar nada)

- [ ] Que los LED se apaguen al borrar desde PE6.
- [ ] Fallo aislado al borrar: `Verification error ... at byte 170`, una vez; los 4 reintentos pasaron. Sin causa conocida.
- [ ] Entradas digitales con un pulsador.
- [ ] Comparar con el original lo que está en «Simulador» o «Chip»: ampliar los `.esperado` usando `sertxd`.
- [ ] Ejecutar `pruebas/comparar.ps1` de principio a fin (al escribirlo, `COM7` estaba ocupado).
- [ ] Velocidad: el programa de cálculos tarda 1125 ms por vuelta y el original 1100 ms (medido con `COM7`, no con el analizador).

### Órdenes por implementar

Una orden sin implementar **detiene el programa**.

| Grupo | Órdenes | Hardware para probar |
| --- | --- | --- |
| Entradas analógicas | `readadc`, `readadc10` | potenciómetro |
| PWM | `pwmout`, `pwmduty` | LED |
| Sonido y servo | `sound`, `tune`, `servo` | zumbador, servo |
| Serie | `serin`, `serout`, `serrxd` | USB-TTL |
| Control y datos | `select case`, `on…goto`, `branch`, `lookup`, `random`, operadores `and`/`or`/`max`/`min` en `let` | ninguno |
| Otros | `setfreq`, `sleep`, `nap`, `disconnect`, `reconnect`, `symbol` con casos especiales, `debug`, multitarea | según el caso |

La lista no es exhaustiva: sale de los grupos habituales de PICAXE BASIC, no de una revisión del manual completo. `symbol` y `#define` los resuelve el compilador.

### Fuera de alcance por ahora

- Más memoria que un 20M2 (exigiría un compilador propio).
- Hacerse pasar por 08M2, 14M2 o 18M2+.

## Siguiente paso sugerido

1. Las comprobaciones pendientes que no necesitan hardware nuevo.
2. Un programa real del usuario, para ver qué órdenes le faltan.
3. `readadc` y `pwmout`.
