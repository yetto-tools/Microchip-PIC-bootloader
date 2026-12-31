# Graba un programa y muestra lo que envía por sertxd durante unos segundos.
param([string]$Programa, [string]$Port = 'COM7', [int]$Segundos = 10)
$tmp = Join-Path $env:TEMP 'medir_serie'
New-Item -ItemType Directory -Force $tmp | Out-Null
Copy-Item (Join-Path $PSScriptRoot "programas\$Programa.bas") $tmp
Set-Location $tmp
$log = & 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe' "-c$Port" "$Programa.bas" 2>&1 | Out-String
if ($log -notmatch 'PASS') { $log; exit 1 }
$sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One'); $sp.Open()
$t = [Diagnostics.Stopwatch]::StartNew(); $x = ''
while ($t.Elapsed.TotalSeconds -lt $Segundos) { $x += $sp.ReadExisting(); Start-Sleep -Milliseconds 20 }
$sp.Close()
$x -replace '\r', '' -replace '[^ -~\n]', '?'
