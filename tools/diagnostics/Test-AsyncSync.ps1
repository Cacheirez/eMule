param([switch]$V141)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out = Join-Path $repoRoot 'evidence/build/async-sync'
if (Test-Path -LiteralPath $out) { throw 'Conservar el resultado existente; usar un checkout limpio.' }
New-Item -ItemType Directory -Path $out -Force | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vsInstall = & $vswhere -latest -products '*' -property installationPath
if (-not $vsInstall) { throw 'Falta Visual Studio C++.' }
$vcvars = Join-Path $vsInstall 'VC/Auxiliary/Build/vcvars64.bat'
$version = if ($V141) { '-vcvars_ver=14.16' } else { '' }
@('@echo off', ('call "' + $vcvars + '" ' + $version + ' >nul'),
 'if errorlevel 1 exit /b 1',
 'cl /nologo /std:c++14 /EHsc /W4 /WX /O2 /MT /Zi tools\diagnostics\async_sync_test.cpp /Fo:evidence\build\async-sync\test.obj /Fe:evidence\build\async-sync\test.exe /Fd:evidence\build\async-sync\test.pdb /link /DEBUG',
 'exit /b %errorlevel%') | Set-Content "$out/build.cmd" -Encoding ascii
Push-Location $repoRoot
try {
    & cmd.exe /d /c 'evidence\build\async-sync\build.cmd' *> "$out/build.log"
    if ($LASTEXITCODE) { Get-Content "$out/build.log" -Tail 25; throw 'No compiló el test asíncrono.' }
    & "$out/test.exe" "$out/synthetic-prefix.bin" *> "$out/test.log"
    if ($LASTEXITCODE) { Get-Content "$out/test.log" -Tail 25; throw 'Falló el test asíncrono.' }
    Get-Content "$out/test.log" -Tail 3
} finally { Pop-Location }
