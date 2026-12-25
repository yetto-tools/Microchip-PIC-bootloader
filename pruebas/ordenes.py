"""Lista las órdenes del manual 2 de PICAXE que acepta el compilador del 20M2 y
cuáles ejecuta ya el cargador. Escribe pruebas/ORDENES.md. No usa hardware.

Uso:  python pruebas/ordenes.py
"""
import os
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
COMPILADOR = os.environ.get(
    "PICAXE20M2", r"C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe")

# Estado en el cargador: O = comparada con el original, C = probada en el chip,
# S = solo en simulador, P = parcial, - = sin implementar.
# (orden, estado, línea de ejemplo; «;» separa líneas)
ORDENES = r"""
Pines|high|C|high B.1
Pines|low|C|low B.1
Pines|toggle|C|toggle B.1
Pines|input|-|input B.1
Pines|output|-|output B.1
Pines|reverse|-|reverse B.1
Pines|switch on/off|-|switchon B.1
Pines|let pins|-|let pinsB = 5
Pines|let dirs|-|let dirsB = 255
Pines|pullup|-|pullup %00000001
Pines|inputtype|-|inputtype 0, 0, 0
Pines|leer pinX.n|O|b0 = pinC.6
Pines|button|-|main:;button C.1,0,200,100,b0,1,main
Tiempo|pause|C|pause 10
Tiempo|wait|C|wait 1
Tiempo|pauseus|-|pauseus 10
Tiempo|nap|-|nap 1
Tiempo|sleep|-|sleep 1
Tiempo|doze|-|doze 1
Tiempo|hibernate|-|hibernate 1
Tiempo|halt|-|halt A
Tiempo|setfreq|-|setfreq m8
Tiempo|settimer|-|settimer t1s_4
Tiempo|disabletime / enabletime|O|disabletime
Control|goto|C|main:;goto main
Control|gosub / return|C|gosub s;end;s:;return
Control|if…then / else / endif|C|if b0 = 1 then;inc b0;else;dec b0;endif
Control|and / or en if|S|if b0 = 1 and b1 = 2 then;end;endif
Control|for…next|C|for b0 = 1 to 3;next b0
Control|do…loop, while, until|S|do while b0 < 3;inc b0;loop
Control|exit|O|do;exit;loop
Control|select case|O|select case b0;case 1;inc b1;else;dec b1;endselect
Control|on…goto|O|main:;on b0 goto main,main
Control|on…gosub|O|on b0 gosub s,s;end;s:;return
Control|branch|O|main:;branch b0,(main,main)
Control|end|S|end
Control|stop|S|stop
Control|reset|O|reset
Control|run|-|run 0
Control|setint (interrupciones)|-|setint %00000010,%00000010;end;interrupt:;return
Control|setintflags|-|setintflags %0,%1
Control|hintsetup|-|hintsetup %0
Control|tareas start0: … start7:|-|start0:;goto start0;start1:;goto start1
Control|suspend / resume|-|start0:;suspend 1;resume 1;goto start0;start1:;goto start1
Control|restart|-|start0:;restart 1;goto start0;start1:;goto start1
Datos|let + - * /|O|b0 = b1 + 2 * 3 / 4
Datos|let //|S|b0 = b1 // 2
Datos|let and / or / xor, nand, nor, xnor, andnot, ornot|O|b0 = b1 and 3
Datos|let max / min|O|b0 = b1 max 3
Datos|let **|O|w0 = w1 ** 3
Datos|let -x / not x|O|w0 = not w1
Datos|let & \| ^|O|b0 = b1 & 3
Datos|let << >>|-|b0 = b1 << 2
Datos|let / dig ncd dcd rev|-|b0 = w1 dig 1
Datos|unarias sqr sin inv not|-|b0 = sqr w1
Datos|inc / dec|S|inc b0
Datos|symbol|O|symbol x = b0;x = 1
Datos|swap|O|swap b0,b1
Datos|setbit / clearbit / togglebit|-|setbit b0,1
Datos|bit0…bit31|O|bit0 = 1
Datos|random|O|random w0
Datos|lookup|O|lookup b0,(1,2,3),b1
Datos|lookdown|O|lookdown b0,(1,2,3),b1
Datos|bcdtoascii|O|bcdtoascii b0,b1,b2
Datos|bintoascii|O|bintoascii b0,b1,b2,b3
Datos|peek / poke|O|poke 50,1;peek 50,b0
Datos|bptr / @bptr|O|bptr = 50;@bptrinc = 1
Datos|push / pop|-|push b0
Datos|peeksfr / pokesfr|-|peeksfr $0C,b0
Datos|time|O|w0 = time
Memoria|eeprom / data|O|eeprom 0,(1,2,3)
Memoria|read / write|O|write 1,2;read 1,b0
Memoria|table|O|table 0,(1,2,3)
Memoria|readtable|O|readtable 0,b0
Memoria|tablecopy|O|tablecopy 0,4
Memoria|readmem / writemem|-|readmem 0,b0
Serie|sertxd|O|sertxd("a")
Serie|serout|-|serout B.1,T4800_4,("a")
Serie|serin|-|serin C.1,T4800_4,b0
Serie|serrxd|-|serrxd b0
Serie|hsersetup / hserin / hserout|-|hsersetup B9600_4,%00;hserout 0,("a")
Serie|debug|-|debug
Serie|disconnect / reconnect|-|disconnect;reconnect
Analógico y PWM|readadc|O|readadc C.1,b0
Analógico y PWM|readadc10|O|readadc10 C.1,w0
Analógico y PWM|adcconfig / adcsetup|-|adcsetup = %0
Analógico y PWM|calibadc|-|calibadc w0
Analógico y PWM|fvrsetup|-|fvrsetup FVR2048
Analógico y PWM|daclevel / dacsetup / readdac|-|dacsetup %10100000;daclevel 10
Analógico y PWM|compsetup|-|compsetup %0,%0
Analógico y PWM|touch / touch16|-|touch C.1,b0
Analógico y PWM|pwmout / pwmduty|O|pwmout C.5,49,100
Analógico y PWM|hpwm|-|hpwm 0,0,0,49,100
Analógico y PWM|pwm|-|pwm C.0,150,20
Analógico y PWM|srlatch / srset / srreset|-|srset
Sonido, servo y motores|sound|-|sound B.1,(50,50)
Sonido, servo y motores|tune|-|tune B.1,4,($6B)
Sonido, servo y motores|play|-|play B.1,1
Sonido, servo y motores|servo / servopos|-|servo B.1,150
Sonido, servo y motores|forward / backward|-|forward A
Sensores y periféricos|count|-|count C.1,100,w0
Sensores y periféricos|pulsin|-|pulsin C.1,1,w0
Sensores y periféricos|pulsout|-|pulsout B.1,10
Sensores y periféricos|readtemp / readtemp12|-|readtemp C.1,b0
Sensores y periféricos|readinternaltemp|-|readinternaltemp IT_4V5,0,w0
Sensores y periféricos|1-Wire owin / owout|-|owout C.1,0,($CC)
Sensores y periféricos|readowsn / readowclk|-|readowsn C.1
Sensores y periféricos|hi2csetup / hi2cin / hi2cout|-|hi2csetup i2cmaster,$A0,i2cslow,i2cbyte;hi2cout 0,(1)
Sensores y periféricos|i2cslave / readi2c / writei2c|-|readi2c 0,(b0)
Sensores y periféricos|shiftin / shiftout (SPI)|-|shiftout B.1,B.2,MSBFirst,(b0)
Sensores y periféricos|hspiin / hspiout|-|hspiout (1)
Sensores y periféricos|uniin / uniout|-|uniout C.1,%10100000,UNI_WRITE,0,0,(1)
Sensores y periféricos|infrain / irin|-|irin C.1,b0
Sensores y periféricos|infraout / irout|-|irout B.1,1,1
Sensores y periféricos|kbin / kbled|-|kbin b0
Sensores y periféricos|rfin / rfout|-|rfout B.1,(1,2,3,4,5,6,7,8)
Sistema|readfirmware / readsilicon|-|readfirmware b0
Sistema|enablebod / disablebod|-|disablebod
Sistema|calibfreq|-|calibfreq 0
"""

NOMBRES = {"O": "comparada con el original", "C": "probada en el chip", "S": "solo en simulador",
           "P": "parcial", "-": "**pendiente**"}


def acepta(linea, carpeta):
    (carpeta / "o.bas").write_text(linea.replace(";", "\n").replace("\\|", "|") + "\n", encoding="ascii")
    r = subprocess.run([COMPILADOR, "-s", "o.bas"], cwd=carpeta, capture_output=True, text=True, timeout=60)
    salida = r.stdout + r.stderr
    error = "rror" in salida
    return not error, " ".join(l.strip() for l in salida.splitlines() if "rror" in l)


def main():
    filas = []
    with tempfile.TemporaryDirectory() as tmp:
        for renglon in ORDENES.strip().splitlines():
            grupo, orden, estado, linea = renglon.replace("\\|", "\0").split("|", 3)
            orden, linea = orden.replace("\0", "\\|"), linea.replace("\0", "\\|")
            ok, motivo = acepta(linea, Path(tmp))
            filas.append((grupo, orden, estado, linea, ok, motivo))

    validas = [f for f in filas if f[4]]
    md = ["# Órdenes del PICAXE 20M2 en el PIC16F1829", "",
          "Generado por `python pruebas/ordenes.py`. La lista sale del índice del manual 2 de PICAXE "
          "(v7.9.2) y cada línea de ejemplo se comprobó con el compilador oficial del 20M2 (`-s`).", "",
          f"De **{len(validas)}** entradas que el compilador acepta: "
          + ", ".join(f"{sum(f[2] == e for f in validas)} {NOMBRES[e].strip('*')}" for e in "OCSP-") + ".", "",
          "Una orden pendiente **detiene el programa**, salvo que el compilador la traduzca a otras ya "
          "implementadas, lo que no se ha comprobado."]
    grupo_actual = None
    for grupo, orden, estado, linea, ok, _ in validas:
        if grupo != grupo_actual:
            grupo_actual = grupo
            md += ["", f"## {grupo}", "", "| Orden | Estado | Ejemplo compilado |", "| --- | --- | --- |"]
        md.append(f"| {orden} | {NOMBRES[estado]} | `{linea.replace(';', ' : ')}` |")
    md += ["", "## El compilador no aceptó el ejemplo", "",
           "Puede que el 20M2 no tenga la orden o que el ejemplo esté mal escrito; revisar en el manual.", "",
           "| Orden | Ejemplo | Error |", "| --- | --- | --- |"]
    md += [f"| {f[1]} | `{f[3].replace(';', ' : ')}` | {f[5][:90]} |" for f in filas if not f[4]]
    (HERE / "ORDENES.md").write_text("\n".join(md) + "\n", encoding="utf-8")
    print(f"{len(filas)} entradas, {len(validas)} aceptadas")
    for f in filas:
        if not f[4]:
            print("  no:", f[1], "|", f[3], "|", f[5][:100])


if __name__ == "__main__":
    sys.exit(main())
