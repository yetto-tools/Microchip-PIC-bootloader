"""Prueba de extremo a extremo del cargador en ensamblador, sin chip.

Emula el PIC16F1829 ejecutando build/asm20m2.hex, hace de PICAXE Editor por la
línea serie (descarga como en PROTOCOLO.md) y compara lo que el programa envía
por sertxd. No sustituye a la prueba en el chip: los tiempos de Flash y EEPROM
son aproximados.

Uso:  python pruebas/emu_asm.py [nombre ...]
"""
import json
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent / "firmware/asm"))
import build    # noqa: E402

BIT = 833           # ticks de 0,25 us a 4800 baudios
MS = 4000
SLOT0 = 0x1440


def leer_hex(ruta):
    flash, alto = [0x3FFF] * 8192, 0
    for linea in ruta.read_text().split():
        d = bytes.fromhex(linea[1:])
        n, dir_, tipo = d[0], d[1] << 8 | d[2], d[3]
        if tipo == 4:
            alto = (d[4] << 8 | d[5]) << 16
        elif tipo == 0:
            for i in range(0, n, 2):
                a = (alto + dir_ + i) // 2
                if a < 8192:
                    flash[a] = (d[4 + i] | d[5 + i] << 8) & 0x3FFF
    return flash


class Pic:
    def __init__(self, flash):
        self.flash, self.ee = list(flash), [0xFF] * 256
        self.t = 0                  # tiempo en ticks de 0,25 us
        self.rx = []                # flancos pendientes de RA5: (t, nivel)
        self.rx_nivel = 0
        self.tx = []                # flancos de RA0: (t, nivel)
        self.lat_cambios = 0
        self.ee_libre = 0
        self.dormido = 0
        self.bucle, self.msT, self.vuelta = set(), 0, 0
        self.reset()

    def reset(self):
        self.ram = bytearray(32 * 128)
        self.common = bytearray(16)
        self.pc = self.w = self.status = self.bsr = self.pclath = 0
        self.fsr = [0, 0]
        self.pila = []
        self.latch = {}
        self.ram[0x8C] = self.ram[0x8D] = self.ram[0x8E] = 0xFF
        self.ram[0x95] = 0xFF
        self.sombra = None
        self.t0 = 0

    # --- memoria ---
    def get(self, a):
        """a = dirección de datos tradicional (banco*128 + desplazamiento)."""
        o, banco = a & 0x7F, a >> 7
        if o == 11:                 # INTCON, igual en todos los bancos
            return self.ram[0x0B]
        if o >= 0x70:
            return self.common[o - 0x70]
        if o < 12:
            if o in (0, 1):
                return self.leer_fsr(o)
            return (self.pc & 0xFF if o == 2 else self.status if o == 3 else
                    self.fsr[0] & 0xFF if o == 4 else self.fsr[0] >> 8 if o == 5 else
                    self.fsr[1] & 0xFF if o == 6 else self.fsr[1] >> 8 if o == 7 else
                    self.bsr if o == 8 else self.w if o == 9 else self.pclath if o == 10 else 0)
        if banco == 0:
            if o == 0x0C:       # PORTA: RA5 es la línea de descarga
                while self.rx and self.rx[0][0] <= self.t:
                    self.rx_nivel = self.rx.pop(0)[1]
                return (self.ram[0x10C] & ~0x20) | (self.rx_nivel << 5)
            if o in (0x0D, 0x0E):
                return self.ram[0x100 + o]
            if o in (0x16, 0x17):
                t1 = self.t & 0xFFFF
                return t1 & 0xFF if o == 0x16 else t1 >> 8
        if a == 0x9A:
            return 0x40             # OSCSTAT: PLL lista
        return self.ram[a]

    def put(self, a, v):
        o, banco = a & 0x7F, a >> 7
        v &= 0xFF
        if o >= 0x70:
            self.common[o - 0x70] = v
        elif o < 12:
            if o in (0, 1):
                self.escribir_fsr(o, v)
            elif o == 2:
                self.pc = (self.pclath << 8 | v) & 0x1FFF
            elif o == 3:
                self.status = v & 7
            elif o in (4, 6):
                i = (o - 4) // 2
                self.fsr[i] = self.fsr[i] & 0xFF00 | v
            elif o in (5, 7):
                i = (o - 5) // 2
                self.fsr[i] = self.fsr[i] & 0xFF | v << 8
            elif o == 8:
                self.bsr = v & 0x1F
            elif o == 9:
                self.w = v
            elif o == 10:
                self.pclath = v & 0x7F
            elif o == 11:
                self.ram[0x0B] = v
        elif a in (0x10C, 0x10D, 0x10E):
            if a == 0x10C and (v ^ self.ram[a]) & 1:
                self.tx.append((self.t, v & 1))
            self.ram[a] = v
        elif a == 0x9D:             # ADCON0: la conversión termina al momento
            if v & 2:
                canal = v >> 2 & 0x1F
                self.ram[0x9B], self.ram[0x9C] = canal, 0
            self.ram[a] = v & ~2
        elif a == 0x195:            # EECON1
            self.eecon1(v)
        else:
            self.ram[a] = v

    def eecon1(self, v):
        dir_ = self.ram[0x191] | self.ram[0x192] << 8
        flash, datos = v & 0x80, self.ram[0x193] | self.ram[0x194] << 8
        if v & 1:                   # RD
            x = self.flash[dir_ & 0x1FFF] if flash else self.ee[dir_ & 0xFF]
            self.ram[0x193], self.ram[0x194] = x & 0xFF, x >> 8 & 0x3F
        if v & 2 and v & 4:         # WR
            if not flash:
                self.ee[dir_ & 0xFF] = datos & 0xFF
                self.ee_libre = self.t + 5 * MS
                v |= 2
            else:
                fila = dir_ & ~31
                if v & 0x10:        # FREE
                    self.flash[fila:fila + 32] = [0x3FFF] * 32
                    self.t += 2 * MS
                else:
                    self.latch[dir_ & 31] = datos & 0x3FFF
                    if not v & 0x20:
                        for i, x in self.latch.items():
                            self.flash[fila + i] &= x
                        self.latch = {}
                        self.t += 2 * MS
                v &= ~(2 | 0x10)
        self.ram[0x195] = v & ~1

    def lineal(self, f):
        if 0x2000 <= f < 0x29B0:
            banco, o = divmod(f - 0x2000, 80)
            return banco * 128 + 0x20 + o
        return f & 0xFFF

    def leer_fsr(self, i):
        f = self.fsr[i]
        if f >= 0x8000:
            return self.flash[f & 0x1FFF] & 0xFF
        return self.get(self.lineal(f))

    def escribir_fsr(self, i, v):
        self.put(self.lineal(self.fsr[i]), v)

    # --- CPU ---
    def timer0(self):
        opc = self.ram[0x95]
        ps = 1 if opc & 8 else 2 << (opc & 7)
        while self.t - self.t0 >= ps:
            self.t0 += ps
            self.ram[0x15] = self.ram[0x15] + 1 & 0xFF
            if not self.ram[0x15]:
                self.ram[0x0B] |= 4
        if self.ram[0x0B] & 0xA4 == 0xA4:       # GIE, TMR0IE y TMR0IF
            self.sombra = (self.w, self.status, self.bsr, self.pclath, list(self.fsr))
            self.pila.append(self.pc)
            self.pc = 4
            self.ram[0x0B] &= ~0x80

    def paso(self):
        self.timer0()
        op = self.flash[self.pc]
        self.pc += 1
        self.t += 1
        if self.ee_libre and self.t >= self.ee_libre:
            self.ram[0x195] &= ~2
            self.ee_libre = 0
        grupo = op >> 12
        if grupo == 0:
            sub, d, f = op >> 8 & 0xF, op >> 7 & 1, op & 0x7F
            a = f if f >= 0x70 else (self.bsr << 7 | f) if f >= 12 else f
            if sub == 0:
                if d:
                    self.put(a, self.w)             # movwf
                elif op == 0x0063:                  # sleep: solo con watchdog
                    if self.ram[0x97] & 1:
                        self.dormido += 32 << (self.ram[0x97] >> 1 & 31)    # en ciclos de 31 kHz
                elif op == 0x0001:
                    self.reset()
                elif op == 0x0008:
                    self.pc = self.pila.pop()
                elif op == 0x0009:                  # retfie
                    self.pc = self.pila.pop()
                    self.w, self.status, self.bsr, self.pclath, self.fsr = self.sombra
                    self.ram[0x0B] |= 0x80
                elif op == 0x000A:                  # callw
                    self.pila.append(self.pc)
                    self.pc = self.pclath << 8 | self.w
                elif op == 0x000B:                  # brw
                    self.pc += self.w
                    self.t += 1
                elif 0x10 <= op <= 0x1F:            # moviw/movwi ++/--
                    n, modo = op >> 2 & 1, op & 3
                    if modo == 0:
                        self.fsr[n] = self.fsr[n] + 1 & 0xFFFF
                    elif modo == 1:
                        self.fsr[n] = self.fsr[n] - 1 & 0xFFFF
                    if op & 8:
                        self.escribir_fsr(n, self.w)
                    else:
                        self.w = self.leer_fsr(n)
                        self.z(self.w)
                    if modo == 2:
                        self.fsr[n] = self.fsr[n] + 1 & 0xFFFF
                    elif modo == 3:
                        self.fsr[n] = self.fsr[n] - 1 & 0xFFFF
                elif 0x20 <= op <= 0x3F:            # movlb
                    self.bsr = op & 0x1F
                return
            if sub == 1:                            # clrf / clrw
                if d:
                    self.put(a, 0)
                else:
                    self.w = 0
                self.status |= 4
                return
            x = self.get(a)
            if sub == 2:
                r = self.resta(x, self.w, 1)
            elif sub == 3:
                r = x - 1 & 0xFF
                self.z(r)
            elif sub == 4:
                r = x | self.w
                self.z(r)
            elif sub == 5:
                r = x & self.w
                self.z(r)
            elif sub == 6:
                r = x ^ self.w
                self.z(r)
            elif sub == 7:
                r = self.suma(x, self.w, 0)
            elif sub == 8:
                r = x
                self.z(r)
            elif sub == 9:
                r = x ^ 0xFF
                self.z(r)
            elif sub == 10:
                r = x + 1 & 0xFF
                self.z(r)
            elif sub in (11, 15):                   # decfsz / incfsz
                r = x + (-1 if sub == 11 else 1) & 0xFF
                if not r:
                    self.pc += 1
                    self.t += 1
            elif sub == 12:                         # rrf
                r = x >> 1 | (self.status & 1) << 7
                self.c(x & 1)
            elif sub == 13:                         # rlf
                r = x << 1 & 0xFF | self.status & 1
                self.c(x >> 7)
            else:                                   # swapf
                r = x << 4 & 0xFF | x >> 4
            if d:
                self.put(a, r)
            else:
                self.w = r
        elif grupo == 1:                            # bcf bsf btfsc btfss
            tipo, b, f = op >> 10 & 3, op >> 7 & 7, op & 0x7F
            a = f if f >= 0x70 else (self.bsr << 7 | f) if f >= 12 else f
            x = self.get(a)
            if tipo == 0:
                self.put(a, x & ~(1 << b))
            elif tipo == 1:
                self.put(a, x | 1 << b)
            elif (x >> b & 1) == tipo - 2:
                self.pc += 1
                self.t += 1
        elif grupo == 2:                            # call / goto
            destino = op & 0x7FF | (self.pclath & 0x78) << 8
            if not op & 0x800:
                self.pila.append(self.pc)
                assert len(self.pila) <= 16, "pila de hardware llena"
            self.pc = destino
            self.t += 1
        else:
            cual, k = op >> 8 & 0xF, op & 0xFF
            if cual == 0:
                self.w = k
            elif cual == 1:
                if op & 0x80:
                    self.pclath = op & 0x7F         # movlp
                else:                               # addfsr
                    n = op >> 6 & 1
                    self.fsr[n] = self.fsr[n] + ((op & 0x3F ^ 0x20) - 0x20) & 0xFFFF
            elif cual in (2, 3):                    # bra
                self.pc += (op & 0x1FF ^ 0x100) - 0x100
                self.t += 1
            elif cual == 4:                         # retlw
                self.w = k
                self.pc = self.pila.pop()
                self.t += 1
            elif cual == 5:                         # lslf
                self.rota(op, lambda x: (x << 1 & 0xFF, x >> 7))
            elif cual == 6:                         # lsrf
                self.rota(op, lambda x: (x >> 1, x & 1))
            elif cual == 7:                         # asrf
                self.rota(op, lambda x: (x >> 1 | x & 0x80, x & 1))
            elif cual == 8:
                self.w |= k
                self.z(self.w)
            elif cual == 9:
                self.w &= k
                self.z(self.w)
            elif cual == 10:
                self.w ^= k
                self.z(self.w)
            elif cual == 11:                        # subwfb
                self.archivo(op, lambda x: self.resta(x, self.w, self.status & 1))
            elif cual == 12:
                self.w = self.resta(k, self.w, 1)
            elif cual == 13:                        # addwfc
                self.archivo(op, lambda x: self.suma(x, self.w, self.status & 1))
            else:
                self.w = self.suma(k, self.w, 0)

    def archivo(self, op, f_):
        d, f = op >> 7 & 1, op & 0x7F
        a = f if f >= 0x70 else (self.bsr << 7 | f) if f >= 12 else f
        r = f_(self.get(a))
        if d:
            self.put(a, r)
        else:
            self.w = r

    def rota(self, op, f_):
        def hacer(x):
            r, c = f_(x)
            self.c(c)
            self.z(r)
            return r
        self.archivo(op, hacer)

    def z(self, r):
        self.status = self.status & ~4 | (4 if not r else 0)

    def c(self, v):
        self.status = self.status & ~1 | v

    def suma(self, a, b, acarreo):
        r = a + b + acarreo
        self.c(r >> 8)
        self.z(r & 0xFF)
        return r & 0xFF

    def resta(self, a, b, sin_prestamo):
        return self.suma(a, b ^ 0xFF, sin_prestamo)

    # --- el PC al otro lado del cable ---
    def correr(self, hasta, fin=None):
        while self.t < hasta:
            for _ in range(200):
                self.paso()
                if self.pc in self.bucle:
                    self.saltar_espera()
            if fin and fin():
                return True
        return False

    def saltar_espera(self):
        """Una vuelta corta del bucle principal es que todo está en pausa:
        adelanta el reloj hasta el milisegundo siguiente."""
        if self.t - self.vuelta < 200:
            falta = ((self.ram[self.msT] | self.ram[self.msT + 1] << 8) - self.t) & 0xFFFF
            if falta < MS and (not self.rx or self.rx[0][0] > self.t + falta):
                self.t += falta
        self.vuelta = self.t

    def enviar(self, byte, desde):
        """Byte invertido hacia RA5; devuelve cuándo termina."""
        self.rx.append((desde, 1))
        for i in range(8):
            self.rx.append((desde + BIT * (i + 1), 0 if byte >> i & 1 else 1))
        self.rx.append((desde + BIT * 9, 0))
        return desde + BIT * 10

    def recibidos(self, desde=0):
        """Bytes que el chip ha enviado por RA0 a partir del flanco dado."""
        f = self.tx
        bytes_, i = [], 0
        while i < len(f):
            t0, nivel = f[i]
            if not nivel:
                i += 1
                continue
            if t0 + BIT * 19 // 2 > self.t:
                break
            v, j, n = 0, i, 1
            for b in range(8):
                muestra = t0 + BIT * (2 * b + 3) // 2
                while j + 1 < len(f) and f[j + 1][0] <= muestra:
                    j += 1
                n = f[j][1]
                v |= (0 if n else 1) << b
            if t0 >= desde:
                bytes_.append(v)
            fin = t0 + BIT * 9
            while i < len(f) and f[i][0] <= fin:
                i += 1
        return bytes(bytes_)


def descargar(pic, envio):
    """envio = todo lo que manda el PC, desde AA (slot 0) o A8 (slot 1)."""
    marca_saludo = pic.t
    pic.rx.append((pic.t + 100 * MS, 1))        # el editor busca el chip
    visto = lambda: pic.recibidos(marca_saludo + 100 * MS)
    assert pic.correr(pic.t + 3000 * MS, lambda: b"\xF0" * 64 + b"\xA5\x8A" in visto()), "no hay saludo"
    pic.rx.append((pic.t + MS, 0))
    t = pic.enviar(envio[0], pic.t + 5 * MS)
    t = pic.enviar(envio[1], t + MS)            # N bloques extra
    cuerpo = envio[2:-1] if envio[0] == 0xAA else envio[2:]
    marca = t
    for n, byte in enumerate(cuerpo):
        pic.enviar(byte, max(t, pic.t) + 7 * MS)    # la EEPROM tarda 5 ms
        antes = len(pic.tx)
        assert pic.correr(pic.t + 100 * MS, lambda: len(pic.recibidos(marca)) >= 1), f"sin eco en el byte {n}"
        eco = pic.recibidos(marca)[0]
        assert eco == byte, f"eco {eco:#04x} en el byte {n}, iba {byte:#04x}"
        marca = t = pic.t + BIT
    if envio[0] == 0xAA:
        pic.enviar(0x69, pic.t + 2 * BIT)
    fin = pic.t + 12 * BIT
    pic.correr(fin)
    return fin


def imagen_de(caso):
    palabras = list(caso["palabras"])
    for i, w in caso.get("cola", []):
        palabras.extend([0] * (i + 1 - len(palabras)))
        palabras[i] = w
    img = [caso.get("tareas", 0)]
    for w in palabras:
        img += [w >> 8, w & 0xFF]
    assert len(img) <= 512, "programa de más de una página"
    return img + [0] * (512 - len(img))


def slots(hexa, simbolos):
    """Las dos descargas capturadas al 20M2 (capturar_slot.py) deben dar la misma
    salida que en él: variables compartidas, una table por slot y EEPROM común."""
    capturas = json.loads((HERE / "capturas/slots.json").read_text())
    pic = nuevo(hexa, simbolos)
    pic.correr(50 * MS)
    descargar(pic, bytes.fromhex(capturas["datos0"]["pc"]))
    marca = descargar(pic, bytes.fromhex(capturas["datos1"]["pc"]))
    esperada = b"s1 0 22 77\r\ns0 1 11 77\r\ns1 2 22 77\r\ns0 3 11 77\r\n"
    pic.correr(pic.t + 40000 * MS, lambda: len(pic.recibidos(marca)) >= len(esperada))
    salida = pic.recibidos(marca)[:len(esperada)]
    assert salida == esperada, f"serie {salida!r}"


def nuevo(hexa, simbolos):
    pic = Pic(leer_hex(hexa))
    pic.bucle = {simbolos["mn_loop"], simbolos["wr_loop"]}
    pic.msT = simbolos["msT"]
    return pic


def normal(hexa, simbolos, caso):
    pic = nuevo(hexa, simbolos)
    esperada = caso["espera"]["serie"].encode("latin-1")
    pic.correr(50 * MS)
    marca = descargar(pic, bytes([0xAA, 0] + imagen_de(caso) + [10, 20, 30] + [0] * 253 + [0x69]))
    todo = lambda: pic.recibidos(marca)
    pic.correr(pic.t + 40000 * MS, lambda: len(todo()) >= len(esperada) and esperada)
    vistos = [pic.get(0xA0 + k) if k < 80 else 0 for k in map(int, caso["espera"]["vars"])]
    assert vistos == list(caso["espera"]["vars"].values()), f"variables {vistos}"
    salida = todo()[:len(esperada)]
    pic.correr(pic.t + 20 * MS)                  # la última fila tarda en escribirse
    guardado = pic.flash[SLOT0:SLOT0 + len(caso["palabras"])]
    assert guardado == caso["palabras"], "la Flash no tiene el programa"
    assert salida == esperada, f"serie {salida!r} / {esperada!r}"


def main():
    hexa = build.ensamblar()
    casos = {c["nombre"]: c for c in json.loads((HERE / "variantes.json").read_text(encoding="utf-8"))}
    simbolos = {p[0]: int(p[1], 16) for p in
                (l.split() for l in hexa.with_suffix(".sym").read_text().splitlines())
                if len(p) > 1 and p[0] in ("mn_loop", "msT", "wr_loop")}
    nombres = sys.argv[1:] or ["v1", "v10", "t1", "q1", "slots"]
    fallos = 0
    for nombre in nombres:
        try:
            if nombre == "slots":
                slots(hexa, simbolos)
            else:
                normal(hexa, simbolos, casos[nombre])
            print(f"bien  {nombre}")
        except AssertionError as e:
            fallos += 1
            print(f"FALLO {nombre}: {e}")
    print(f"{len(nombres)} programas, {fallos} fallos")
    return 1 if fallos else 0


if __name__ == "__main__":
    sys.exit(main())
