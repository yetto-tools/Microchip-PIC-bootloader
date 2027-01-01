"""Graba un programa y resume en tonos lo que ve el analizador en el canal B.

Uso:  python pruebas/medir_tono.py tune [segundos]   (chip en COM7, analizador en COM4)
      python pruebas/medir_tono.py captura.vcd       (solo analiza una captura)
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from capturar import COMPILADOR, HERE, load


def tonos(vcd):
    flancos = [t for t, _ in load(str(vcd))[0]["B"][1:]]      # us
    grupos = []
    for t in flancos:
        if not grupos or t - grupos[-1][-1] > 5000:
            grupos.append([])
        grupos[-1].append(t)
    for g in (g for g in grupos if len(g) >= 4):
        d = sorted(b - a for a, b in zip(g, g[1:]))
        print(f"t={g[0] / 1e6:7.3f} s  dura {(g[-1] - g[0]) / 1e3:8.1f} ms  semiperiodo {d[len(d) // 2]:7.1f} us")


nombre = sys.argv[1]
if nombre.endswith(".vcd"):
    sys.exit(tonos(nombre))
segundos = sys.argv[2] if len(sys.argv) > 2 else "30"
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    tmp = Path(tmp)
    shutil.copy(HERE / f"programas/{nombre}.bas", tmp)
    r = subprocess.run([COMPILADOR, "-cCOM7", f"{nombre}.bas"], cwd=tmp, capture_output=True, text=True, timeout=90)
    if "PASS - programmed" not in r.stdout:
        sys.exit(r.stdout[-400:] + r.stderr[-400:])
    vcd = tmp / "x.vcd"
    c = subprocess.run(["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
                        "-Port", "COM4", "-Seconds", segundos, "-Output", str(vcd)],
                       capture_output=True, text=True, timeout=180)
    if not vcd.exists():
        sys.exit("el analizador no entregó la captura:\n" + (c.stdout + c.stderr)[-600:])
    shutil.copy(vcd, Path(tempfile.gettempdir()) / f"{nombre}.vcd")
    tonos(vcd)
