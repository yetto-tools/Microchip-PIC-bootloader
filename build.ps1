param(
    [string]$DevicePack,
    [ValidateSet('40X2', '20M2', '20M2Loader', 'Analyzer2550')]
    [string]$Target = '40X2'
)

$ErrorActionPreference = 'Stop'
$targetSettings = @{
    '40X2' = @{
        Cpu = '18F45K22'
        Pack = 'Microchip.PIC18F-K_DFP.1.17.312.atpack'
        Output = 'picaxe-bringup'
    }
    '20M2' = @{
        Cpu = '16F1829'
        Pack = 'Microchip.PIC12-16F1xxx_DFP.1.10.270.atpack'
        Output = 'picaxe-20m2-bringup'
    }
    '20M2Loader' = @{
        Cpu = '16F1829'
        Pack = 'Microchip.PIC12-16F1xxx_DFP.1.10.270.atpack'
        Output = 'picaxe-20m2-loader'
        Source = 'firmware\loader20m2.c'
        Options = @('-mreserve=rom@0x1B00:0x1FFF')
    }
    'Analyzer2550' = @{
        Cpu = '18F2550'
        Pack = 'Microchip.PIC18Fxxxx_DFP.1.8.178.atpack'
        Output = 'pic18f2550-serial-analyzer'
        Source = 'analyzer\main.c'
    }
}
$settings = $targetSettings[$Target]
if (-not $DevicePack) {
    $DevicePack = Join-Path $PSScriptRoot "..\PyxPic\DFP_atpack\$($settings.Pack)"
}

$compiler = (Get-Command xc8-cc -CommandType Application).Source
$pack = Get-Item -LiteralPath $DevicePack
$outputPath = Join-Path $PSScriptRoot 'build'
[void](New-Item -ItemType Directory -Path $outputPath -Force)

if ($pack.PSIsContainer) {
    $packRoot = $pack.FullName
} else {
    $packRoot = Join-Path $outputPath $pack.BaseName
    $packReady = Join-Path $packRoot '.extracted'
    if (-not (Test-Path -LiteralPath $packReady)) {
        [IO.Compression.ZipFile]::ExtractToDirectory($pack.FullName, $packRoot, $true)
        [void](New-Item -ItemType File -Path $packReady)
    }
}

$dfpPath = Join-Path $packRoot 'xc8'
$deviceHeader = Join-Path $dfpPath "pic\include\proc\pic$($settings.Cpu.ToLowerInvariant()).h"
if (-not (Test-Path -LiteralPath $deviceHeader -PathType Leaf)) {
    throw "No se encontró el soporte de PIC$($settings.Cpu) en $dfpPath. Indica el paquete del dispositivo con -DevicePack."
}

Push-Location -LiteralPath $outputPath
try {
    $source = Join-Path $PSScriptRoot ($settings.Source ?? 'firmware\main.c')
    $image = $settings.Output
    & $compiler "-mcpu=$($settings.Cpu)" "-mdfp=$dfpPath" '-O1' @($settings.Options | Where-Object { $_ }) "-Wl,-Map=$image.map" '-o' "$image.elf" $source
    if ($LASTEXITCODE -ne 0) {
        throw "XC8 terminó con código $LASTEXITCODE."
    }
    Get-Item -LiteralPath "$image.hex"
} finally {
    Pop-Location
}
