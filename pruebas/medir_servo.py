"""Graba servo.bas y describe los pulsos del canal B (conectado a B.1).

Uso:  python pruebas/medir_servo.py     (chip en COM7, analizador en COM4)
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from capturar import COMPILADOR, HERE, load

with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    tmp = Path(tmp)
    shutil.copy(HERE / "programas/servo.bas", tmp)
    r = subprocess.run([COMPILADOR, "-cCOM7", "servo.bas"], cwd=tmp, capture_output=True, text=True, timeout=90)
    if "PASS - programmed" not in r.stdout:
        sys.exit(r.stdout[-400:])
    vcd = tmp / "x.vcd"
    subprocess.run(["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
                    "-Port", "COM4", "-Seconds", "25", "-Output", str(vcd)], capture_output=True, timeout=120)
    f = load(str(vcd))[0]["B"]

pulsos = [(a[0], b[0] - a[0]) for a, b in zip(f, f[1:]) if a[1]]
tramos = []                                 # [t, ancho, n, periodos]
for i, (t, ancho) in enumerate(pulsos):
    periodo = pulsos[i + 1][0] - t if i + 1 < len(pulsos) else 0
    if tramos and abs(ancho - tramos[-1][1]) < 40 and periodo < 40000:
        tramos[-1][2] += 1
        tramos[-1][3].append(periodo)
    else:
        tramos.append([t, ancho, 1, [periodo]])
print("pulsos:", len(pulsos))
for t, ancho, n, per in tramos[:60]:
    per = sorted(per)
    print(f"t={t / 1e6:7.3f} s  ancho {ancho:8.1f} us  x{n:3}  periodo {per[0] / 1000:.2f}-{per[-1] / 1000:.2f} ms (mediana {per[len(per) // 2] / 1000:.2f})")
