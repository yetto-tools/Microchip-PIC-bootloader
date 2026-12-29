"""Ejecuta el núcleo en ensamblador (firmware/asm/core.S) en el simulador de
MPLAB con los programas de variantes.json que solo usan lo que ya cubre.

Uso:  python pruebas/simular_asm.py
Rutas: MPLABX_DIR y XC8_DIR, como simular.py.
"""
import json
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from simular import DFP, HERE, MPLABX, XC8

# Programas de órdenes que el prototipo aún no tiene.
FUERA = ("a_", "si_", "d_")
VARIABLES = 28


def casos():
    todos = json.loads((HERE / "variantes.json").read_text(encoding="utf-8"))
    for c in todos:
        e = c.get("espera")
        if (e and e["vars"] and not e["serie"] and not e["pulsos"] and not c.get("tareas")
                and not c.get("tabla") and not c["nombre"].startswith(FUERA)):
            yield c


def ensamblar(caso, carpeta):
    palabras = ",".join(map(str, caso["palabras"]))
    filas = palabras.split(",")
    inc = ["PSECT store,class=CODE,delta=2"]
    inc += ["        DW " + ",".join(filas[i:i + 8]) for i in range(0, len(filas), 8)]
    (carpeta / "programa.inc").write_text("\n".join(inc) + "\n", encoding="ascii")
    shutil.copy(HERE.parent / "firmware/asm/core.S", carpeta)
    r = subprocess.run([str(XC8 / "pic-as/bin/pic-as.exe"), "-mcpu=16F1829", f"-mdfp={DFP}",
                        "-Wl,-presetVec=0h", "-Wl,-pstore=14C0h", f"-Wl,-Map={caso['nombre']}.map",
                        "-o", f"{caso['nombre']}.elf", "core.S"],
                       cwd=carpeta, capture_output=True, text=True)
    if r.returncode:
        sys.exit("pic-as falló:\n" + (r.stdout + r.stderr)[-3000:])


def palabras_de_codigo(mapa):
    """Tamaño del psect «code» según el mapa."""
    m = re.search(r"^\s+code\s+([0-9A-F]+)\s+[0-9A-F]+\s+([0-9A-F]+)\s", mapa, re.M)
    return int(m.group(2), 16) if m else None


def main():
    lista = list(casos())
    fallos = 0
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        carpeta = Path(tmp)
        guion = ["Device PIC16F1829", "Hwtool SIM"]
        for c in lista:
            ensamblar(c, carpeta)
            guion += [f'Program "{c["nombre"]}.hex"', "Reset", "Run", "Wait 700", "Halt",
                      f"print CASO{c['nombre']}", f"x /tr{VARIABLES}xb 0xA0"]
        guion.append("Quit")
        (carpeta / "c.txt").write_text("\n".join(guion) + "\n")
        r = subprocess.run([str(MPLABX / "mplab_platform/bin/mdb.bat"), "c.txt"],
                           cwd=carpeta, capture_output=True, text=True, timeout=900)
        trozos = r.stdout.split("print CASO")[1:]
        if len(trozos) != len(lista):
            sys.exit("el simulador no devolvió todos los casos:\n" + r.stdout[-2500:])
        for caso, trozo in zip(lista, trozos):
            datos = []
            for linea in trozo.split("x /tr", 1)[-1].splitlines()[1:]:
                partes = linea.replace(">", "").split()
                datos += [int(p, 16) for p in partes if re.fullmatch(r"[0-9A-Fa-f]{2}", p)]
            vistos = {k: datos[int(k)] if int(k) < len(datos) else None for k in caso["espera"]["vars"]}
            if vistos != caso["espera"]["vars"]:
                fallos += 1
                print(f"FALLO {caso['nombre']}: {vistos} / {caso['espera']['vars']}")
        mapa = (carpeta / f"{lista[0]['nombre']}.map").read_text(errors="replace")
        print(f"{len(lista)} programas, {fallos} fallos; código: {palabras_de_codigo(mapa)} palabras")
        if fallos == len(lista):
            print(trozos[0][:1500])
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
