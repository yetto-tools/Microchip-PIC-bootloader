"""serin a 2400 baudios. El PC envía y el analizador registra los dos canales:
A = lo que llega a C.1 (punto A) y B = la respuesta por C.2 (serout).
Uso desde la raíz del repo:  python pruebas/probar_serin_2400.py ETIQUETA
Cableado: diagramas/serie-2-cables.svg"""
import subprocess
import sys
import tempfile
from pathlib import Path

sys.path.insert(0, "analyzer")
sys.dont_write_bytecode = True
from decode import decode, load  # noqa: E402

COMPILADOR = r"C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe"

PS = r'''
param($vcd, $dir, $comp)
$out = & { Push-Location $dir; & $comp -cCOM7 serin_2400.bas 2>&1 | Out-String; Pop-Location }
if ($out -notmatch 'PASS - programmed') { "FALLO al descargar: $out"; exit 1 }
Start-Sleep -Seconds 5
$ana = Start-Process pwsh -ArgumentList "-NoProfile","-File","analyzer\capture.ps1","-Port","COM4","-Seconds","40","-Output",$vcd -PassThru -NoNewWindow -RedirectStandardOutput "$vcd.log"
Start-Sleep -Seconds 2
$sp = [IO.Ports.SerialPort]::new('COM7', 2400, 'None', 8, 'One'); $sp.Open()
function Send-Case([string[]]$trozos, $pausa) {
    foreach ($t in $trozos) { $sp.Write($t); Start-Sleep -Milliseconds $pausa }
    Start-Sleep -Milliseconds 1500
}
foreach ($i in 1..2) {
    Send-Case @("A123") 0
    Send-Case @("B45`r") 0
    Send-Case @('A','7','8','9') 100
    Send-Case @('B','3','0','6',"`r") 100
    Send-Case @("AZ45") 0
    Send-Case @("Bx12y") 0
}
$sp.Close()
$ana.WaitForExit()
'''

etiqueta = sys.argv[1]
tmp = Path(tempfile.gettempdir())
vcd = tmp / f"serin2400-{etiqueta}.vcd"
vcd.unlink(missing_ok=True)
vcd.with_suffix(".bin").unlink(missing_ok=True)   # capture.ps1 no sobrescribe
guion = tmp / "serin2400.ps1"
guion.write_text(PS, encoding="utf-8-sig")
r = subprocess.run(["pwsh", "-NoProfile", "-File", str(guion), str(vcd),
                    str(Path("pruebas/programas").resolve()), COMPILADOR], timeout=150)
if r.returncode or not vcd.exists():
    sys.exit("sin captura")
canales = load(str(vcd))[0]
grupos = []                     # [inicio, canal, bytes, errores de trama]
for canal in "AB":
    fin = None
    for x in decode(canales[canal], 1e6 / 2400):
        if fin is None or x[0] - fin > 60000 + (240000 if canal == "A" else 0):
            grupos.append([x[0], canal, bytearray(), 0])
        fin = x[0]
        grupos[-1][2].append(x[1])
        grupos[-1][3] += not x[2]
for t, canal, datos, malos in sorted(grupos):
    print(f"{t / 1e6:7.2f}s", "PC   " if canal == "A" else "  chip",
          repr(bytes(datos).decode("latin-1")), f"({malos} errores de trama)" if malos else "")
