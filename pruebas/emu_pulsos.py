"""pulsout, pulsin, count, button, sound y pullup en el emulador (emu_asm.py).

No hay compilador de por medio: el programa se arma con los bits capturados y se
pone directamente en la Flash. Con el reloj de 16 MHz una instrucción es un tick
de Timer1 (0,25 us), así que los tiempos del emulador valen como los del chip.

Uso:  python pruebas/emu_pulsos.py
"""
import sys

from emu_asm import SLOT0, build, leer_hex, Pic

C2 = "1011010"                                  # operando pata C.2
FIN = "011011"
BOTON = "11010" "0011" + C2 + "1001" "11000000101" "11000000011" "0100100" "1000" + "0" * 14


def correr(hexa, ordenes, onda=None, ms=100, pata=(0x10E, 0x40), bit=6, cola=""):
    """onda(t) = nivel de RC6 como entrada. Devuelve (pic, flancos escritos en RC6)."""
    class Con(Pic):
        def get(self, a):
            if a == 0x0E and onda:
                return onda(self.t) << bit
            return super().get(a)

        def put(self, a, v):
            if a == pata[0] and (v ^ self.ram[a]) & pata[1]:
                flancos.append(self.t)
            super().put(a, v)

    flancos = []
    bits = "".join(ordenes) + FIN
    palabras = [len(bits) + 24] + [int(bits[i:i + 14].ljust(14, "0"), 2) for i in range(0, len(bits), 14)]
    if cola:                                    # tras el programa (interrupt:)
        todo = bits + cola
        palabras = [len(bits) + 24] + [int(todo[i:i + 14].ljust(14, "0"), 2) for i in range(0, len(todo), 14)]
    pic = Con(leer_hex(hexa))
    pic.flash[SLOT0:SLOT0 + len(palabras)] = palabras
    fin = (ms + 30) * 4000                      # 30 ms de ventana de arranque
    while pic.t < fin:
        pic.paso()
    return pic, flancos


def uart(hexa, ordenes, ms=40):
    """La UART con la salida unida a la entrada y su cola de 2 bytes."""
    enviados, cola, oerr = [], [], [False]

    class Con(Pic):
        def get(self, a):
            if a == 0x11:
                return 0x10 | (0x20 if cola else 0)
            if a == 0x199:
                return cola.pop(0) if cola else 0
            if a == 0x19D:
                return self.ram[a] | (2 if oerr[0] else 0)
            return super().get(a)

        def put(self, a, v):
            if a == 0x19A:
                enviados.append(v & 0xFF)
                if len(cola) < 2:
                    cola.append(v & 0xFF)
                else:
                    oerr[0] = True
                return
            if a == 0x19D and not v & 0x10:
                oerr[0] = False
            super().put(a, v)

    bits = "".join(ordenes) + FIN
    palabras = [len(bits) + 24] + [int(bits[i:i + 14].ljust(14, "0"), 2) for i in range(0, len(bits), 14)]
    pic = Con(leer_hex(hexa))
    pic.flash[SLOT0:SLOT0 + len(palabras)] = palabras
    while pic.t < (ms + 30) * 4000:
        pic.paso()
    return pic, enviados, pic.ram[0x19B] | pic.ram[0x19C] << 8


def b(pic, n):
    return pic.get(0xA0 + n)


def w(pic, n):
    return b(pic, 2 * n) | b(pic, 2 * n + 1) << 8


fallos = 0


def ver(nombre, valor, esperado, margen=0):
    global fallos
    bien = abs(valor - esperado) <= margen
    fallos += not bien
    print(f"{'bien ' if bien else 'FALLO'} {nombre}: {valor} (esperado {esperado} ±{margen})")


def main():
    hexa = build.ensamblar()
    pulsout = "01000" + C2 + "1110000001111101000"
    _, f = correr(hexa, [pulsout], ms=60)
    ver("pulsout 1000: flancos", len(f), 2)
    ver("pulsout 1000: us", (f[1] - f[0]) // 4 if len(f) > 1 else 0, 10000, 100)

    pulsin = "01001" + C2 + "1001" "0110100"           # pulsin C.2,1,w1
    pic, _ = correr(hexa, [pulsin], onda=lambda t: int(t % 20000 < 4936), ms=80)
    ver("pulsin 1234 us", w(pic, 1), 123, 3)
    pic, _ = correr(hexa, [pulsin], onda=lambda t: 0, ms=800)
    ver("pulsin sin señal", w(pic, 1), 0)

    count = "11010" "0110" + C2 + "11001100100" "0110110"  # count C.2,100,w2
    pic, _ = correr(hexa, [count], onda=lambda t: int(t % 2000 < 1000), ms=250)
    ver("count 100 ms a 2 kHz", w(pic, 2), 200, 2)

    pic, _ = correr(hexa, [BOTON, BOTON], onda=lambda t: 1)
    ver("button pulsado dos veces (b2)", b(pic, 2), 4)
    pic, _ = correr(hexa, [BOTON], onda=lambda t: 0)
    ver("button suelto (b2)", b(pic, 2), 0)

    sonido = "10010" + C2 + "11000110010" "11001100100" "0"   # sound C.2,(100,50)
    _, f = correr(hexa, [sonido], ms=1000)
    medios = sorted(y - x for x, y in zip(f, f[1:]))
    ver("sound 100: semiperiodo us", medios[len(medios) // 2] // 4 if medios else 0, 1764, 60)
    ver("sound 50: duración ms", (f[-1] - f[0]) // 4000 if f else 0, 800, 30)

    def tune(vel, *notas):                          # tune C.2,vel,(notas)
        lit = lambda v: "110" f"{v:08b}"
        return ("00011" + C2 + lit(vel) + "1000" +
                "".join(lit(n) + ("1" if i < len(notas) - 1 else "0") for i, n in enumerate(notas)))

    def tonos(f):                                   # (inicio ms, duración ms, medio periodo us)
        g = []
        for t in f:
            if not g or t - g[-1][-1] > 8000:
                g.append([])
            g[-1].append(t)
        return [(x[0] / 4000, (x[-1] - x[0]) / 4000, sorted(b - a for a, b in zip(x, x[1:]))[len(x) // 2] / 4)
                for x in g]

    _, f = correr(hexa, [tune(4, 0x00, 0x49, 0x10, 0x20, 0x0C, 0x80, 0xC0)], ms=3500)
    n = tonos(f)
    ver("tune: tonos (el silencio no suena)", len(n), 6)
    if len(n) == 6:
        for i, (nombre, dura, medio) in enumerate((("do negra", 263, 948), ("la corchea", 132, 568),
                ("do agudo", 263, 474), ("do grave", 263, 1896), ("do redonda", 1053, 948),
                ("do blanca", 527, 948))):
            ver(f"tune {nombre}: ms", round(n[i][1]), dura, 4)
            ver(f"tune {nombre}: semiperiodo us", round(n[i][2]), medio, 2)
        ver("tune: silencio tras la negra ms", round(n[1][0] - n[0][0] - n[0][1]), 33, 3)
        ver("tune: silencio $0C ms", round(n[4][0] - n[3][0] - n[3][1]), 33 + 263 + 33, 6)
    pull = "11111" "11010001101" "1" "1010010"            # WPUB = 2
    pic, _ = correr(hexa, [pull])
    ver("pullup: WPUB", pic.ram[0x20D], 2)
    ver("pullup: WPUA sin tocar", pic.ram[0x20C], 0)
    nap = "11101" "11000000011" "1"                        # nap 3
    pic, _ = correr(hexa, [nap])
    ver("nap 3: ms dormido (31 kHz)", pic.dormido // 31, 132, 2)
    pic, _ = correr(hexa, ["11101" "11000000010" "0"])     # sleep 2
    ver("sleep 2: ms dormido (31 kHz)", pic.dormido // 31, 4228, 20)
    def srv(v, pos=0):                              # servo B.1,v (pos 1: servopos)
        return "11010" "0100" "1001" "110" f"{v:08b}" + str(pos)

    def anchos(f):
        return [(y - x) // 4 for x, y in zip(f[::2], f[1::2])]

    pausa = "01111" "1110000000111110100"           # pause 500
    _, f = correr(hexa, [srv(100), pausa], ms=150, pata=(0x10C, 4))
    altos = sorted(anchos(f))
    periodos = sorted((y - x) // 4 for x, y in zip(f[::2], f[2::2]))
    ver("servo 100: ancho us", altos[len(altos) // 2] if altos else 0, 1000, 12)
    ver("servo: periodo us", periodos[len(periodos) // 2] if periodos else 0, 20050, 60)
    _, f = correr(hexa, [srv(100), srv(200, 1), pausa], ms=150, pata=(0x10C, 4))
    ver("servopos 200: ancho us", anchos(f)[-1] if f else 0, 2000, 12)
    _, f = correr(hexa, [srv(100), pausa, "00001" "1001", pausa], ms=900, pata=(0x10C, 4))   # low B.1
    ver("low para el servo: pulsos", len(f) // 2, 26, 1)
    _, f = correr(hexa, [srv(1), pausa], ms=150, pata=(0x10C, 4))
    ver("servo 1: ancho us", max(anchos(f), default=0), 20, 20)
    # setint %10,%10 : pause 3000 : inc b1 : end : interrupt: inc b2 : return
    def inc(var):
        return "10101" "1001" + var + "0011" "0"

    def setint(no):
        return "11100" "11000000010" "11000000010" + no
    antes = [None, "01111" "111" "0000101110111000", inc("0100011"), "01101111"]
    for no, nivel, nombre in (("0", lambda t: int(t > 2_000_000), "setint en plena pausa"),
                              ("1", lambda t: int(t < 2_000_000), "setint not")):
        antes[0] = setint(no)
        rutina = [inc("0100100"), "11011"]
        cola = "11" + f"{len(''.join(antes)) + 22:014b}"
        pic, _ = correr(hexa, antes + rutina, onda=nivel, ms=900, bit=7, cola=cola)
        ver(f"{nombre}: la rutina (b2)", b(pic, 2), 1)
        ver(f"{nombre}: la pausa se corta (b1)", b(pic, 1), 1)
    # serrxd b1: llega 0x5A a 4800 invertido por la entrada de descarga (RA5)
    srx = "1010010111011101000011111111111111111111111000000000101100001000110011011"[:-len(FIN)]
    niveles = [1] + [1 - (0x5A >> i & 1) for i in range(8)] + [0]

    class Rx(Pic):
        def get(self, a):
            v = super().get(a)
            if a == 0x0C:
                i = int((self.t - 60 * 4000) / (4000000 / 4800))
                v = v & ~0x20 | (niveles[i] << 5 if 0 <= self.t - 60 * 4000 and i < 10 else 0)
            return v

    pic = Rx(leer_hex(hexa))
    bits = srx + FIN
    palabras = [len(bits) + 24] + [int(bits[i:i + 14].ljust(14, "0"), 2) for i in range(0, len(bits), 14)]
    pic.flash[SLOT0:SLOT0 + len(palabras)] = palabras
    while pic.t < 110 * 4000:
        pic.paso()
    ver("serrxd b1", b(pic, 1), 0x5A)

    # puerto serie por hardware en bucle: hsersetup 9600, hserout "ABC", tres hserin
    def clase(c):
        return "11010" + c
    hs = clase("1010") + "11001100111" "1" "1000"
    out = clase("1100") + "1000" + "".join("110" f"{v:08b}" "0" + m for v, m in ((65, "1"), (66, "1"), (67, "0")))
    pic, tx, baud = uart(hexa, [hs, out, clase("1011") + "0100011", clase("1011") + "0100100",
                                clase("1011") + "0100101"])
    ver("hsersetup 9600: divisor", baud, 415)
    ver("hserout: bytes enviados", int.from_bytes(bytes(tx), "big"), 0x414243)
    ver("hserin: primero", b(pic, 1), 65)
    ver("hserin: segundo", b(pic, 2), 66)
    ver("hserin: el tercero se perdió", b(pic, 3), 0)
    print(f"{fallos} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
