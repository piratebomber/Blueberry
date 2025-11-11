param(
  [ValidateSet('Debug','Release')]
  [string]$Configuration = 'Debug'
)

$ErrorActionPreference = 'Stop'

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

$outDir = Join-Path $root 'out'
if (!(Test-Path $outDir)) { New-Item -ItemType Directory -Path $outDir | Out-Null }

$buildDir = Join-Path $outDir 'build'
if (!(Test-Path $buildDir)) { New-Item -ItemType Directory -Path $buildDir | Out-Null }

pushd $buildDir
try {
  cmake -G "Visual Studio 17 2022" -A x64 ../..
  cmake --build . --config $Configuration --target BlueberryCLI
}
finally { popd }
