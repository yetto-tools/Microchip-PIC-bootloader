"""serrxd en el chip: descarga serrxd.bas, envía tres bytes y comprueba la respuesta.
Con --analizador captura además A (PC -> chip) y B (chip -> PC).
Uso:  python pruebas/probar_serrxd.py ETIQUETA [--chip COM7] [--analizador COM4]
REEMPLAZA el programa del chip."""
import argparse
import subprocess
import tempfile
from pathlib import Path

AQUI = Path(__file__).resolve().parent
COMPILADOR = r"C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe"

PS = r'''
param($chip, $analizador, $vcd, $dir, $comp, $captura)
$out = & { Push-Location $dir; & $comp "-c$chip" serrxd.bas 2>&1 | Out-String; Pop-Location }
if ($out -notmatch 'PASS - programmed') { "FALLO al descargar: $out"; exit 1 }
$sp = [IO.Ports.SerialPort]::new($chip, 4800, 'None', 8, 'One'); $sp.ReadTimeout = 10000
$sp.Open()
if ($analizador) {
    $ana = Start-Process pwsh -ArgumentList "-NoProfile","-File","`"$captura`"","-Port",$analizador,"-Seconds","15","-Output","`"$vcd`"" -PassThru -NoNewWindow -RedirectStandardOutput "$vcd.log"
}
$fallos = 0
try {
    $sp.ReadLine().Trim()
    foreach ($b in 0x5A, 0x55, 0xC8) {
        Start-Sleep -Milliseconds 500
        $sp.Write([byte[]]@($b), 0, 1)
        $r = $sp.ReadLine().Trim()
        "enviado $b -> $r"
        if ($r -ne "recibido $b") { $fallos++ }
    }
} catch { "sin respuesta: $($_.Exception.Message)"; $fallos++ }
$sp.Close()
if ($ana) { $ana.WaitForExit() }
if ($fallos) { "FALLA" } else { "CORRECTO" }
exit $fallos
'''

p = argparse.ArgumentParser()
p.add_argument("etiqueta")
p.add_argument("--chip", default="COM7")
p.add_argument("--analizador", default="")
a = p.parse_args()
tmp = Path(tempfile.mkdtemp())
vcd = tmp / f"serrxd-{a.etiqueta}.vcd"
guion = tmp / "serrxd.ps1"
guion.write_text(PS, encoding="utf-8-sig")
r = subprocess.run(["pwsh", "-NoProfile", "-File", str(guion), a.chip, a.analizador, str(vcd),
                    str(AQUI / "programas"), COMPILADOR, str(AQUI.parent / "analyzer/capture.ps1")], timeout=120)
if a.analizador:
    print("captura:", vcd)
raise SystemExit(r.returncode)
