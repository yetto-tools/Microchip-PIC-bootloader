"""Descarga serie.bas, envía casos a serin, lee sertxd (COM7) y captura serout (analizador, canal B).
Uso desde la raíz del repo:  python pruebas/probar_serie.py ETIQUETA [--sin-grabar] (cableado: diagramas/serie.html)"""
import os
import subprocess
import sys
import tempfile
import time
from pathlib import Path

import ctypes

sys.path.insert(0, "analyzer")
sys.path.insert(0, "pruebas")
sys.dont_write_bytecode = True
from decode import decode, load  # noqa: E402

COMPILADOR = r"C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe"

PS = r'''
param($vcd, $bas, $dir, $comp, $grabar)
$ana = Start-Process pwsh -ArgumentList "-NoProfile","-File","analyzer\capture.ps1","-Port","COM4","-Seconds","45","-Output",$vcd -PassThru -NoNewWindow -RedirectStandardOutput "$vcd.log"
Start-Sleep -Seconds 2
if ($grabar -eq 'si') {
$out = & { Push-Location $dir; & $comp -cCOM7 $bas 2>&1 | Out-String; Pop-Location }
if ($out -notmatch 'PASS - programmed') { "FALLO al descargar: $out"; $ana.WaitForExit(); exit 1 }
}
$sp = [IO.Ports.SerialPort]::new('COM7', 4800, 'None', 8, 'One'); $sp.Open()
$script:txt = ''
function Wait-Read($ms) { $f = (Get-Date).AddMilliseconds($ms); while ((Get-Date) -lt $f) { Start-Sleep -Milliseconds 50; $script:txt += $sp.ReadExisting() } }
function Send-Case($nombre, [string[]]$trozos, $pausa) {
    $script:txt = ''
    for ($i = 0; $i -lt $trozos.Count; $i++) { if ($i) { Wait-Read $pausa }; $sp.Write($trozos[$i]) }
    Wait-Read 800
    "$nombre -> " + (($script:txt -split "`r?`n" | Where-Object { $_ }) -join ' | ')
}
Wait-Read 5000
"arranque -> " + (($script:txt -split "`r?`n" | Where-Object { $_ }) -join ' | ')
Send-Case 'simple AZ123' @("AZ123`r") 0
Send-Case 'ruido antes xxAQ45' @("xxAQ45`r") 0
Send-Case 'calificador repetido AAR7' @("AAR7`r") 0
Send-Case 'dos veces seguidas' @("AB1`rAC2`r") 0
Send-Case 'bytes cada 2 s (A, B, 5)' @("A","B","5`r") 2000
$script:txt = ''; Wait-Read 7000
"silencio 7 s -> " + (($script:txt -split "`r?`n" | Where-Object { $_ }) -join ' | ')
$sp.Close()
$ana.WaitForExit()
'''

etiqueta = sys.argv[1]
tmp = Path(tempfile.gettempdir())
vcd = tmp / f"serie-{etiqueta}-{os.getpid()}.vcd"
guion = tmp / f"serie-{os.getpid()}.ps1"
guion.write_text(PS, encoding="utf-8-sig")
r = subprocess.run(["pwsh", "-NoProfile", "-File", str(guion), str(vcd), "serie.bas",
                    str(Path("pruebas/programas").resolve()), COMPILADOR,
                    "no" if "--sin-grabar" in sys.argv else "si"], timeout=150)
guion.unlink()
if vcd.exists():
    datos = decode(load(str(vcd))[0]["B"], 1e6 / 4800)
    print("serout en C.2:", repr(bytes(x[1] for x in datos).decode("latin-1")))
    print("errores de trama:", sum(1 for x in datos if not x[2]))
else:
    print("el analizador no capturó:", Path(f"{vcd}.log").read_text(errors="replace")[-300:])
sys.exit(r.returncode)
