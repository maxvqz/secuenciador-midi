$ErrorActionPreference = 'Stop'

$root = $PSScriptRoot
$buildDirectory = Join-Path $root 'build'
$compiler = Get-Command g++ -ErrorAction Stop
$toolchainDirectory = Split-Path -Parent $compiler.Source
$env:PATH = $toolchainDirectory + [IO.Path]::PathSeparator + $env:PATH

& cmake -S $root -B $buildDirectory -G Ninja "-DCMAKE_CXX_COMPILER=$($compiler.Source)"
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& cmake --build $buildDirectory
if ($LASTEXITCODE -ne 0) {
    exit $LASTEXITCODE
}

& (Join-Path $buildDirectory 'prototipo_audio.exe')
exit $LASTEXITCODE
