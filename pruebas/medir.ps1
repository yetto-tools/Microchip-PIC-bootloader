# Descarga un programa que escribe letras sueltas y muestra cuánto pasa entre
# una y la siguiente, en segundos. REEMPLAZA el programa del chip.
#
#   ./pruebas/medir.ps1 -Port COM7 -Programa velocidad -Letras ABCDEFA
param(
    [Parameter(Mandatory)][string]$Port,
    [Parameter(Mandatory)][string]$Programa,
    [Parameter(Mandatory)][string]$Letras,
    [string]$Compilador = 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe'
)
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot 'programas')
$log = & $Compilador "-c$Port" "$Programa.bas" 2>&1 | Out-String
Pop-Location
if ($log -notmatch 'PASS - programmed') { throw "No descargó:`n$log" }

$sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One')
$sp.Open()
$t = [Diagnostics.Stopwatch]::StartNew()
$marcas = @()
while ($marcas.Count -lt $Letras.Length -and $t.Elapsed.TotalSeconds -lt 240) {
    if ($sp.BytesToRead) {
        $c = [string][char]$sp.ReadByte()
        if ($c -ceq [string]$Letras[$marcas.Count]) { $marcas += $t.Elapsed.TotalSeconds }
    } else { Start-Sleep -Milliseconds 1 }
}
$sp.Close()
if ($marcas.Count -lt $Letras.Length) { "solo llegaron $($marcas.Count) letras" }
for ($i = 1; $i -lt $marcas.Count; $i++) { '{0}: {1:F2} s' -f $Letras[$i], ($marcas[$i] - $marcas[$i - 1]) }
