# Descarga un programa de pruebas al chip (20M2 original o PIC16F1829) y compara
# lo que envía por sertxd con el .esperado del mismo nombre. REEMPLAZA el
# programa que tenga el chip.
#
#   ./pruebas/comparar.ps1 -Port COM7                 # los que tienen .esperado
#   ./pruebas/comparar.ps1 -Port COM7 -Programa blink # solo descarga
param(
    [Parameter(Mandatory)][string]$Port,
    [string]$Programa,
    [string]$Compilador = 'C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe'
)
$ErrorActionPreference = 'Stop'
$dir = Join-Path $PSScriptRoot 'programas'
$nombres = if ($Programa) { @($Programa) } else {
    Get-ChildItem $dir -Filter *.esperado | ForEach-Object BaseName | Sort-Object   # table antes que table_*
}
$fallos = 0
foreach ($n in $nombres) {
    $tmp = New-TemporaryFile
    $p = Start-Process $Compilador -ArgumentList "-c$Port", "$n.bas" -WorkingDirectory $dir `
        -NoNewWindow -PassThru -RedirectStandardOutput $tmp
    if (-not $p.WaitForExit(90000)) { $p.Kill() }
    $log = Get-Content $tmp -Raw
    Remove-Item $tmp
    if ($log -notmatch 'PASS - programmed') { "$n : FALLO al descargar`n$log"; $fallos++; continue }

    $archivo = Join-Path $dir "$n.esperado"
    if (-not (Test-Path $archivo)) { "$n : descargado (se comprueba mirando los LED)"; continue }
    $esperado = @(Get-Content $archivo)
    $sp = [IO.Ports.SerialPort]::new($Port, 4800, 'None', 8, 'One')
    $sp.ReadTimeout = 10000
    try {
        $sp.Open()
        $leido = @($esperado | ForEach-Object { $sp.ReadLine().TrimEnd("`r") })
    } catch { $leido = @("sin respuesta: $($_.Exception.Message)") }
    finally { if ($sp.IsOpen) { $sp.Close() } }

    if (($leido -join "`n") -ceq ($esperado -join "`n")) { "$n : IGUAL" }
    else { $fallos++; "$n : DISTINTO"; "  esperado: $esperado"; "  leído:    $leido" }
}
exit [int]($fallos -gt 0)
