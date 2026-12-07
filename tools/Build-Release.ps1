param([string]$VsInstall, [switch]$VerifyOnly)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$problems = [System.Collections.Generic.List[string]]::new()
$projects = @('cryptopp/cryptlib.vcxproj', 'id3lib/libprj/id3lib.vcxproj',
    'mbedtls/visualc/VS2017/mbedTLS.vcxproj', 'miniupnpc/msvc/miniupnpc.vcxproj',
    'ResizableLib/ResizableLib.vcxproj', 'zlib/contrib/vstudio/vc/zlib.vcxproj')
foreach ($project in $projects) {
    if (-not (Test-Path -LiteralPath (Join-Path $repoRoot $project))) {
        $problems.Add("Falta proyecto: $project")
    }
}
if (-not $VsInstall) {
    $locator = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
    if (Test-Path -LiteralPath $locator) {
        $VsInstall = & $locator -latest -products '*' -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
    }
}
if (-not $VsInstall) {
    $problems.Add('No se encuentra Visual Studio C++ (use -VsInstall).')
} else {
    $msbuild = Join-Path $VsInstall 'MSBuild/Current/Bin/MSBuild.exe'
    if (-not (Test-Path -LiteralPath $msbuild)) { $problems.Add('Falta MSBuild.') }
    $mfc = Get-ChildItem (Join-Path $VsInstall 'VC/Tools/MSVC') -Filter afxwin.h -Recurse -ErrorAction SilentlyContinue | Select-Object -First 1
    if (-not $mfc) { $problems.Add('No se encuentran las cabeceras MFC; instalar las del toolset seleccionado.') }
    $xp = Get-ChildItem (Join-Path $VsInstall 'MSBuild/Microsoft/VC') -Filter Toolset.props -Recurse -ErrorAction SilentlyContinue | Where-Object { $_.FullName -match 'PlatformToolsets[\\/]v141_xp[\\/]' } | Select-Object -First 1
    if (-not $xp) { $problems.Add('Falta v141_xp solicitado por la base; no se cambia el toolset automáticamente.') }
}
$sdkInclude = Join-Path ${env:ProgramFiles(x86)} 'Windows Kits/10/Include/10.0.26100.0'
if (-not (Test-Path -LiteralPath $sdkInclude)) { $problems.Add('Falta Windows SDK 10.0.26100.0 referenciado por el proyecto.') }
if ($problems.Count) {
    $problems | ForEach-Object { Write-Output "BLOQUEO: $_" }
    exit 2
}
Write-Output 'Preflight superado; NO acredita versiones/ABI de bibliotecas ni compilación.'
if ($VerifyOnly) { exit 0 }
$symbolProps = Join-Path $PSScriptRoot 'ReleaseSymbols.props'
$logDir = Join-Path $repoRoot 'evidence'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
& $msbuild (Join-Path $repoRoot 'srchybrid/emule.sln') /m /t:Rebuild /p:Configuration=Release /p:Platform=x64 "/p:ForceImportAfterCppProps=$symbolProps" /nologo /v:minimal "/flp:logfile=$logDir/release-build.log;verbosity=normal"
exit $LASTEXITCODE
