# Cableado: diagramas/serie-2-cables.svg
Set-Location (Join-Path $PSScriptRoot "programas")
$out = & "C:\Program Files (x86)\Revolution Education\PICAXE Editor\Compilers\picaxe20m2.exe" -cCOM7 serin_2400.bas 2>&1 | Out-String
if ($out -notmatch 'PASS - programmed') { "FALLO al descargar: $out"; exit 1 }
$sp=[IO.Ports.SerialPort]::new('COM7',4800,'None',8,'One'); $sp.Encoding=[Text.Encoding]::Latin1; $sp.Open()
function Read-For($ms){ $f=(Get-Date).AddMilliseconds($ms); $s=''; while((Get-Date) -lt $f){Start-Sleep -Milliseconds 20; $s+=$sp.ReadExisting()}; $s }
function Test-Case($nombre,[string[]]$trozos,$pausa){
  $null=Read-For 300; $r=''
  foreach($t in $trozos){
    $sp.BaudRate=2400; $sp.Write($t); Start-Sleep -Milliseconds ([int]($t.Length*4.2)+2); $sp.BaudRate=4800
    $r+=Read-For $pausa }
  $r+=Read-For 1500
  "$nombre -> $(($r -split "`r`n" | ? { $_ }) -join ' | ')"
}
"arranque -> $((Read-For 5000).Trim())"
foreach($i in 1..2){
  Test-Case 'A123 junto' @("A123") 0
  Test-Case 'B45 CR' @("B45`r") 0
  Test-Case 'A789 separado 100 ms' @('A','7','8','9') 100
  Test-Case 'B 3 0 6 CR separado 100 ms' @('B','3','0','6',"`r") 100
  Test-Case 'AZ45 junto' @("AZ45") 0
  Test-Case 'B x12y junto' @("Bx12y") 0
}
$sp.Close()
