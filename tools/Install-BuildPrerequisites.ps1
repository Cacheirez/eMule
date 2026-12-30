param([string]$VsInstall, [switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not $VsInstall) {
    $VsInstall = & $vswhere -latest -products '*' -version '[17.0,18.0)' -property installationPath
}
if (-not $VsInstall) { throw 'Se requiere una instalación existente de Visual Studio 2022.' }
$components = @('Microsoft.VisualStudio.Component.VC.v141.x86.x64',
    'Microsoft.VisualStudio.Component.VC.v141.MFC',
    'Microsoft.VisualStudio.Component.VC.v141.ATL',
    'Microsoft.VisualStudio.Component.WinXP',
    'Microsoft.VisualStudio.Component.Windows11SDK.26100')
$missing = @()
foreach ($component in $components) {
    $found = & $vswhere -products '*' -requires $component -property installationPath
    if ($VsInstall -notin @($found)) { $missing += $component }
}
if (-not $missing.Count) { Write-Output 'Componentes requeridos presentes.'; exit 0 }
$missing | ForEach-Object { Write-Output "FALTA: $_" }
if ($VerifyOnly) { exit 2 }
$principal = [Security.Principal.WindowsPrincipal]::new([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Windows requiere ejecutar este script como administrador. No se elude UAC.'
}
$arguments = @('modify', '--installPath', ('"' + $VsInstall + '"'),
    '--channelId', 'VisualStudio.17.Release', '--quiet', '--norestart')
foreach ($component in $missing) { $arguments += @('--add', $component) }
$setup = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/setup.exe'
$process = Start-Process $setup -ArgumentList $arguments -WindowStyle Hidden -PassThru -Wait
if ($process.ExitCode -eq 3010) { throw 'Instalación completada; Windows requiere reinicio manual antes de compilar.' }
if ($process.ExitCode -ne 0) { throw "Visual Studio Installer: exit $($process.ExitCode). Revisar dd_installer antes de reintentar." }
Write-Output 'Instalación completada sin reinicio automático.'
