"""Ejecuta el intérprete en ensamblador (firmware/asm) en el simulador de MPLAB
con los mismos programas y resultados esperados que simular.py.

Uso:  python pruebas/simular_asm.py [nombre ...]
Rutas: MPLABX_DIR y XC8_DIR, como simular.py.
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from simular import DFP, HERE, MPLABX, VARS, XC8

FIN = 0x1000


def ensamblar(caso, carpeta):
    palabras = list(caso["palabras"])
    def poner(i, v):
        palabras.extend([0] * (i + 1 - len(palabras)))
        palabras[i] = v
    for i, w in caso.get("cola", []):            # tabla de retornos
        poner(i, w)
    bits = [0] * 4096                            # table: dos mitades empaquetadas
    for a, v in caso.get("tabla", {}).items():
        a = int(a)
        bits[a * 8:a * 8 + 8] = [v >> (7 - i) & 1 for i in range(8)]
    tabla = []
    for mitad in (bits[:2048], bits[2048:]):
        ws = [int("".join(map(str, mitad[i:i + 14])).ljust(14, "0"), 2) for i in range(0, 2048, 14)]
        tabla += ws + [0] * (160 - len(ws))
    entrada = [ord(x) for x in caso.get("entrada", "")] + [0]
    inc = [f"TASKS_MASK EQU {caso.get('tareas', 0)}", "PSECT store,class=CODE,delta=2"]
    inc += ["        DW " + ",".join(map(str, palabras[i:i + 8])) for i in range(0, len(palabras), 8)]
    inc += ["PSECT tab,class=CODE,delta=2"]
    inc += ["        DW " + ",".join(map(str, tabla[i:i + 8])) for i in range(0, len(tabla), 8)]
    inc += ["PSECT code", "entrada:", "        DW " + ",".join(map(str, entrada))]
    (carpeta / "programa.inc").write_text("\n".join(inc) + "\n", encoding="ascii")
    r = subprocess.run([str(XC8 / "pic-as/bin/pic-as.exe"), "-mcpu=16F1829", f"-mdfp={DFP}", "-DSIM",
                        "-Wl,-presetVec=0h", "-Wl,-pintVec=4h", "-Wl,-pcode=8h", "-Wl,-pcode1=800h", "-Wl,-pstore=1440h", "-Wl,-ptab=1D80h", f"-Wl,-pfinv={FIN:X}h",
                        f"-Wl,-Map={caso['nombre']}.map", "-o", f"{caso['nombre']}.elf", "core.S"],
                       cwd=carpeta, capture_output=True, text=True)
    if r.returncode or not (carpeta / f"{caso['nombre']}.hex").exists():
        sys.exit("pic-as falló:\n" + (r.stdout + r.stderr)[-3000:])


def octetos(texto):
    datos = []
    for linea in texto.splitlines():
        partes = linea.replace(">", "").split()
        if partes and all(re.fullmatch(r"[0-9A-Fa-f]{2}", p) for p in partes):
            datos += [int(p, 16) for p in partes]
    return datos


def main():
    todos = json.loads((HERE / "variantes.json").read_text(encoding="utf-8"))
    pedidos = sys.argv[1:]
    lista = [c for c in todos if "espera" in c and (not pedidos or c["nombre"] in pedidos)]
    fallos = 0
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        carpeta = Path(tmp)
        for f in (HERE.parent / "firmware/asm").iterdir():
            if f.is_file():
                shutil.copy(f, carpeta)
        guion = ["Device PIC16F1829", "Hwtool SIM"]
        for k, c in enumerate(lista):
            ensamblar(c, carpeta)
            guion.append(f'Program "{c["nombre"]}.hex"')
            if not k:
                guion.append(f"Break *0x{FIN:X}")
            guion += ["Reset", "Run", "Wait 20000", "Halt", f"print CASO{c['nombre']}",
                      "x /tr28xb 0xA0", "print SALIDA", "x /tr80xb 0x4A0", "x /tr80xb 0x520",
                      "print META", "x /tr8xb 0x5A0", "print FINCASO"]
        guion.append("Quit")
        (carpeta / "c.txt").write_text("\n".join(guion) + "\n")
        r = subprocess.run([str(MPLABX / "mplab_platform/bin/mdb.bat"), "c.txt"],
                           cwd=carpeta, capture_output=True, text=True, timeout=1800)
        trozos = r.stdout.split("print CASO")[1:]
        if len(trozos) != len(lista):
            sys.exit(f"el simulador devolvió {len(trozos)} de {len(lista)}:\n" + r.stdout[-2500:])
        for caso, t in zip(lista, trozos):
            variables, resto = t.split("print SALIDA", 1)
            salida, meta = resto.split("print META", 1)
            variables = octetos(variables.split("x /tr28xb 0xA0", 1)[-1])
            salida, meta = octetos(salida), octetos(meta.split("print FINCASO")[0])
            e = caso["espera"]
            try:
                pulsos, largo = meta[0] | meta[1] << 8, meta[2]
                serie = bytes(salida[:largo])[:len(e["serie"])]    # como el arnés de C
                vistos = {k: variables[int(k)] for k in e["vars"]}
            except IndexError:
                sys.exit(f"{caso['nombre']}: respuesta incompleta:\n{t[:1500]}")
            esperada = e["serie"].encode("latin-1")
            if pulsos != e["pulsos"] or vistos != e["vars"] or serie != esperada:
                fallos += 1
                print(f"FALLO {caso['nombre']}: pulsos {pulsos}/{e['pulsos']} vars {vistos}/{e['vars']} "
                      f"len {len(serie)}/{len(esperada)} dif {next((i for i,(a,b) in enumerate(zip(serie,esperada)) if a!=b), None)}: {serie[-60:]!r} / {esperada[-60:]!r}")
        mapa = (carpeta / f"{lista[0]['nombre']}.map").read_text(errors="replace")
        m = re.search(r"^\s+code\s+([0-9A-F]+)\s+[0-9A-F]+\s+([0-9A-F]+)\s", mapa, re.M)
        print(f"{len(lista)} programas, {fallos} fallos; código con dobles de prueba: "
              f"{int(m.group(2), 16) if m else '?'} palabras")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
