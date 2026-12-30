# Graba setint.bas y mueve C.1 según las líneas que recibe. REEMPLAZA el programa.
#   ./pruebas/medir_setint.ps1 -Port COM7
param([Parameter(Mandatory)][string]$Port,
    [string]$Compilador = 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot 'programas')
$log = & $Compilador "-c$Port" setint.bas 2>&1 | Out-String
Remove-Item *.err -ErrorAction Ignore
Pop-Location
if ($log -notmatch 'PASS - programmed') { throw "No descargó:`n$log" }

$sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One')
$sp.Open()
$t = [Diagnostics.Stopwatch]::StartNew()
$linea = ''; $subir = $null; $cero = 0
while ($t.Elapsed.TotalSeconds -lt 15) {
    if ($subir -and $t.ElapsedMilliseconds -ge $subir) { $sp.BreakState = $true; $subir = $null; "  (sube a $([int]($t.ElapsedMilliseconds - $cero)) ms de A)" }
    if (-not $sp.BytesToRead) { Start-Sleep -Milliseconds 1; continue }
    $c = [char]$sp.ReadByte()
    if ($c -ne "`n") { if ($c -ne "`r") { $linea += $c }; continue }
    if ($linea -eq 'A') { $cero = $t.ElapsedMilliseconds; $subir = $cero + 1000 }
    '{0,6} ms  {1}' -f [int]($t.ElapsedMilliseconds - $cero), ($linea -replace '[^ -~]', '?')
    if ($linea -eq 'F') { Start-Sleep -Milliseconds 1000; $sp.BreakState = $false; "  (baja 1000 ms después de F)" }
    $linea = ''
}
$sp.Close()
