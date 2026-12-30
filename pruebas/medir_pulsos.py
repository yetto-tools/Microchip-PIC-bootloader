"""Graba un programa y mide con el analizador los pulsos del canal B (C.2).

Uso:  python pruebas/medir_pulsos.py programa     (chip en COM7, analizador en COM4)
Agrupa los flancos separados por menos de 15 ms y describe cada grupo.
"""
import shutil
import subprocess
import sys
import tempfile
import time
from collections import Counter
from pathlib import Path

from capturar import COMPILADOR, HERE, load


def main():
    nombre = sys.argv[1]
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        tmp = Path(tmp)
        shutil.copy(HERE / f"programas/{nombre}.bas", tmp)
        r = subprocess.run([COMPILADOR, "-cCOM7", f"{nombre}.bas"], cwd=tmp,
                           capture_output=True, text=True, timeout=90)
        if "PASS - programmed" not in r.stdout:
            sys.exit(r.stdout[-400:])
        vcd = tmp / "x.vcd"
        subprocess.run(["pwsh", "-NoProfile", "-File", str(HERE.parent / "analyzer/capture.ps1"),
                        "-Port", "COM4", "-Seconds", sys.argv[2] if len(sys.argv) > 2 else "19", "-Output", str(vcd)],
                       capture_output=True, timeout=120)
        senales = load(str(vcd))[0]
    flancos = senales["B"]
    print("flancos en B:", len(flancos))
    grupos, grupo = [], [flancos[1]] if len(flancos) > 1 else []
    for f in flancos[2:]:
        if f[0] - grupo[-1][0] > 15000:
            grupos.append(grupo)
            grupo = []
        grupo.append(f)
    grupos.append(grupo)
    for g in grupos:
        if len(g) < 2:
            print(f"t={g[0][0] / 1e6:7.3f} s  flanco suelto a {g[0][1]}")
            continue
        altos = [b[0] - a[0] for a, b in zip(g, g[1:]) if a[1]]
        bajos = [b[0] - a[0] for a, b in zip(g, g[1:]) if not a[1]]
        if len(g) <= 4:
            print(f"t={g[0][0] / 1e6:7.3f} s  " +
                  ", ".join(f"{'alto' if a[1] else 'bajo'} {b[0] - a[0]:.1f} us" for a, b in zip(g, g[1:])))
        else:
            med = lambda x: sorted(x)[len(x) // 2] if x else 0
            print(f"t={g[0][0] / 1e6:7.3f} s  {len(altos)} pulsos, alto {med(altos):.1f}, bajo {med(bajos):.1f} us, "
                  f"dura {(g[-1][0] - g[0][0]) / 1000:.2f} ms; altos {Counter(round(x) for x in altos).most_common(3)}")


if __name__ == "__main__":
    main()
