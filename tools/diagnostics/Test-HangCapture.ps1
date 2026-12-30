param([string]$OutputDirectory = 'evidence/build/hang-capture')
$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out = [IO.Path]::GetFullPath((Join-Path $repo $OutputDirectory))
if (-not $out.StartsWith($repo + '\', [StringComparison]::OrdinalIgnoreCase)) { throw 'Output must stay in checkout.' }
if (Test-Path -LiteralPath $out) { throw 'Preserve existing evidence; choose a fresh output directory.' }
New-Item -ItemType Directory -Path $out | Out-Null
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
$vs = & $vswhere -latest -products '*' -property installationPath
if (-not $vs) { throw 'Visual Studio C++ is required.' }
$vcvars = Join-Path $vs 'VC/Auxiliary/Build/vcvars64.bat'
$stem = Join-Path $out 'EmuleHangWatch'
@('@echo off', ('call "' + $vcvars + '" >nul'), 'if errorlevel 1 exit /b 1',
  ('cl /nologo /std:c++14 /utf-8 /EHsc /W4 /WX /O2 /MT /Zi tools\diagnostics\HangCapture.cpp /Fo:"' + $stem + '.obj" /Fe:"' + $stem + '.exe" /Fd:"' + $stem + '-compiler.pdb" /link /DEBUG /PDB:"' + $stem + '.pdb" /SUBSYSTEM:WINDOWS /ENTRY:wmainCRTStartup'),
  'exit /b %errorlevel%') | Set-Content "$stem-build.cmd" -Encoding ascii
Push-Location $repo
try {
    & cmd.exe /d /c "`"$stem-build.cmd`"" *> "$stem-build.log"
    if ($LASTEXITCODE) { Get-Content "$stem-build.log" -Tail 30; throw 'Watcher compilation failed.' }
    foreach ($case in @('unit', 'responsive', 'startup', 'hang', 'fallback', 'repeated', 'quota', 'timeout', 'closing', 'decoy', 'replacement', 'episodes')) {
        $root = Join-Path $out $case
        $arguments = if ($case -eq 'unit') { '--unit "' + $root + '"' } else { '--test ' + $case + ' "' + $root + '"' }
        $process = Start-Process -FilePath "$stem.exe" -ArgumentList $arguments -WindowStyle Hidden -PassThru
        if (-not $process.WaitForExit($(if ($case -eq 'episodes') {90000} else {45000}))) { throw "Synthetic watcher exceeded deadline: $case; preserve processes/evidence for inspection." }
        $process.Refresh()
        if ($process.ExitCode) { throw "Synthetic watcher failed: $case ($($process.ExitCode))." }
        Write-Output "Completed synthetic $case"
    }
    $sha = [Security.Cryptography.SHA256]::Create()
    $source = [IO.File]::ReadAllText((Join-Path $repo 'tools/diagnostics/HangCapture.cpp')).Replace("`r`n", "`n")
    $sourceHash = ([BitConverter]::ToString($sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($source)))).Replace('-', '').ToLowerInvariant()
    @{source_sha256=$sourceHash; exe_sha256=(Get-FileHash "$stem.exe" -Algorithm SHA256).Hash.ToLowerInvariant(); pdb_sha256=(Get-FileHash "$stem.pdb" -Algorithm SHA256).Hash.ToLowerInvariant()} | ConvertTo-Json | Set-Content (Join-Path $out 'build-identity.json') -Encoding utf8
    $sha.Dispose()
    & python tools/diagnostics/verify_hang_capture.py $out
    if ($LASTEXITCODE) { throw 'Synthetic validation failed.' }
} finally { Pop-Location }
