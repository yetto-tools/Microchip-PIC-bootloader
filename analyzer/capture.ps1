param(
    [Parameter(Mandatory, ParameterSetName = 'Live')]
    [string]$Port,
    [Parameter(ParameterSetName = 'Live')]
    [ValidateRange(1, 120)]
    [int]$Seconds = 15,
    [Parameter(Mandatory, ParameterSetName = 'File')]
    [string]$InputBinary,
    [string]$Output = "20m2-$(Get-Date -Format 'yyyyMMdd-HHmmss').vcd"
)

$ErrorActionPreference = 'Stop'
$encoding = [Text.Encoding]::ASCII
$signature = "P2550E2`n"
$outputPath = $ExecutionContext.SessionState.Path.GetUnresolvedProviderPathFromPSPath($Output)

if ([IO.Path]::GetExtension($outputPath) -ne '.vcd') {
    throw 'Usa una extensión .vcd para el archivo de salida.'
}
if (Test-Path -LiteralPath $outputPath) {
    throw "El archivo de salida ya existe: $outputPath"
}

function Receive-AvailableBytes($Serial, $Stream, [byte[]]$Buffer) {
    $available = [Math]::Min($Serial.BytesToRead, $Buffer.Length)
    if ($available -gt 0) {
        $count = $Serial.Read($Buffer, 0, $available)
        $Stream.Write($Buffer, 0, $count)
    } else {
        Start-Sleep -Milliseconds 5
    }
}

if ($PSCmdlet.ParameterSetName -eq 'Live') {
    $binaryPath = [IO.Path]::ChangeExtension($outputPath, '.bin')
    $log = [IO.File]::Open($binaryPath, 'CreateNew', 'ReadWrite')
    $serial = [IO.Ports.SerialPort]::new($Port, 500000, 'None', 8, 'One')
    try {
        $serial.ReadBufferSize = 65536
        $serial.ReadTimeout = 2000
        $serial.WriteTimeout = 1000
        $serial.Open()
        $serial.DiscardInBuffer()
        $serial.Write('S')
        if ($serial.ReadLine() + "`n" -cne $signature) {
            throw 'El puerto no devolvió la identificación del analizador PIC18F2550.'
        }
        $log.Write($encoding.GetBytes($signature), 0, $signature.Length)
        $buffer = [byte[]]::new(4096)
        $timer = [Diagnostics.Stopwatch]::StartNew()
        Write-Host "Capturando durante $Seconds segundos. Ejecuta ahora la operación en PICAXE Editor."
        while ($timer.Elapsed.TotalSeconds -lt $Seconds) {
            Receive-AvailableBytes $serial $log $buffer
        }
        $serial.Write('E')
        $timer.Restart()
        while ($timer.Elapsed.TotalSeconds -lt 1) {
            Receive-AvailableBytes $serial $log $buffer
        }
    } finally {
        $serial.Dispose()
        $log.Dispose()
    }
} else {
    $binaryPath = (Resolve-Path -LiteralPath $InputBinary).ProviderPath
}

[byte[]]$bytes = [IO.File]::ReadAllBytes($binaryPath)
$length = $bytes.Length
$first = $signature.Length
if ($length -lt $first + 6 -or ($length - $first) % 3 -ne 0 -or
    $encoding.GetString($bytes, 0, $first) -cne $signature) {
    throw "Captura incompleta o formato desconocido. Datos originales: $binaryPath"
}

for ($index = $first; $index -lt $length; $index += 3) {
    $tag = $bytes[$index] -band 0xFC
    if ($index -eq $length - 3) {
        if ($tag -eq 0x60) {
            throw "El analizador reportó pérdida de muestras. Datos originales: $binaryPath"
        }
        if ($tag -ne 0x40) {
            throw "Falta el fin de captura. Datos originales: $binaryPath"
        }
    } elseif ($tag -ne 0x80) {
        throw "Registro inválido en el byte $index. Datos originales: $binaryPath"
    }
}

$vcdFile = [IO.File]::Open($outputPath, 'CreateNew', 'Write')
$vcd = [IO.StreamWriter]::new($vcdFile, $encoding)
try {
    $vcd.WriteLine('$timescale 1 ns $end')
    $vcd.WriteLine('$scope module PICAXE $end')
    $vcd.WriteLine('$var wire 1 A pc_to_pic $end')
    $vcd.WriteLine('$var wire 1 B pic_to_pc $end')
    $vcd.WriteLine('$upscope $end')
    $vcd.WriteLine('$enddefinitions $end')

    [long]$ticks = 0
    $previousTimer = $bytes[$first + 1] + 256 * $bytes[$first + 2]
    $previousState = -1
    for ($index = $first; $index -lt $length; $index += 3) {
        $timerValue = $bytes[$index + 1] + 256 * $bytes[$index + 2]
        $ticks += ($timerValue - $previousTimer) -band 0xFFFF
        $previousTimer = $timerValue
        $state = $bytes[$index] -band 3

        if ($state -ne $previousState -or $index -eq $length - 3) {
            $vcd.WriteLine('#' + ($ticks * 400))
            if ($previousState -eq -1 -or (($state -bxor $previousState) -band 1)) {
                $vcd.WriteLine(($state -band 1).ToString() + 'A')
            }
            if ($previousState -eq -1 -or (($state -bxor $previousState) -band 2)) {
                $vcd.WriteLine(($state -shr 1).ToString() + 'B')
            }
            $previousState = $state
        }
    }
} finally {
    $vcd.Dispose()
}

Get-Item -LiteralPath $outputPath
