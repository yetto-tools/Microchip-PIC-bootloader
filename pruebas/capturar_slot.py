"""Captura la descarga completa (PC -> chip y eco) de programas cortos para ver
cómo viaja «#slot» y cómo se compila «run». REEMPLAZA los programas del chip.

Uso:  python pruebas/capturar_slot.py        (chip en COM7, analizador en COM4)
Deja pruebas/capturas/slots.json.
"""
import json
import subprocess
import sys
import tempfile
import time
from pathlib import Path

from capturar import COMPILADOR, HERE, decode, load

CASOS = {
    "slot0": "high B.1",
    "slot1": "#slot 1\nhigh B.1",
    "run1": "run 1",
    "run0": "run 0",
    "runv": "run b0",
    "slot1_eeprom": "#slot 1\neeprom 0,(11,22,33)\nhigh B.1",
    "slot1_table": "#slot 1\ntable 0,(44,55,66)\nhigh B.1",
    # Los de la prueba de datos compartidos, para repetirla en el emulador.
    "datos0": (Path(__file__).parent / "programas/slots_datos_0.bas").read_text(encoding="utf-8").encode("ascii", "ignore").decode(),
    "datos1": (Path(__file__).parent / "programas/slots_datos_1.bas").read_text(encoding="utf-8").encode("ascii", "ignore").decode(),
}


def capturar(nombre, fuente, carpeta):
    (carpeta / f"{nombre}.bas").write_text(fuente + "\n", encoding="ascii")
    vcd = carpeta / f"{nombre}.vcd"
    analizador = subprocess.Popen(
        ["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
         "-Port", "COM4", "-Seconds", "75" if nombre.startswith("datos") else "19", "-Output", str(vcd)],
        stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
    time.sleep(2)
    r = subprocess.run([COMPILADOR, "-cCOM7", f"{nombre}.bas"], cwd=carpeta,
                       capture_output=True, text=True, timeout=150)
    error = analizador.communicate(timeout=180)[1]
    if "PASS - programmed" not in r.stdout or not vcd.exists():
        raise SystemExit(f"{nombre}: {r.stdout[-300:]} {error[-200:]}")
    senales = load(str(vcd))[0]
    pc = sin_eco(decode(senales["A"], 1e6 / 4800))
    chip = bytes(x[1] for x in decode(senales["B"], 1e6 / 4800) if x[2])
    return bytes(b for _, b, _ in pc).hex(), chip.hex()


# La descarga empieza tras la búsqueda; se guarda todo lo que envía el PC.
def sin_eco(canal):
    bytes_ = []
    for x in canal:
        if x[2] and not (x[1] == 0xFF and bytes_ and x[0] - bytes_[-1][0] < 3500):   # eco inducido
            bytes_.append(x)
    return bytes_


def main():
    ruta = HERE / "capturas/slots.json"
    salida = json.loads(ruta.read_text()) if ruta.exists() else {}
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        for nombre in sys.argv[1:] or CASOS:
            pc, chip = capturar(nombre, CASOS[nombre], Path(tmp))
            salida[nombre] = {"pc": pc, "chip": chip}
            d, c = bytes.fromhex(pc), bytes.fromhex(chip)
            print(f"{nombre}: PC {len(d)} bytes, {d[:12].hex(' ')} … {d[-4:].hex(' ')}; "
                  f"chip {len(c)} bytes, {c[:4].hex(' ')} … {c[60:72].hex(' ')}", flush=True)
    (HERE / "capturas/slots.json").write_text(json.dumps(salida, indent=1), encoding="ascii")


if __name__ == "__main__":
    main()
