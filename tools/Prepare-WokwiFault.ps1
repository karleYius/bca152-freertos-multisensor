param(
    [Parameter(Mandatory)]
    [ValidateSet('EX-01', 'EX-02', 'EX-03', 'RG-05')]
    [string]$Scenario,
    [string]$PlatformIO = "$env:USERPROFILE/.platformio/penv/Scripts/pio.exe"
)

$ErrorActionPreference = 'Stop'
$root = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$folder = Join-Path ([IO.Path]::GetTempPath()) ("bca152-$Scenario-" + [guid]::NewGuid().ToString('N'))
$macro = @{
    'EX-01' = 'LAB_FAULT_INPUT_NO_BLOCK'
    'EX-02' = 'LAB_FAULT_INPUT_HIGH_PRIORITY'
    'EX-03' = 'LAB_FAULT_NO_SERIAL_MUTEX'
    'RG-05' = 'LAB_FAULT_DHT_INVALID'
}[$Scenario]

$saved = @{
    PLATFORMIO_BUILD_DIR = $env:PLATFORMIO_BUILD_DIR
    PLATFORMIO_BUILD_FLAGS = $env:PLATFORMIO_BUILD_FLAGS
}
$simulator = Join-Path $folder 'simulation'
New-Item -ItemType Directory -Path $simulator | Out-Null
try {
    $env:PLATFORMIO_BUILD_DIR = Join-Path $folder 'build'
    $env:PLATFORMIO_BUILD_FLAGS = "-D$macro"
    & $PlatformIO run --project-dir $root -e esp32dev -j 8
    if ($LASTEXITCODE -ne 0) { throw "PlatformIO exited $LASTEXITCODE" }
} finally {
    foreach ($name in $saved.Keys) {
        [Environment]::SetEnvironmentVariable($name, $saved[$name], 'Process')
    }
}

$build = Join-Path $folder 'build/esp32dev'
$bin = Join-Path $build 'firmware.bin'
$elf = Join-Path $build 'firmware.elf'
$binBytes = [IO.File]::ReadAllBytes($bin)
$elfHash = (Get-FileHash -LiteralPath $elf -Algorithm SHA256).Hash
if ($binBytes.Length -lt 208 -or
    [BitConverter]::ToString($binBytes, 176, 32).Replace('-', '') -ne $elfHash) {
    throw 'Fault BIN and ELF do not match.'
}
Copy-Item -LiteralPath $bin, $elf, (Join-Path $root 'diagram.json') -Destination $simulator
@'
[wokwi]
version = 1
firmware = 'firmware.bin'
elf = 'firmware.elf'
'@ | Set-Content -LiteralPath (Join-Path $simulator 'wokwi.toml') -Encoding Ascii
Write-Output "Open this folder in a separate VS Code window: $simulator"
Get-FileHash -LiteralPath (Join-Path $simulator 'firmware.bin'), (Join-Path $simulator 'firmware.elf')
