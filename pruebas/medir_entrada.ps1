# Graba pulsos_entrada.bas y le envía los pulsos que pide. REEMPLAZA el programa.
#   ./pruebas/medir_entrada.ps1 -Port COM7
param([Parameter(Mandatory)][string]$Port,
    [string]$Compilador = 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe')
$ErrorActionPreference = 'Stop'
Push-Location (Join-Path $PSScriptRoot 'programas')
$log = & $Compilador "-c$Port" pulsos_entrada.bas 2>&1 | Out-String
Remove-Item *.err -ErrorAction Ignore
Pop-Location
if ($log -notmatch 'PASS - programmed') { throw "No descargó:`n$log" }

$sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One')
$sp.Open()
$t = [Diagnostics.Stopwatch]::StartNew()
$linea = ''
while ($t.Elapsed.TotalSeconds -lt 40) {
    if (-not $sp.BytesToRead) { Start-Sleep -Milliseconds 2; continue }
    $c = [char]$sp.ReadByte()
    if ($c -ne "`n") { if ($c -ne "`r") { $linea += $c }; continue }
    '{0,6:n2}  {1}' -f $t.Elapsed.TotalSeconds, $linea
    $envio = switch ($linea) {
        '?1' { @{ baud = 4800; bytes = [byte[]](0) } }
        '?2' { @{ baud = 4800; bytes = [byte[]](255) } }
        '?3' { @{ baud = 4800; bytes = [byte[]](0, 0) } }
        '?4' { @{ baud = 600; bytes = [byte[]](0) } }
        '?6' { @{ baud = 4800; bytes = [byte[]](0); veces = 10 } }
    }
    if ($envio) {
        Start-Sleep -Milliseconds 300
        $sp.BaudRate = $envio.baud
        foreach ($i in 1..($envio.veces ?? 1)) {
            $sp.Write($envio.bytes, 0, $envio.bytes.Length)
            Start-Sleep -Milliseconds 60
        }
        $sp.BaudRate = 4800
    }
    $linea = ''
}
$sp.Close()
