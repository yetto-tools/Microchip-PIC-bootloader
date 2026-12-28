"""Decodifica UART invertida (reposo 0, 8N1) de los dos canales de un .vcd.

Uso: python analyzer/decode.py captura.vcd [baudios]
"""
import sys


def load(path):
    t, edges = 0, {"A": [], "B": []}
    for line in open(path):
        line = line.strip()
        if line.startswith("#"):
            t = int(line[1:]) / 1000  # µs
        elif len(line) == 2 and line[0] in "01" and line[1] in edges:
            edges[line[1]].append((t, int(line[0])))
    return edges, t


def decode(edges, bit):
    def level(at):
        value = 0
        for t, v in edges:
            if t > at:
                break
            value = v
        return value

    frames, free = [], 0
    for t, v in edges:
        if v != 1 or t < free:
            continue
        byte = sum((1 - level(t + bit * (1.5 + i))) << i for i in range(8))
        framing_ok = level(t + bit * 9.5) == 0
        frames.append((t, byte, framing_ok))
        free = t + bit * 9.5
    return frames


if __name__ == "__main__":
    edges, end = load(sys.argv[1])
    baud = int(sys.argv[2]) if len(sys.argv) > 2 else 4800
    for name, e in edges.items():
        widths = sorted(b[0] - a[0] for a, b in zip(e[1:], e[2:]))
        print(f"canal {name}: {len(e) - 1} flancos, pulsos más cortos (µs): {[round(w) for w in widths[:5]]}")
    frames = sorted((t, c, b, ok) for c, e in edges.items() for t, b, ok in decode(e, 1e6 / baud))
    print(f"duración {end / 1e6:.1f} s, {len(frames)} bytes a {baud} baudios")
    for t, c, byte, ok in frames:
        who = "PC  ->" if c == "A" else "20M2->"
        char = chr(byte) if 32 <= byte < 127 else "."
        print(f"{t / 1000:10.2f} ms  {who} {byte:02X} {char}{'' if ok else '  (error de trama)'}")
