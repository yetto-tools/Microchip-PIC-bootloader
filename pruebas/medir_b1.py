"""Graba b1.bas, muestra lo que envía y los cambios de B.1 vistos por el analizador.

Uso:  python pruebas/medir_b1.py     (chip en COM7, sonda B en B.1, analizador en COM4)
"""
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

from capturar import COMPILADOR, HERE, load

nombre = sys.argv[1] if len(sys.argv) > 1 else "b1"
with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
    tmp = Path(tmp)
    shutil.copy(HERE / f"programas/{nombre}.bas", tmp)
    r = subprocess.run([COMPILADOR, "-cCOM7", f"{nombre}.bas"], cwd=tmp, capture_output=True, text=True, timeout=90)
    if "PASS - programmed" not in r.stdout:
        sys.exit(r.stdout[-400:])
    lector = subprocess.Popen(
        ["pwsh", "-NoProfile", "-Command",
         "$s=[IO.Ports.SerialPort]::new('COM7',4800,'None',8,'One');$s.Open();"
         "$t=[Diagnostics.Stopwatch]::StartNew();$x='';"
         "while($t.Elapsed.TotalSeconds -lt 9){$x+=$s.ReadExisting();Start-Sleep -Milliseconds 20};$s.Close();$x"],
        stdout=subprocess.PIPE, text=True)
    vcd = tmp / "x.vcd"
    subprocess.run(["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
                    "-Port", "COM4", "-Seconds", "9", "-Output", str(vcd)], capture_output=True, timeout=120)
    print(lector.communicate(timeout=60)[0].strip())
    f = load(str(vcd))[0]["B"]
print("--- B.1:", len(f) - 1, "cambios")
for a, b in zip(f[1:], f[2:]):
    print(f"t={a[0] / 1e6:7.3f} s  {'alto' if a[1] else 'bajo'} {(b[0] - a[0]) / 1000:8.2f} ms")
