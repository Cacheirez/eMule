# Only an ephemeral GitHub-hosted Windows machine; never the user's profile.
param([switch]$VerifyPortableCandidate, [switch]$VerifyMetadataCandidate, [switch]$VerifyExtentCandidate)
$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') {
    throw 'Este script solo admite un runner efímero alojado por GitHub.'
}
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out = Join-Path $root 'evidence/build/smoke'
if (Test-Path -LiteralPath $out) { throw 'Conservar el resultado existente; no sobrescribir.' }
New-Item -ItemType Directory -Path $out | Out-Null
$openssl = 'C:/Program Files/Git/usr/bin/openssl.exe'
if (-not (Test-Path -LiteralPath $openssl)) { throw 'Falta OpenSSL del Git instalado en el runner.' }
$fixtures = Join-Path $out 'fixtures'
New-Item -ItemType Directory -Path $fixtures | Out-Null
function OpenSsl([string[]]$Arguments) {
    & $openssl @Arguments 2>> "$out/fixture-generation.log"
    if ($LASTEXITCODE) { throw 'Error generando fixture sintético TLS.' }
}
OpenSsl @('req','-x509','-newkey','rsa:2048','-nodes','-keyout',"$fixtures/key.pem",'-out',"$fixtures/cert.pem",'-days','1','-subj','/CN=emule-isolated.invalid')
OpenSsl @('x509','-in',"$fixtures/cert.pem",'-outform','DER','-out',"$fixtures/cert.der")
OpenSsl @('pkey','-in',"$fixtures/key.pem",'-outform','DER','-out',"$fixtures/key.der")
OpenSsl @('pkcs8','-topk8','-in',"$fixtures/key.pem",'-out',"$fixtures/encrypted.pem",'-v2','aes-256-cbc','-v2prf','hmacWithSHA256','-passout','pass:lab-only')
[IO.File]::WriteAllBytes("$fixtures/empty", [byte[]]@())
[IO.File]::WriteAllText("$fixtures/invalid", 'synthetic-invalid-file')
$unicode = Join-Path $fixtures ([string][char]0xe1 + [char]0x6f22 + [char]0x5b57)
New-Item -ItemType Directory -Path $unicode | Out-Null
Get-ChildItem -LiteralPath $fixtures -File | Copy-Item -Destination $unicode
$cmake = (Get-Command cmake -ErrorAction Stop).Source
& $cmake --build "$root/evidence/build/dependencies" --config Release --target emule_tls_file_test --parallel 4 *> "$out/tls-build.log"
if ($LASTEXITCODE) { Get-Content "$out/tls-build.log" -Tail 25; throw 'No compiló el test TLS.' }
& "$root/evidence/build/dependencies/Release/emule_tls_file_test.exe" $fixtures *> "$out/tls-test.log"
if ($LASTEXITCODE) { Get-Content "$out/tls-test.log" -Tail 45; throw 'Falló la prueba funcional TLS.' }
Get-Content "$out/tls-test.log" -Tail 3

# The forced directory setting is made ONLY in this disposable runner account.
$reg = 'HKCU:/Software/eMule'
if (Test-Path $reg) { throw 'El runner ya contiene un perfil eMule; no usarlo.' }
New-Item -Path $reg -Force | Out-Null
New-ItemProperty -Path $reg -Name UsePublicUserDirectories -Value 2 -PropertyType DWord | Out-Null
Add-Type @'
using System;
using System.Runtime.InteropServices;
using System.Text;
public static class SmokeWindow {
 [DllImport("user32.dll", SetLastError=true)] public static extern IntPtr SendMessageTimeout(IntPtr w,uint m,UIntPtr p,IntPtr l,uint flags,uint timeout,out UIntPtr result);
 [DllImport("user32.dll", SetLastError=true)] public static extern bool PostMessage(IntPtr w,uint m,UIntPtr p,IntPtr l);
 delegate bool EnumCallback(IntPtr hwnd, IntPtr param);
 [DllImport("user32.dll")] static extern bool EnumWindows(EnumCallback callback, IntPtr param);
 [DllImport("user32.dll")] static extern bool EnumChildWindows(IntPtr parent, EnumCallback callback, IntPtr param);
 [DllImport("user32.dll")] static extern int GetDlgCtrlID(IntPtr hwnd);
 [DllImport("user32.dll")] public static extern IntPtr GetDlgItem(IntPtr hwnd, int id);
 [DllImport("user32.dll", EntryPoint="SendMessageTimeoutW", CharSet=CharSet.Unicode, SetLastError=true)] public static extern IntPtr SendText(IntPtr w,uint m,UIntPtr p,string text,uint flags,uint timeout,out UIntPtr result);
 [DllImport("user32.dll")] static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
 [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetClassName(IntPtr hwnd, StringBuilder name, int count);
 [DllImport("user32.dll", CharSet=CharSet.Unicode)] static extern int GetWindowText(IntPtr hwnd, StringBuilder name, int count);
 [DllImport("user32.dll")] static extern IntPtr GetWindow(IntPtr hwnd, uint command);
 public static IntPtr FindDialog(uint pid) {
   IntPtr found = IntPtr.Zero;
   EnumWindows((hwnd, ignored) => {
     uint owner; GetWindowThreadProcessId(hwnd, out owner);
     if (owner == pid && GetWindow(hwnd, 4) == IntPtr.Zero) {
       var cls = new StringBuilder(128); var title = new StringBuilder(256);
       GetClassName(hwnd, cls, cls.Capacity); GetWindowText(hwnd, title, title.Capacity);
       if (cls.ToString() == "#32770" && title.ToString().IndexOf("eMule", StringComparison.OrdinalIgnoreCase) >= 0) { found = hwnd; return false; }
     }
     return true;
   }, IntPtr.Zero);
   return found;
 }
 public static IntPtr FindDownloadList(IntPtr parent, uint pid) {
   IntPtr found = IntPtr.Zero;
   EnumChildWindows(parent, (hwnd, ignored) => {
     uint owner; GetWindowThreadProcessId(hwnd, out owner);
     var cls = new StringBuilder(128); GetClassName(hwnd, cls, cls.Capacity);
     if (owner == pid && GetDlgCtrlID(hwnd) == 2048 && cls.ToString() == "SysListView32") { found = hwnd; return false; }
     return true;
   }, IntPtr.Zero);
   return found;
 }
 public static IntPtr FindLinkDialog(uint pid) {
   IntPtr found = IntPtr.Zero;
   EnumWindows((hwnd, ignored) => {
     uint owner; GetWindowThreadProcessId(hwnd, out owner);
     if (owner == pid && GetDlgItem(hwnd, 2010) != IntPtr.Zero && GetDlgItem(hwnd, 1) != IntPtr.Zero) { found = hwnd; return false; }
     return true;
   }, IntPtr.Zero);
   return found;
 }
}
'@
function Assert-Metadata([string]$Directory) {
    $files = @(Get-ChildItem "$Directory/Temp" -File)
    $met = @($files | Where-Object Name -Match '^\d+\.part\.met$')
    if ($met.Count -ne 1 -or $files.Count -ne 3 -or (Get-ChildItem "$Directory/Incoming" -File)) { throw "Fixture metadata: archivos inesperados: $($files.Name -join ', ')" }
    $bytes = [IO.File]::ReadAllBytes($met[0].FullName)
    if ($bytes.Length -lt 21 -or $bytes[0] -ne 0xe0 -or ([BitConverter]::ToString($bytes,5,16)).Replace('-','') -ne '852A956D761490D5119DBD557121DB18') { throw 'Cabecera/hash metadata no coincide con fixture.' }
    $dataPath = $met[0].FullName.Substring(0,$met[0].FullName.Length-4)
    if ((Get-Item -LiteralPath $dataPath).Length -ne 0) { throw 'Se escribieron datos de descarga en el fixture sin red.' }
    $hash = (Get-FileHash -LiteralPath $met[0].FullName).Hash
    if ((Get-FileHash -LiteralPath ($met[0].FullName+'.bak')).Hash -ne $hash) { throw 'Primary y backup no son el mismo snapshot.' }
    return @{bytes=$bytes.Length;sha256=$hash;dataBytes=0;format=224;fixtureHash='852A956D761490D5119DBD557121DB18'}
}
$results = @()
foreach ($mode in @('baseline','candidate-off','candidate-on')) {
    $dir = Join-Path $out $mode
    New-Item -ItemType Directory -Path "$dir/config","$dir/Temp","$dir/Incoming" | Out-Null
    $variant = if ($mode -eq 'baseline') {'baseline'} else {'candidate'}
    if ($VerifyPortableCandidate -and $variant -eq 'candidate') {
        # A conflicting existing profile must never win over the portable build.
        $poison = Join-Path $env:LOCALAPPDATA 'eMule/config'
        if (-not (Test-Path "$poison/preferences.ini")) {
            New-Item -ItemType Directory -Path $poison -Force | Out-Null
            New-Item -ItemType Directory -Path "$out/HABITUAL-TEMP","$out/HABITUAL-INCOMING" | Out-Null
            [IO.File]::WriteAllText("$poison/preferences.ini", "[eMule]`nAppVersion=0.72a`nNick=HABITUAL-SENTINEL`nTempDir=$out\HABITUAL-TEMP`nIncomingDir=$out\HABITUAL-INCOMING`nAutoconnect=0`n", [Text.Encoding]::ASCII)
            $poisonHash = (Get-FileHash "$poison/preferences.ini").Hash
        }
        Set-ItemProperty $reg -Name UsePublicUserDirectories -Value 0
        $runKey = 'HKCU:/Software/Microsoft/Windows/CurrentVersion/Run'
        $assocKey = 'HKCU:/Software/Classes/ed2k/shell/open/command'
        New-Item -Path $runKey,$assocKey -Force | Out-Null
        New-ItemProperty $runKey -Name eMuleAutoStart -Value 'HABITUAL-STARTUP-SENTINEL' -PropertyType String -Force | Out-Null
        Set-Item $assocKey -Value 'HABITUAL-ASSOCIATION-SENTINEL'
    }
    $exe = Join-Path $dir 'emule.exe'
    Copy-Item -LiteralPath "$root/evidence/build/$variant/emule.exe" -Destination $exe
    $ini = @"
[eMule]
AppVersion=0.72a
Nick=IsolatedSyntheticSmoke
IncomingDir=$dir\Incoming
TempDir=$dir\Temp
Autoconnect=0
AutoStart=0
AutoTakeED2KLinks=1
Splashscreen=0
ConfirmExit=0
UpdateNotifyTestClient=0
NetworkKademlia=0
NetworkED2K=0
Port=55862
UDPPort=0
ServerUDPPort=0
OpenPortsOnStartUp=0
[UPnP]
EnableUPnP=0
"@
    # CIni::Load uses fgets/CStringA, not the Windows UTF-16 profile API.
    if ($ini.ToCharArray() | Where-Object {[int]$_ -gt 127}) { throw 'El fixture INI requiere rutas ASCII.' }
    [IO.File]::WriteAllText("$dir/config/preferences.ini", $ini, [Text.Encoding]::ASCII)
    foreach ($direction in @('Inbound','Outbound')) {
        New-NetFirewallRule -DisplayName "eMule isolated $mode $direction" -Direction $direction -Program $exe -Action Block -Enabled True -Profile Any | Out-Null
    }
    if ((Get-Service MpsSvc).Status -ne 'Running' -or (Get-NetFirewallProfile | Where-Object { -not $_.Enabled })) { throw 'Firewall inactivo; no arrancar.' }
    $env:EMULE_IO_DIAG = if ($mode -eq 'candidate-on') {'1'} else {'0'}
    $startupWatch = [Diagnostics.Stopwatch]::StartNew()
    $metadataFixture = $VerifyMetadataCandidate -and $mode -eq 'candidate-on'
    $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
    try {
        $deadline = [DateTime]::UtcNow.AddSeconds(40)
        do {
            Start-Sleep -Milliseconds 250
            $process.Refresh()
            if ($process.HasExited) { throw "$mode terminó antes de mostrar ventana: $($process.ExitCode)" }
            $window = [SmokeWindow]::FindDialog($process.Id)
        } until ($window -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
        if ($window -eq [IntPtr]::Zero) { throw "$mode no tiene diálogo principal eMule" }
        # A created dialog can still be inside OnInitDialog. Record that initial
        # wait separately; the idle smoke begins only at its first response.
        $startupTimeouts = 0
        do {
            $initialReply = [UIntPtr]::Zero
            $initialResponse = [SmokeWindow]::SendMessageTimeout($window, 0, [UIntPtr]::Zero, [IntPtr]::Zero, 3, 500, [ref]$initialReply)
            if ($initialResponse -eq [IntPtr]::Zero) { $startupTimeouts++; Start-Sleep -Milliseconds 100 }
        } until ($initialResponse -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
        $startupWatch.Stop()
        @{firstResponseMs=$startupWatch.Elapsed.TotalMilliseconds;timeouts500ms=$startupTimeouts;responded=($initialResponse -ne [IntPtr]::Zero)} | ConvertTo-Json | Set-Content "$dir/startup.json"
        if ($initialResponse -eq [IntPtr]::Zero) { throw "$mode no responde durante el arranque" }
        & "$PSScriptRoot/Measure-UiLatency.ps1" -ProcessId $process.Id -WindowHandle $window.ToInt64() -CsvPath "$dir/ui.csv" -Samples 12
        $samples = @(Import-Csv "$dir/ui.csv")
        if ($samples.Count -ne 12 -or ($samples | Where-Object responded -ne 'True')) { throw "${mode}: ventana sin respuesta" }
        if ($metadataFixture) {
            # Use the actual Direct Download dialog. The upstream cold-start
            # CLI stores m_strPendingLink but dispatches an empty sendstruct;
            # that route does not exercise creation and is outside this fix.
            if (-not [SmokeWindow]::PostMessage($window,0x111,[UIntPtr]10247,[IntPtr]::Zero)) { throw 'No se pudo abrir descarga directa.' }
            $deadline = [DateTime]::UtcNow.AddSeconds(10)
            do {
                Start-Sleep -Milliseconds 100
                $linkDialog = [SmokeWindow]::FindLinkDialog($process.Id)
            } until ($linkDialog -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
            if ($linkDialog -eq [IntPtr]::Zero) { throw 'No se encuentra el diálogo de descarga directa.' }
            $textReply = [UIntPtr]::Zero
            # Fixed MD4 of 65536 zero bytes, independently computed with Windows CertUtil.
            $textResult = [SmokeWindow]::SendText([SmokeWindow]::GetDlgItem($linkDialog,2010),0xc,[UIntPtr]::Zero,'ed2k://|file|synthetic-metadata.bin|65536|852A956D761490D5119DBD557121DB18|/',3,5000,[ref]$textReply)
            if ($textResult -eq [IntPtr]::Zero -or $textReply -eq [UIntPtr]::Zero -or -not [SmokeWindow]::PostMessage($linkDialog,0x111,[UIntPtr]1,[IntPtr]::Zero)) { throw 'No se pudo dar de alta el fixture mediante descarga directa.' }
            $deadline = [DateTime]::UtcNow.AddSeconds(30)
            do {
                Start-Sleep -Milliseconds 250
                $created = @(Get-ChildItem "$dir/Temp" -Filter '*.part.met.bak' -File)
            } until ($created.Count -eq 1 -or [DateTime]::UtcNow -gt $deadline)
            $createdMetadata = Assert-Metadata $dir
        }
        $closeWatch = [Diagnostics.Stopwatch]::StartNew()
        if (-not [SmokeWindow]::PostMessage($window, 0x10, [UIntPtr]::Zero, [IntPtr]::Zero)) { throw 'No se pudo enviar WM_CLOSE.' }
        if (-not $process.WaitForExit(30000)) { throw "$mode no cerró limpiamente" }
        $closeWatch.Stop()
        if ($process.ExitCode -ne 0) { throw "$mode código de cierre $($process.ExitCode)" }
        $saved = [IO.File]::ReadAllText("$dir/config/preferences.ini")
        if ($saved -notmatch [regex]::Escape("$dir\Incoming") -or $saved -notmatch [regex]::Escape("$dir\Temp")) { throw 'Las rutas guardadas no coinciden con el aislamiento.' }
        if (-not (Test-Path "$dir/config/preferences.dat")) { throw 'Falta evidencia de escritura en config aislado.' }
        if ($metadataFixture) {
            $closedMetadata = Assert-Metadata $dir
            # A second process must load the actual MFC-produced .part.met via
            # the unchanged loader, without repeating the URI or using a test parser.
            $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
            $deadline = [DateTime]::UtcNow.AddSeconds(40)
            $loadedCount = -1
            do {
                Start-Sleep -Milliseconds 250
                $process.Refresh()
                if ($process.HasExited) { throw 'El candidato terminó al recargar metadata.' }
                $window = [SmokeWindow]::FindDialog($process.Id)
                if ($window -ne [IntPtr]::Zero) {
                    $list = [SmokeWindow]::FindDownloadList($window,$process.Id)
                    if ($list -ne [IntPtr]::Zero) {
                        $count = [UIntPtr]::Zero
                        $reply = [SmokeWindow]::SendMessageTimeout($list,0x1004,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$count)
                        if ($reply -ne [IntPtr]::Zero) { $loadedCount = $count.ToUInt64() }
                    }
                }
            } until ($loadedCount -eq 1 -or [DateTime]::UtcNow -gt $deadline)
            if ($loadedCount -ne 1) { throw "El loader no restauró una descarga: $loadedCount" }
            if (-not [SmokeWindow]::PostMessage($window,0x10,[UIntPtr]::Zero,[IntPtr]::Zero) -or -not $process.WaitForExit(30000) -or $process.ExitCode -ne 0) { throw 'La recarga no cerró limpiamente.' }
            $reloadedMetadata = Assert-Metadata $dir
            @{created=$createdMetadata;closed=$closedMetadata;reloaded=$reloadedMetadata;loadedDownloadCount=$loadedCount;networkBlocked=$true;restartExitCode=$process.ExitCode} | ConvertTo-Json -Depth 5 | Set-Content "$out/metadata-result.json"
            Write-Output 'PASS metadata: creación real, backup idéntico, cierre, recarga de una descarga y segundo cierre'
            if ($VerifyExtentCandidate) {
                # Offline complete-file fixture in the existing e0 format. The
                # real loader must perform final hashing and both extent gates.
                $metFile = @(Get-ChildItem "$dir/Temp" -Filter '*.part.met' -File)[0]
                $partPath = $metFile.FullName.Substring(0,$metFile.FullName.Length-4)
                [IO.File]::WriteAllBytes($partPath,[byte[]]::new(65536))
                $completeStream = [IO.MemoryStream]::new()
                $completeWriter = [IO.BinaryWriter]::new($completeStream)
                $fixtureHashBytes = [byte[]]::new(16)
                for ($i=0; $i -lt 16; $i++) { $fixtureHashBytes[$i]=[Convert]::ToByte('852A956D761490D5119DBD557121DB18'.Substring(2*$i,2),16) }
                $fileNameBytes = [Text.Encoding]::ASCII.GetBytes('synthetic-metadata.bin')
                try {
                    $completeWriter.Write([byte]0xe0); $completeWriter.Write([uint32]0)
                    $completeWriter.Write($fixtureHashBytes); $completeWriter.Write([uint16]0)
                    $completeWriter.Write([uint32]2) # filename and size; no missing ranges
                    $completeWriter.Write([byte]2); $completeWriter.Write([uint16]1); $completeWriter.Write([byte]1)
                    $completeWriter.Write([uint16]$fileNameBytes.Length); $completeWriter.Write($fileNameBytes)
                    $completeWriter.Write([byte]3); $completeWriter.Write([uint16]1); $completeWriter.Write([byte]2); $completeWriter.Write([uint32]65536)
                    $completeWriter.Flush(); $completeBytes=$completeStream.ToArray()
                } finally { $completeWriter.Dispose() }
                [IO.File]::WriteAllBytes($metFile.FullName,$completeBytes)
                [IO.File]::WriteAllBytes(($metFile.FullName+'.bak'),$completeBytes)
                $expectedDataHash = (Get-FileHash -LiteralPath $partPath).Hash
                $env:EMULE_PART_HASH_FIXTURE = '1'
                $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
                $deadline = [DateTime]::UtcNow.AddSeconds(60)
                $completionFile = "$dir/Incoming/synthetic-metadata.bin"
                $completionSamples = 0
                $stableCompletion = 0
                do {
                    Start-Sleep -Milliseconds 250
                    $process.Refresh()
                    if ($process.HasExited) { throw 'El candidato terminó durante rehash/finalización.' }
                    $window = [SmokeWindow]::FindDialog($process.Id)
                    if ($window -ne [IntPtr]::Zero) {
                        $replyValue = [UIntPtr]::Zero
                        $replyValueResult = [SmokeWindow]::SendMessageTimeout($window,0,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$replyValue)
                        if ($replyValueResult -ne [IntPtr]::Zero) { $completionSamples++ }
                        elseif ($completionSamples) { throw 'La UI no respondió durante rehash/finalización sintética.' }
                    }
                    if ((Test-Path -LiteralPath $completionFile) -and -not (Get-ChildItem "$dir/Temp" -File)) { $stableCompletion++ } else { $stableCompletion=0 }
                } until ($stableCompletion -ge 2 -or [DateTime]::UtcNow -gt $deadline)
                if (-not (Test-Path -LiteralPath $completionFile) -or (Get-Item -LiteralPath $completionFile).Length -ne 65536 -or (Get-FileHash -LiteralPath $completionFile).Hash -ne $expectedDataHash) { throw 'No se completó el archivo sintético íntegro.' }
                if (-not $completionSamples -or -not [SmokeWindow]::PostMessage($window,0x10,[UIntPtr]::Zero,[IntPtr]::Zero) -or -not $process.WaitForExit(30000) -or $process.ExitCode -ne 0) { throw 'La finalización no conservó UI/cierre normales.' }
                if (Get-ChildItem "$dir/Temp" -File) { throw 'La finalización dejó .part/.met o staging inesperados.' }
                @{bytes=65536;sha256=$expectedDataHash;completed=$true;tempEmpty=$true;exitCode=$process.ExitCode;responsiveSamples=$completionSamples;networkBlocked=$true} | ConvertTo-Json | Set-Content "$out/extent-result.json"
                Remove-Item Env:EMULE_PART_HASH_FIXTURE -ErrorAction SilentlyContinue
                Write-Output 'PASS extent: rehash real, validación final, traslado a Incoming, integridad y tercer cierre'
            }
        } elseif (Get-ChildItem "$dir/Temp","$dir/Incoming" -File -Recurse) { throw 'Aparecen archivos de descarga inesperados.' }
        if ($mode -eq 'candidate-on') {
            $hashTestRoot = Join-Path $out 'part-hash-production'
            New-Item -ItemType Directory -Path $hashTestRoot | Out-Null
            $env:EMULE_PART_HASH_SELFTEST = $hashTestRoot
            try {
                $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
                if (-not $process.WaitForExit(45000)) { throw 'Timeout del selftest MD4/AICH del candidato aislado.' }
                $process.Refresh()
                if ($process.ExitCode -ne 0) { throw "Selftest MD4/AICH/recuperacion devolvio $($process.ExitCode)." }
                @{status='PASS';exitCode=$process.ExitCode;productionWorker=$true;md4KnownVector=$true;aichKnownRoots=$true;aichRightPart=$true;md4AichDisagreement=$true;generation=$true;partialAichRecovery=$true;ich=$true;missingHashset=$true;completionFence=$true;negativeHashUnavailable=$true;networkBlocked=$true} | ConvertTo-Json | Set-Content "$out/part-hash-result.json"
                Write-Output 'PASS part-hash: worker real, MD4/AICH conocidos, discrepancia, generacion y recuperacion parcial AICH'
            } finally { Remove-Item Env:EMULE_PART_HASH_SELFTEST -ErrorAction SilentlyContinue }
            $preferenceRoot = Join-Path $out 'preferences-production'
            New-Item -ItemType Directory -Path $preferenceRoot | Out-Null
            $env:EMULE_PREFS_SELFTEST = $preferenceRoot
            try {
                $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
                if (-not $process.WaitForExit(45000)) { throw 'Timeout del selftest de preferencias.' }
                $process.Refresh()
                if ($process.ExitCode -ne 0) { throw "Selftest preferencias devolvio $($process.ExitCode)." }
            } finally { Remove-Item Env:EMULE_PREFS_SELFTEST -ErrorAction SilentlyContinue }
            # Owned fixture only: a truncated identity and missing primary INIs must
            # recover from complete backups without generating a new user identity.
            $prefDat = Join-Path $dir 'config/preferences.dat'
            $prefIni = Join-Path $dir 'config/preferences.ini'
            $statIni = Join-Path $dir 'config/statistics.ini'
            $identityBefore = [IO.File]::ReadAllBytes($prefDat)
            if ($identityBefore.Length -ne 61) { throw 'Formato preferences.dat inesperado.' }
            Copy-Item -LiteralPath $prefDat -Destination ($prefDat+'.bak') -Force
            [IO.File]::WriteAllBytes($prefDat,[byte[]]@(0))
            foreach ($primary in @($prefIni,$statIni)) {
                if (-not ([IO.Path]::GetFullPath($primary)).StartsWith($dir+'\',[StringComparison]::OrdinalIgnoreCase)) { throw 'Fuera del fixture aislado.' }
                Copy-Item -LiteralPath $primary -Destination ($primary+'.bak') -Force
                Remove-Item -LiteralPath $primary
            }
            $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
            $deadline = [DateTime]::UtcNow.AddSeconds(25)
            do {
                Start-Sleep -Milliseconds 100; $process.Refresh()
                if ($process.HasExited) { throw 'El candidato termino durante recuperacion de preferencias.' }
                $recoveryWindow = [SmokeWindow]::FindDialog($process.Id)
                $reply = [UIntPtr]::Zero
                $ok = $recoveryWindow -ne [IntPtr]::Zero -and [SmokeWindow]::SendMessageTimeout($recoveryWindow,0,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$reply) -ne [IntPtr]::Zero
            } until ($ok -or [DateTime]::UtcNow -gt $deadline)
            if (-not $ok) { throw 'No respondio al recuperar preferencias.' }
            for ($probe=0;$probe -lt 6;$probe++) {
                $reply=[UIntPtr]::Zero
                if ([SmokeWindow]::SendMessageTimeout($recoveryWindow,0,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$reply) -eq [IntPtr]::Zero) { throw 'GUI no responde tras recuperar preferencias.' }
                Start-Sleep -Milliseconds 100
            }
            [void][SmokeWindow]::PostMessage($recoveryWindow,0x10,[UIntPtr]::Zero,[IntPtr]::Zero)
            if (-not $process.WaitForExit(20000)) { throw 'El cierre no dreno preferencias recuperadas.' }
            $process.Refresh()
            if ($process.ExitCode -ne 0) { throw 'Error al cerrar tras recuperar preferencias.' }
            $identityAfter = [IO.File]::ReadAllBytes($prefDat)
            if ($identityAfter.Length -ne 61 -or [BitConverter]::ToString($identityAfter,0,17) -ne [BitConverter]::ToString($identityBefore,0,17)) { throw 'Identidad modificada durante recuperacion.' }
            $recoveryBackup = [IO.File]::ReadAllBytes($prefDat+'.bak')
            if ($recoveryBackup.Length -ne 61 -or [BitConverter]::ToString($recoveryBackup,0,17) -ne [BitConverter]::ToString($identityBefore,0,17)) { throw 'El backup valido fue reemplazado por el archivo truncado.' }
            if (-not (Select-String -LiteralPath $prefIni -Pattern '^Nick=prefs-snapshot-fixture$' -Quiet)) { throw 'El INI no se recupero desde backup.' }
            if (-not (Select-String -LiteralPath $statIni -Pattern '^TotalDownloadedBytes=424242$' -Quiet)) { throw 'Las estadisticas no se recuperaron desde backup.' }
            @{status='PASS';exitCode=0;productionSnapshots=$true;guiPumpDuringBlockedClose=$true;coalescing=$true;sharedIniViews=$true;concurrentWriter=$true;revisionFence=$true;unknownUtf8Key=$true;errorRetry=$true;identity=$true;statsRestore=$true;backupRecovery=$true;backupPreserved=$true;responsiveSamples=6;safeClose=$true;networkBlocked=$true} | ConvertTo-Json | Set-Content "$out/preferences-result.json"
            Write-Output 'PASS preferences: snapshots reales, GUI durante cierre bloqueado, coalescing, error/reintento, restauracion y recuperacion de backups'
        }
        if ($VerifyPortableCandidate -and $variant -eq 'candidate') {
            if ((Get-FileHash "$poison/preferences.ini").Hash -ne $poisonHash -or
                @(Get-ChildItem $poison -File).Count -ne 1 -or
                (Get-ItemPropertyValue $reg -Name UsePublicUserDirectories) -ne 0 -or
                (Get-ItemPropertyValue $runKey -Name eMuleAutoStart) -ne 'HABITUAL-STARTUP-SENTINEL' -or
                (Get-Item $assocKey).GetValue('') -ne 'HABITUAL-ASSOCIATION-SENTINEL') { throw 'El candidato portable alteró el perfil/registro habitual simulado.' }
            Write-Output 'PASS portable: perfil conflictivo, modo HKCU, inicio automatico y asociacion preservados'
        }
        $results += [ordered]@{mode=$mode;exitCode=$process.ExitCode;startupMs=$startupWatch.Elapsed.TotalMilliseconds;startupTimeouts500ms=$startupTimeouts;closeMs=$closeWatch.Elapsed.TotalMilliseconds;samples=$samples.Count;idleTimeouts=0;idleMaxMs=($samples | ForEach-Object {[double]$_.elapsed_ms} | Measure-Object -Maximum).Maximum;exeSha256=(Get-FileHash $exe).Hash}
        Write-Output "PASS ${mode}: arranque, 12 respuestas WM_NULL, cierre y rutas aisladas"
    } finally {
        if ($metadataFixture) {
            @(Get-ChildItem "$dir/Temp","$dir/Incoming" -File -Recurse | Select-Object Name,Length) | ConvertTo-Json | Set-Content "$dir/inventory.json"
            Get-ChildItem $dir -Filter '*.log' -File -Recurse | Where-Object Name -ne 'client-tail.log' | ForEach-Object { Get-Content -LiteralPath $_.FullName -Tail 80 } | Set-Content "$dir/client-tail.log"
        }
        if (-not $process.HasExited) { $process.Kill(); $process.WaitForExit() }
    }
}
$results | ConvertTo-Json | Set-Content "$out/results.json"
Write-Output 'PASS aislado; sin transferencias de red ni medición HDD. No acredita rendimiento real.'
