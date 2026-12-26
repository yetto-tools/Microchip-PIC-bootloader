"""Cuenta en el simulador los ciclos de instrucción que gasta el intérprete en
programas de variantes.json. Uso: python pruebas/ciclos.py f5 f4 t1
A 16 MHz son 4000 ciclos por milisegundo. No incluye la lectura real de la Flash.
"""
import json
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile

sys.dont_write_bytecode = True
sys.path.insert(0, str(pathlib.Path(__file__).parent))
import simular as S  # noqa: E402

casos = [c for c in json.loads((S.HERE / "variantes.json").read_text(encoding="utf-8")) if c["nombre"] in sys.argv[1:]]
for c in casos:
    c.setdefault("espera", {"pulsos": 0, "vars": {}, "serie": ""})
src = S.fuente_c(casos)
ini = next(i for i, l in enumerate(src) if l.startswith("static void test("))
fin = next(i for i, l in enumerate(src) if l == "void main(void)")
src[ini:fin] = [
    f"static volatile uint32_t cyc[{len(casos)}];", f"static volatile uint16_t ord[{len(casos)}];",
    "static void test(uint8_t k, const uint16_t *p, uint16_t n) {",
    "    prog = p; prog_len = n; want_len = 0; got = 0; run_reset();",
    "    uint32_t total = 0;",
    "    while (length && pc < length) { uint16_t a = TMR1; if (run_step()) { total += (uint16_t)(TMR1 - a); ++ord[k]; } else run_ms(); }",
    "    cyc[k] = total;",
    "}"]
ini = next(i for i, l in enumerate(src) if l == "void main(void)")
src[ini:] = ["void main(void)", "{", "    T1CON = 0x01;"] + \
    [f"    tab = t{k}; mask = M{k}; test({k}, p{k}, sizeof p{k} / 2);" for k in range(len(casos))] + \
    ["    for (;;) { NOP(); } // FIN", "}"]
d = pathlib.Path(tempfile.mkdtemp())
(d / "t.c").write_text("\n".join(src) + "\n", encoding="utf-8")
shutil.copy(S.HERE.parent / "firmware/picaxe_run.h", d)
r = subprocess.run([str(S.XC8 / "bin/xc8-cc.exe"), "-mcpu=16F1829", f"-mdfp={S.DFP}", "-O1", "-DRAM_BYTES=64U", "-o", "t.elf", "t.c"],
                   cwd=d, capture_output=True, text=True)
if r.returncode:
    sys.exit((r.stdout + r.stderr)[-1500:])
linea = next(i for i, l in enumerate(src, 1) if "// FIN" in l)
(d / "c.txt").write_text(f'Device PIC16F1829\nHwtool SIM\nProgram "t.elf"\nBreak t.c:{linea}\nReset\nRun\nWait 200000\nprint /x cyc\nprint /x ord\nQuit\n')
r = subprocess.run([str(S.MPLABX / "mplab_platform/bin/mdb.bat"), "c.txt"], cwd=d, capture_output=True, text=True, timeout=400)
def leer(nombre, ancho):
    texto = r.stdout.split(f"print /x {nombre}")[-1].split("print /x")[0]
    v = [int(t, 16) for t in re.findall(r"0x([0-9A-F]+)", texto)]
    if len(v) == ancho * len(casos):                # mdb los da byte a byte
        v = [sum(v[i + j] << (8 * j) for j in range(ancho)) for i in range(0, len(v), ancho)]
    return v


for c, total, n in zip(casos, leer("cyc", 4), leer("ord", 2)):
    print(f"{c['nombre']:8} {n:5} órdenes, {total:9} ciclos, {total / n:6.0f} por orden")
