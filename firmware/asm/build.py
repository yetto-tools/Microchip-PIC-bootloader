"""Ensambla el cargador para grabar en el PIC16F1829: build/asm20m2.hex.

Uso:  python firmware/asm/build.py     (XC8_DIR y PIC_DFP, como simular.py)
"""
import re
import subprocess
import sys
from pathlib import Path

AQUI = Path(__file__).resolve().parent
sys.path.insert(0, str(AQUI.parents[1] / "pruebas"))
from simular import DFP, XC8    # noqa: E402

SALIDA = AQUI.parents[1] / "build"


def revisar_saltos():
    """Un salto condicional solo salta una instrucción: delante de una macro
    (FAR0 son dos) ejecutaría la mitad."""
    for ruta in AQUI.glob("*.[Si]*"):
        anterior = ""
        for n, linea in enumerate(ruta.read_text(encoding="utf-8").splitlines(), 1):
            orden = (linea.split(";")[0].split() or [""])[0]
            if not orden:
                continue
            if orden == "FAR0" and anterior.startswith(("IF", "SKIP", "btfs", "decfsz", "incfsz")):
                sys.exit(f"{ruta.name}:{n}: salto condicional delante de FAR0")
            anterior = orden


def ensamblar(carpeta=SALIDA):
    carpeta.mkdir(exist_ok=True)
    revisar_saltos()
    r = subprocess.run([str(XC8 / "pic-as/bin/pic-as.exe"), "-mcpu=16F1829", f"-mdfp={DFP}",
                        "-Wl,-presetVec=0h", "-Wl,-pintVec=4h", "-Wl,-pcode=8h", "-Wl,-pcode1=800h", "-Wl,-pcode2=1000h",
                        "-Wl,-ptasksrow=1420h", "-Wl,-pstore=1440h", "-Wl,-pstore1=18E0h", f"-Wl,-Map={carpeta / 'asm20m2.map'}",
                        f"-I{AQUI}", "-o", str(carpeta / "asm20m2.elf"), str(AQUI / "core.S")],
                       cwd=carpeta, capture_output=True, text=True)
    hexa = carpeta / "asm20m2.hex"
    if r.returncode or not hexa.exists() or "overflow" in r.stderr:
        sys.exit("pic-as falló:\n" + (r.stdout + r.stderr)[-3000:])
    mapa = (carpeta / "asm20m2.map").read_text(errors="replace")
    for nombre, tope in (("code", 0x800), ("code1", 0x1000), ("code2", 0x1420)):
        m = re.search(rf"^\s+{nombre}\s+([0-9A-F]+)\s+[0-9A-F]+\s+([0-9A-F]+)\s", mapa, re.M)
        inicio, largo = int(m[1], 16), int(m[2], 16)
        if inicio + largo > tope:
            sys.exit(f"{nombre} se pasa de {tope:#x}")
        print(f"{nombre}: {largo} palabras en {inicio:#x}..{inicio + largo - 1:#x}")
    return hexa


if __name__ == "__main__":
    subprocess.run([sys.executable, str(AQUI.parents[1] / "pruebas" / "bancos.py")], check=True)
    print(ensamblar())
