"""Muestra las órdenes de fragmentos de variantes.json: python pruebas/desensamblar.py nombre..."""
import json
import sys
from pathlib import Path


def desensamblar(palabras, bits):
    flujo = "".join(f"{w:014b}" for w in palabras[1:])[:bits]
    p = 0

    def t(n):
        nonlocal p
        v = int(flujo[p:p + n], 2)
        p += n
        return v

    def operando():
        if not t(1):
            return f"v{t(7):#04x}"
        return str(t([1, 4, 8, 16][t(2)]))

    while p < bits:
        inicio, op = p, t(5)
        if op in (0, 1):
            s = f"{'high' if op == 0 else 'low'} {operando()}"
        elif op == 4:
            s = f"toggle {operando()}"
            t(3)
        elif op == 0x19:
            s = f"goto {t(14) - 22}"
        elif op == 0x0E:
            n = t(8)
            s = f"gosub #{n} {t(14) - 22}"
        elif op == 0x1B:
            s = "return"
        elif op == 0x0D:
            s = "end"
            t(min(1, bits - p))
        elif op in (0x0B, 0x0C):
            direccion = operando()
            valor = operando() if op == 0x0C else f"-> v{t(7):#04x}"
            marca = str(t(1))
            if marca == "1":
                marca += str(t(1))
            s = f"{'read' if op == 0x0B else 'write'} {direccion} {valor} marca {marca}"
        elif op == 0x0A:
            origen = operando()
            s = f"let v{t(7):#04x} = {origen}"
        elif op == 0x1A and flujo[p:p + 4] == "0000":
            t(4)
            clave, destinos = operando(), [t(14) - 22]
            while t(1):
                destinos.append(t(14) - 22)
            s = f"on {clave} goto {destinos}"
        else:
            yield inicio, f"op {op:05b}: resto {flujo[p:]}"
            return
        yield inicio, s


if __name__ == "__main__":
    todos = {v["nombre"]: v for v in json.loads((Path(__file__).parent / "variantes.json").read_text(encoding="utf-8"))}
    for nombre in sys.argv[1:]:
        v = todos[nombre]
        print(f"== {nombre}: {v['fuente']!r}")
        for pos, s in desensamblar(v["palabras"], v["bits"]):
            print(f"  {pos:4} {s}")
