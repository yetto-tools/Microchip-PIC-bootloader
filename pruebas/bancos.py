"""Busca variables del banco 0 usadas con otro banco seleccionado (movlb)."""
import pathlib, re, sys

ASM = pathlib.Path(__file__).resolve().parent.parent / "firmware" / "asm"
fuentes = [f for f in ASM.iterdir() if f.suffix in (".S", ".inc") and f.name != "sim.inc"]

banco0, dentro = set(), False
for f in fuentes:
    for linea in f.read_text(encoding="utf-8").splitlines():
        if re.match(r"\s*PSECT\s", linea):
            dentro = "udata_bank0" in linea
        elif dentro and (m := re.match(r"(\w+):\s+DS\b", linea)):
            banco0.add(m[1])

malos = 0
for f in fuentes:
    banco = 0
    for n, linea in enumerate(f.read_text(encoding="utf-8").splitlines(), 1):
        texto = linea.split(";")[0]
        if m := re.match(r"(?:\w+:)?\s*movlb\s+(\d+)", texto):
            banco = int(m[1])
        elif re.match(r"\s*(goto|return|retlw|retfie)\b|\s*PSECT\b", texto):
            banco = 0
        elif banco:
            usados = banco0 & set(re.findall(r"\b\w+\b", re.sub(r"^\w+:", "", texto)))
            if usados:
                print(f"{f.name}:{n}: banco {banco}: {linea.strip()}")
                malos += 1
print(f"{malos} usos dudosos")
sys.exit(bool(malos))
