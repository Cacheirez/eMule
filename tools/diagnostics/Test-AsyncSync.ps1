param([switch]$V141, [string]$OutputDirectory = 'evidence/build/async-sync')
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out = Join-Path $repoRoot $OutputDirectory
if (Test-Path -LiteralPath $out) { throw 'Conservar el resultado existente; usar un checkout limpio.' }
New-Item -ItemType Directory -Path $out -Force | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vsInstall = & $vswhere -latest -products '*' -property installationPath
if (-not $vsInstall) { throw 'Falta Visual Studio C++.' }
$vcvars = Join-Path $vsInstall 'VC/Auxiliary/Build/vcvars64.bat'
$version = if ($V141) { '-vcvars_ver=14.16' } else { '' }
Push-Location $repoRoot
try {
    foreach ($case in @(@{Source='async_sync_test'; Stem='test'}, @{Source='growth_test'; Stem='growth-test'}, @{Source='bounded_io_test'; Stem='bounded-io-test'}, @{Source='metadata_test'; Stem='metadata-test'}, @{Source='extent_test'; Stem='extent-test'}, @{Source='part_hash_test'; Stem='part-hash-test'}, @{Source='preferences_test'; Stem='preferences-test'}, @{Source='disk_usage_test'; Stem='disk-usage-test'})) {
        $stem = Join-Path $out $case.Stem
        @('@echo off', ('call "' + $vcvars + '" ' + $version + ' >nul'),
          'if errorlevel 1 exit /b 1',
          ('cl /nologo /std:c++14 /EHsc /W4 /WX /O2 /MT /Zi tools\diagnostics\' + $case.Source + '.cpp /Fo:"' + $stem + '.obj" /Fe:"' + $stem + '.exe" /Fd:"' + $stem + '.pdb" /link /DEBUG'),
          'exit /b %errorlevel%') | Set-Content "$stem-build.cmd" -Encoding ascii
        & cmd.exe /d /c "`"$stem-build.cmd`"" *> "$stem-build.log"
        if ($LASTEXITCODE) { Get-Content "$stem-build.log" -Tail 25; throw "No compiló $($case.Source)." }
        & "$stem.exe" "$stem-synthetic.bin" *> "$stem.log"
        if ($LASTEXITCODE) { Get-Content "$stem.log" -Tail 25; throw "Falló $($case.Source)." }
        Get-Content "$stem.log" -Tail 3
    }
} finally { Pop-Location }
