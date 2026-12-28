"""Ejecuta en el simulador de MPLAB el intérprete con los programas de variantes.json.

No necesita hardware. Uso:  python pruebas/simular.py
Rutas de MPLAB X y XC8: variables de entorno MPLABX_DIR y XC8_DIR.
"""
import json
import os
import re
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

HERE = Path(__file__).resolve().parent
MPLABX = Path(os.environ.get("MPLABX_DIR", r"E:\Program Files\Microchip\MPLABX\v5.50"))
XC8 = Path(os.environ.get("XC8_DIR", r"E:\Microchip\xc8\v4.00"))
DFP = MPLABX / "packs/Microchip/PIC12-16F1xxx_DFP/1.2.63/xc8"
BLOQUE = 6              # programas por ejecución: la RAM del PIC no da para más
VARS = [0, 1, 2, 3, 4, 5, 13, 14, 26, 27]   # bytes de variables que se comprueban
FILA = len(VARS) + 4


def fuente_c(casos):
    src = ["#pragma config WDTE = OFF, FOSC = INTOSC", "#include <xc.h>", "#include <stdbool.h>",
           "#include <stdint.h>", "#define STORE_WORDS 1280U",
           "static const uint16_t *prog;", "static uint16_t prog_len;", "static volatile uint16_t pulses;",
           "static const char *want;", "static uint16_t got;", "static uint8_t bad;", "static uint8_t ee[64];"]
    for k, c in enumerate(casos):
        palabras = list(c["palabras"])
        for i, w in c.get("cola", []):              # tabla de retornos de gosub
            palabras += [0] * (i + 1 - len(palabras))
            palabras[i] = w
        src.append(f"#define M{k} {c.get('tareas', 0)}U")
        src.append(f"static const uint16_t p{k}[] = {{{','.join(map(str, palabras))}}};")
        serie = c["espera"]["serie"].encode("unicode_escape").decode().replace('"', '\\"')
        serie = serie.replace("\\x00", "\\000")
        src.append(f'static const char s{k}[] = "{serie}";')
        src.append(f"#define N{k} {len(c['espera']['serie'])}U")
        src.append(f'static const char e{k}[] = "{c.get("entrada", "")}";')
        tabla = [int(x) for par in c.get("tabla", {}).items() for x in par] + [0xFFFF, 0]
        src.append(f"static const uint16_t t{k}[] = {{{','.join(map(str, tabla))}}};")
    src += [
        '#include "picaxe_run.h"',
        "static const uint16_t *tab;",
        "static uint16_t program_word(uint16_t i) {",
        "    if (i < STORE_WORDS - 1U) return i < prog_len ? prog[i] : 0;",
        "    for (const uint16_t *t = tab; t[0] != 0xFFFF; t += 2) { if (t[0] == i - (STORE_WORDS - 1U)) return t[1]; }",
        "    return 0;", "}",
        "static void pin_write(uint8_t p, uint8_t a) { (void)p; (void)a; ++pulses; }",
        "static uint8_t pin_read(uint8_t p) { (void)p; return 0; }",
        "static uint16_t want_len;",
        "static void serial_out(uint8_t b) { if (got < want_len) { bad |= (uint8_t)(b != (uint8_t)want[got]); ++got; } }",
        "static uint8_t data_read(uint8_t a) { return a == 200 ? 65 : a == 201 ? 66 : a < 64 ? ee[a] : 0; }",
        "static void data_write(uint8_t a, uint8_t v) { if (a < 64) ee[a] = v; }",
        # Analógicas simuladas: cada pata "mide" pata*61+5 y el PWM se anota por serie.
        "static uint16_t adc_read(uint8_t p) { return (uint16_t)(p * 61U + 5U); }",
        "static void hex(uint16_t v, uint8_t n) { while (n--) { uint8_t d = (v >> (4U * n)) & 15U; serial_out(d < 10U ? '0' + d : 'A' + d - 10U); } }",
        "static void pwm_start(uint8_t p, uint8_t per, uint16_t d, uint8_t t) { serial_out('P'); hex(p, 1); hex(per, 2); hex(d, 3); hex(t, 1); }",
        "static void pwm_duty(uint8_t p, uint16_t d) { serial_out('D'); hex(p, 1); hex(d, 3); }",
        "static void pwm_stop(void) { }",
        "static void serial_put(uint8_t p, uint8_t m, uint8_t b) { serial_out('o'); hex(p, 1); hex(m, 1); serial_out(b); }",
        "static const char *in;",
        "static uint8_t serial_get(uint8_t p, uint8_t m, uint16_t t, uint8_t *b) { (void)p; (void)m; if (*in) { *b = (uint8_t)*in++; return 1; } return t == 0xFFFFU ? 2 : 0; }",
        "static void set_speed(uint8_t n) { serial_out('F'); serial_out('0' + n); }",
        "static void run_reset(void);",
        "static uint8_t mask;",
        "static uint8_t program_tasks(void) { return mask; }",
        "static void chip_reset(void) { run_reset(); }",
        f"static volatile uint8_t out[{len(casos)}][{FILA}];",
        f"static const uint8_t keep[] = {{{','.join(map(str, VARS))}}};",
        "static void test(uint8_t k, const uint16_t *p, uint16_t n, const char *s, uint16_t len)", "{",
        "    prog = p; prog_len = n; want = s; want_len = len; got = 0; bad = 0; pulses = 0;",
        "    ee[0] = 10; ee[1] = 20; ee[2] = 30; ee[50] = 0;", "    run_reset();",
        "    for (uint32_t ms = 0, n = 0; n < 5000U && ms < 40000U && length;) { if (run_step()) ++n; else { run_ms(); ++ms; } }",
        f"    for (uint8_t v = 0; v < {len(VARS)}; ++v) {{ out[k][v] = ram[keep[v]]; }}",
        f"    out[k][{len(VARS)}] = (uint8_t)pulses; out[k][{len(VARS) + 1}] = (uint8_t)(pulses >> 8);",
        f"    out[k][{len(VARS) + 2}] = (uint8_t)bad; out[k][{len(VARS) + 3}] = (uint8_t)(got == len);",
        "}", "void main(void)", "{"]
    src += [f"    tab = t{k}; mask = M{k}; in = e{k}; test({k}, p{k}, sizeof p{k} / 2, s{k}, N{k});" for k in range(len(casos))]
    src += ["    for (;;) { NOP(); } // FIN", "}"]
    return src


def ejecutar(casos, carpeta):
    src = fuente_c(casos)
    (carpeta / "t.c").write_text("\n".join(src) + "\n", encoding="utf-8")
    shutil.copy(HERE.parent / "firmware/picaxe_run.h", carpeta)
    r = subprocess.run([str(XC8 / "bin/xc8-cc.exe"), "-mcpu=16F1829", f"-mdfp={DFP}", "-O1", "-o", "t.elf", "t.c"],
                       cwd=carpeta, capture_output=True, text=True)
    if r.returncode:
        sys.exit("XC8 falló:\n" + (r.stdout + r.stderr)[-2000:])
    fin = next(i for i, l in enumerate(src, 1) if "// FIN" in l)
    (carpeta / "c.txt").write_text(f'Device PIC16F1829\nHwtool SIM\nProgram "t.elf"\nBreak t.c:{fin}\n'
                                   "Reset\nRun\nWait 150000\nprint /x out\nQuit\n")
    r = subprocess.run([str(MPLABX / "mplab_platform/bin/mdb.bat"), "c.txt"],
                       cwd=carpeta, capture_output=True, text=True, timeout=300)
    datos = [int(t, 16) for t in re.findall(r"0x([0-9A-F]{2})", r.stdout.split("print /x out")[-1])]
    if len(datos) < len(casos) * FILA:
        sys.exit("el simulador no devolvió datos:\n" + r.stdout[-1500:])
    return [datos[FILA * k:FILA * (k + 1)] for k in range(len(casos))]


def main():
    todos = json.loads((HERE / "variantes.json").read_text(encoding="utf-8"))
    casos = [c for c in todos if "espera" in c]
    fallos = 0
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as tmp:
        for i in range(0, len(casos), BLOQUE):
            bloque = casos[i:i + BLOQUE]
            for caso, fila in zip(bloque, ejecutar(bloque, Path(tmp))):
                espera = caso["espera"]
                pulsos = fila[len(VARS)] | fila[len(VARS) + 1] << 8
                vars_ = {k: fila[VARS.index(int(k))] for k in espera["vars"]}
                serie_ok = not fila[len(VARS) + 2] and fila[len(VARS) + 3]
                if pulsos != espera["pulsos"] or vars_ != espera["vars"] or not serie_ok:
                    fallos += 1
                    print(f"FALLO {caso['nombre']}: pulsos {pulsos}/{espera['pulsos']} "
                          f"vars {vars_}/{espera['vars']} serie {'bien' if serie_ok else 'distinta'}")
            print(f"  {min(i + BLOQUE, len(casos))}/{len(casos)}", flush=True)
    print(f"{len(casos)} programas, {fallos} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
