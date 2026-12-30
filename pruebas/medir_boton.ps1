# Graba boton.bas y mantiene C.1 en alto entre «?» y «!». REEMPLAZA el programa.
#   ./pruebas/medir_boton.ps1 -Port COM7
param([Parameter(Mandatory)][string]$Port,
    [string]$Compilador = 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot 'programas')
$log = & $Compilador "-c$Port" boton.bas 2>&1 | Out-String
Remove-Item *.err -ErrorAction Ignore
Pop-Location
if ($log -notmatch 'PASS - programmed') { throw "No descargó:`n$log" }

$sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One')
$sp.Open()
$t = [Diagnostics.Stopwatch]::StartNew()
$linea = ''
while ($t.Elapsed.TotalSeconds -lt 30) {
    if (-not $sp.BytesToRead) { Start-Sleep -Milliseconds 2; continue }
    $c = [char]$sp.ReadByte()
    if ($c -ne "`n") { if ($c -ne "`r") { $linea += $c }; continue }
    $linea
    if ($linea.EndsWith('?')) { $sp.BreakState = $true }
    if ($linea -eq '!') { $sp.BreakState = $false }
    $linea = ''
}
$sp.Close()
