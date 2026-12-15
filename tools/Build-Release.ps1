param([string]$VsInstall, [switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
if ($VerifyOnly) {
    & "$PSScriptRoot/Install-BuildPrerequisites.ps1" -VsInstall $VsInstall -VerifyOnly
    $componentExit = $LASTEXITCODE
    $root = Split-Path -Parent $PSScriptRoot
    $lock = Get-Content -Raw "$PSScriptRoot/dependencies.lock.json" | ConvertFrom-Json
    $sourceFailure = $false
    foreach ($dep in $lock.dependencies) {
        $pin = Join-Path $root ($dep.destination + '/.emule-dependency-pin')
        $expected = if ($dep.commit) { $dep.commit } else { $dep.sha256 }
        if (-not (Test-Path -LiteralPath $pin) -or (Get-Content -Raw $pin).Trim() -ne $expected) {
            Write-Output "FALTA restaurar fuente verificada: $($dep.name)"
            $sourceFailure = $true
        }
    }
    if ($componentExit -ne 0 -or $sourceFailure) { exit 2 }
    Write-Output 'Preflight superado; compilación todavía no acreditada.'
    exit 0
}
& "$PSScriptRoot/Build-Pinned.ps1" -VsInstall $VsInstall
exit $LASTEXITCODE
