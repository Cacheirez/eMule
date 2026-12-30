param([switch]$DependenciesOnly, [string]$VsInstall)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio/Installer/vswhere.exe'
if (-not $VsInstall) { $vsInstall = & $vswhere -latest -products '*' -version '[17.0,18.0)' -requires Microsoft.VisualStudio.Component.VC.v141.MFC Microsoft.VisualStudio.Component.WinXP -property installationPath }
if (-not $vsInstall) { throw 'Faltan MFC v141/soporte XP. Ejecutar Install-BuildPrerequisites.ps1.' }
$msbuild = Join-Path $vsInstall 'MSBuild/Current/Bin/MSBuild.exe'
$cmake = Join-Path $vsInstall 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
if (-not (Test-Path -LiteralPath $cmake)) { $cmake = (Get-Command cmake -ErrorAction Stop).Source }
$logRoot = Join-Path $repoRoot 'evidence/build'
New-Item -ItemType Directory -Force -Path $logRoot | Out-Null
function Invoke-Step([string]$Name, [scriptblock]$Action) {
    $logPath = Join-Path $logRoot "$Name.log"
    & $Action *> $logPath
    if ($LASTEXITCODE -ne 0) {
        Get-Content -LiteralPath $logPath -Tail 35
        throw "$Name falló ($LASTEXITCODE); log: $logPath"
    }
    Write-Output "COMPILED/CONFIGURED: $Name"
}
function Copy-Library([string]$Name, [string]$Destination) {
    $source = $libraryMap[$Name]
    if (-not $source -or -not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "No existe el target $Name en su ruta declarada: $source"
    }
    $target = Join-Path $repoRoot $Destination
    New-Item -ItemType Directory -Force -Path (Split-Path $target) | Out-Null
    Copy-Item -LiteralPath $source -Destination $target
}
$buildPath = Join-Path $logRoot 'dependencies'
$generatorPython = Join-Path $logRoot 'generator-venv/Scripts/python.exe'
if (-not (Test-Path -LiteralPath $generatorPython)) {
    Invoke-Step 'generator-venv' { & python -m venv "$logRoot/generator-venv" }
}
Invoke-Step 'generator-dependencies' { & $generatorPython -m pip install -r "$PSScriptRoot/dependencies/requirements-build.txt" }
& $generatorPython -m pip freeze | Set-Content "$logRoot/generator-packages.txt"
Invoke-Step 'dependencies-configure' { & $cmake -S "$PSScriptRoot/dependencies" -B $buildPath -G 'Visual Studio 17 2022' -A x64 -T v141_xp -DCMAKE_POLICY_DEFAULT_CMP0091=NEW "-DPython3_EXECUTABLE=$generatorPython" "-DPYTHON_EXECUTABLE=$generatorPython" }
Invoke-Step 'dependencies-build' { & $cmake --build $buildPath --config Release --parallel 4 }
$libraryMap = @{}
foreach ($line in Get-Content -LiteralPath "$buildPath/emule-libraries-Release.txt") {
    $entry = $line -split '=', 2
    if ($entry.Count -eq 2) { $libraryMap[$entry[0]] = $entry[1] }
}
Invoke-Step 'cryptopp-build' { & $msbuild "$repoRoot/cryptopp/cryptlib.vcxproj" /m:4 /t:Build /p:Configuration=Release /p:Platform=x64 /p:PlatformToolset=v141_xp /p:DebugInformationFormat=ProgramDatabase /nologo /v:minimal }
$crypto = Join-Path $repoRoot 'cryptopp/x64/Output/Release/cryptlib.lib'
if (-not (Test-Path -LiteralPath $crypto)) { throw "Falta $crypto" }
New-Item -ItemType Directory -Force "$repoRoot/cryptopp/x64/Release" | Out-Null
Copy-Item -LiteralPath $crypto "$repoRoot/cryptopp/x64/Release/cryptlib.lib"
Copy-Library 'id3lib' 'id3lib/libprj/x64/Release/id3lib.lib'
Copy-Library 'resizablelib' 'resizablelib/x64/Release/resizablelib.lib'
Copy-Library 'miniupnpc' 'miniupnpc/msvc/x64/Release/miniupnpc.lib'
Copy-Library 'zlib' 'zlib/contrib/vstudio/vc/x64/Release/zlib.lib'
Copy-Item -LiteralPath "$buildPath/zlib/zconf.h" "$repoRoot/zlib/zconf.h"

# The unmodified app links one Mbed TLS archive; merge upstream static targets.
$tlsInputs = @('mbedtls','mbedx509','tfpsacrypto','windowscompat') | ForEach-Object {
    $source = $libraryMap[$_]
    if (-not $source -or -not (Test-Path -LiteralPath $source -PathType Leaf)) {
        throw "No existe el target TLS $_ en su ruta declarada: $source"
    }
    '"' + $source + '"'
}
$tlsOut = Join-Path $repoRoot 'mbedtls/visualc/vs2017/x64/Release/mbedtls.lib'
New-Item -ItemType Directory -Force (Split-Path $tlsOut) | Out-Null
$mergeCmd = Join-Path $logRoot 'merge-tls.cmd'
$vcvars = Join-Path $vsInstall 'VC/Auxiliary/Build/vcvars64.bat'
@('@echo off', ('call "' + $vcvars + '" -vcvars_ver=14.16 >nul'), 'if errorlevel 1 exit /b 1',
    ('lib /nologo /out:"' + $tlsOut + '" ' + ($tlsInputs -join ' '))) | Set-Content -LiteralPath $mergeCmd -Encoding ascii
Invoke-Step 'tls-archive' { & cmd.exe /d /c $mergeCmd }

# Restore original license files when a source subtree was used.
$sourceCache = Join-Path $repoRoot 'evidence/dependency-pins'
Copy-Item -LiteralPath "$sourceCache/resizablelib/LICENSE.md" "$repoRoot/resizablelib/LICENSE.md"
if ($DependenciesOnly) { exit 0 }

$baseline = Join-Path $repoRoot 'evidence/baseline'
if (Test-Path -LiteralPath $baseline) { throw 'La carpeta baseline ya existe; conservarla y comprobarla antes de otra compilación.' }
New-Item -ItemType Directory -Path $baseline | Out-Null
$archive = Join-Path $logRoot 'baseline.tar'
& git -C $repoRoot archive eMule_v0.72a-community srchybrid -o $archive
if ($LASTEXITCODE) { throw 'No se pudo exportar la base.' }
& tar -xf $archive -C $baseline
if ($LASTEXITCODE) { throw 'No se pudo extraer la base.' }
foreach ($dependency in @('cryptopp','id3lib','mbedtls','miniupnpc','resizablelib','zlib')) {
    New-Item -ItemType Junction -Path (Join-Path $baseline $dependency) -Target (Join-Path $repoRoot $dependency) | Out-Null
}
$props = Join-Path $PSScriptRoot 'ReleaseSymbols.props'
foreach ($variant in @(@{Name='baseline';Root=$baseline}, @{Name='candidate';Root=$repoRoot}, @{Name='normal';Root=$repoRoot})) {
    $portableTest = if ($variant.Name -eq 'candidate') { 'true' } else { 'false' }
    # Separate objects/PDB for the normal build: never reuse portable-test objects.
    $relativeOutput = if ($variant.Name -eq 'normal') {'x64/Release-normal/'} else {'x64/Release/'}
    $extra = if ($variant.Name -eq 'normal') {@('/p:IntDir=x64\Release-normal\', '/p:OutDir=x64\Release-normal\')} else {@()}
    Invoke-Step ("app-" + $variant.Name) {
        & $msbuild "$($variant.Root)/srchybrid/emule.vcxproj" /m:4 /t:Build /p:BuildProjectReferences=false /p:Configuration=Release /p:Platform=x64 "/p:ForceImportAfterCppProps=$props" "/p:EmulePortableTest=$portableTest" @extra /nologo /v:minimal
    }
    $artifact = Join-Path $logRoot $variant.Name
    New-Item -ItemType Directory -Force $artifact | Out-Null
    foreach ($file in @('emule.exe','emule.pdb')) {
        Copy-Item -LiteralPath "$($variant.Root)/srchybrid/$relativeOutput$file" $artifact
    }
    Get-ChildItem $artifact -File | Get-FileHash -Algorithm SHA256 | Select-Object Hash,Path | ConvertTo-Json | Set-Content "$artifact/hashes.json"
}
Write-Output 'Compilación terminada. NO se ha ejecutado eMule ni pruebas reales.'
