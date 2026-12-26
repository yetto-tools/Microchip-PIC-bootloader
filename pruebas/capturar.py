"""Compila fragmentos de BASIC, captura con el analizador lo que se descarga y
guarda el código de bits en variantes.json. REEMPLAZA el programa del chip.

Uso:  python pruebas/capturar.py GRUPO fragmentos/archivo.txt [--chip COM7] [--analizador COM4]

Cada línea del archivo es  nombre|orden;orden;...  («;» separa líneas de BASIC).
Solo programas de hasta unos 670 bytes (una sola página de descarga).
"""
import argparse
import json
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "analyzer"))
sys.dont_write_bytecode = True
from decode import decode, load  # noqa: E402

COMPILADOR = os.environ.get(
    "PICAXE20M2", r"C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe")


def descargado(vcd):
    """Devuelve (bits, palabras) de la descarga que haya en la captura."""
    canal = decode(load(str(vcd))[0]["A"], 1e6 / 4800)     # PC -> chip
    inicio = next(i for i, x in enumerate(canal) if x[1] == 0xAA and x[2])
    bytes_ = [canal[inicio]]
    for x in canal[inicio + 1:]:
        if not (x[1] == 0xFF and x[0] - bytes_[-1][0] < 3500):    # eco inducido
            bytes_.append(x)
    if bytes_[1][1] != 0:
        raise ValueError("programa de varias páginas")
    datos = [b for _, b, _ in bytes_][2:770]
    palabras = [(datos[k] << 8 | datos[k + 1]) & 0x3FFF for k in range(1, 511, 2)]
    bits = palabras[0] - 24
    fin = 1 + (bits + 13) // 14
    # Tras el programa va la tabla de retornos de gosub.
    cola = [[i, w] for i, w in enumerate(palabras) if i >= fin and w]
    return bits, palabras[:fin], cola, datos[0]


def capturar(nombre, fuente, args, carpeta):
    (carpeta / f"{nombre}.bas").write_text(fuente + "\n", encoding="ascii")
    vcd = carpeta / f"{nombre}.vcd"
    analizador = subprocess.Popen(
        ["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
         "-Port", args.analizador, "-Seconds", "19", "-Output", str(vcd)],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    time.sleep(2)
    r = subprocess.run([COMPILADOR, f"-c{args.chip}", f"{nombre}.bas"], cwd=carpeta,
                       capture_output=True, text=True, timeout=60)
    error = analizador.communicate(timeout=60)[1]
    if "PASS - programmed" not in r.stdout:
        raise ValueError(" ".join(l for l in (r.stdout + r.stderr).splitlines() if "rror" in l) or "no descargó")
    if not vcd.exists():
        raise ValueError("el analizador no capturó: " + error[-200:])
    return descargado(vcd)


def main():
    p = argparse.ArgumentParser()
    p.add_argument("grupo")
    p.add_argument("archivo")
    p.add_argument("--chip", default="COM7")
    p.add_argument("--analizador", default="COM4")
    args = p.parse_args()

    ruta = HERE / "variantes.json"
    variantes = json.loads(ruta.read_text(encoding="utf-8"))
    fallos = 0
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        for linea in (HERE / args.archivo).read_text(encoding="utf-8").splitlines():
            if "|" not in linea:
                continue
            nombre, ordenes = linea.split("|", 1)
            fuente = ordenes.replace(";", "\n")
            try:
                bits, palabras, cola, tareas = capturar(nombre, fuente, args, Path(tmp))
            except (ValueError, StopIteration, subprocess.TimeoutExpired) as e:
                print(f"{nombre}: FALLO {e}", flush=True)
                fallos += 1
                continue
            flujo = "".join(f"{w:014b}" for w in palabras[1:])[:bits]
            print(f"{nombre}: {bits} bits {flujo}  <- {ordenes}", flush=True)
            variantes = [v for v in variantes if v["nombre"] != nombre]
            variantes.append({"nombre": nombre, "grupo": args.grupo, "fuente": fuente,
                              "bits": bits, "palabras": palabras, **({"cola": cola} if cola else {}),
                              **({"tareas": tareas} if tareas else {})})
            if cola:
                print("   cola", [(i, f"{w:014b}") for i, w in cola])
    filas = ",\n".join(json.dumps(v, ensure_ascii=False) for v in variantes)
    ruta.write_text(f"[\n{filas}\n]\n", encoding="utf-8", newline="\r\n")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
