# Normal build only, owned profiles on an ephemeral hosted Windows runner.
$ErrorActionPreference = 'Stop'
if ($env:GITHUB_ACTIONS -ne 'true' -or $env:RUNNER_ENVIRONMENT -ne 'github-hosted') { throw 'Hosted ephemeral runner only.' }
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$out = Join-Path $root 'evidence/build/normal-smoke'
if (Test-Path -LiteralPath $out) { throw 'Preserve existing evidence.' }
New-Item -ItemType Directory -Path $out | Out-Null
# Reuse the already qualified window selection helpers, without executing the
# portable test suite or weakening its isolation guard.
$helper = [regex]::Match([IO.File]::ReadAllText("$PSScriptRoot/Test-Isolated.ps1"), "(?s)Add-Type @'\r?\n(.*?)\r?\n'@").Groups[1].Value
if (-not $helper) { throw 'Window helper not found.' }
Add-Type $helper
$reg = 'HKCU:/Software/eMule'
if (-not (Test-Path $reg)) { New-Item $reg -Force | Out-Null }
$env:EMULE_IO_DIAG = '0'
$results = @()
foreach ($directoryMode in @(2,0,1,3)) {
    $dir = Join-Path $out "mode-$directoryMode"
    $profileBase = if ($directoryMode -eq 0) { Join-Path $env:LOCALAPPDATA 'eMule' } elseif ($directoryMode -eq 1) { Join-Path $env:ProgramData 'eMule' } else { $dir }
    $config = Join-Path $profileBase 'config'
    # These are disposable runner profiles from the preceding smoke, if any.
    # Use a unique marker and fresh Temp/Incoming; never an external account.
    New-Item -ItemType Directory -Path $dir,"$dir/Temp","$dir/Incoming",$config -Force | Out-Null
    $registryMode=if($directoryMode -eq 3){0}else{$directoryMode}
    Set-ItemProperty $reg -Name UsePublicUserDirectories -Value $registryMode
    if($directoryMode -eq 3){[IO.File]::WriteAllText("$dir/emule.portable",'')}
    $exe = Join-Path $dir 'emule.exe'
    Copy-Item "$root/evidence/build/normal/emule.exe" $exe
    foreach ($direction in @('Inbound','Outbound')) { New-NetFirewallRule -DisplayName "eMule normal $directoryMode $direction" -Direction $direction -Program $exe -Action Block -Enabled True -Profile Any | Out-Null }
    if ((Get-Service MpsSvc).Status -ne 'Running' -or (Get-NetFirewallProfile | Where-Object { -not $_.Enabled })) { throw 'Firewall inactive.' }
    $ini = "[eMule]`r`nAppVersion=0.70b`r`nNick=NormalProfileSentinel$directoryMode`r`nTempDir=$dir\Temp`r`nIncomingDir=$dir\Incoming`r`nMaxDownload=-1`r`nMaxUpload=123`r`nUploadCapacityNew=200`r`nMaxConnections=333`r`nPort=55862`r`nUDPPort=0`r`nServerUDPPort=0`r`nAutoconnect=0`r`nAutoStart=0`r`nAutoTakeED2KLinks=1`r`nSplashscreen=0`r`nConfirmExit=0`r`nUpdateNotifyTestClient=0`r`nNetworkKademlia=0`r`nNetworkED2K=0`r`nOpenPortsOnStartUp=0`r`nUnknownNormal=preserve-this-value`r`n[UPnP]`r`nEnableUPnP=0`r`n"
    [IO.File]::WriteAllText("$config/preferences.ini",$ini,[Text.Encoding]::ASCII)
    $identity = [byte[]](1..16);$identity[5]=14;$identity[14]=111
    $dat = [byte[]]::new(61);$dat[0]=20;$identity.CopyTo($dat,1);[BitConverter]::GetBytes([int]44).CopyTo($dat,17);[BitConverter]::GetBytes([int]1).CopyTo($dat,25)
    [IO.File]::WriteAllBytes("$config/preferences.dat",$dat)
    [IO.File]::WriteAllText("$config/preserve-sentinel.txt",'owned-configuration-sentinel')
    $sentinel = (Get-FileHash "$config/preserve-sentinel.txt").Hash
    if ($directoryMode -ne 2) { [IO.File]::WriteAllText("$dir/selection-sentinel.txt",'no-local-config') }
    for ($pass=0;$pass -lt 2;$pass++) {
        $process = Start-Process -FilePath $exe -WorkingDirectory $dir -WindowStyle Hidden -PassThru
        try {
            $deadline=[DateTime]::UtcNow.AddSeconds(40);$window=[IntPtr]::Zero
            do { Start-Sleep -Milliseconds 100;$process.Refresh();if($process.HasExited){throw "Normal exited early $($process.ExitCode)"};$window=[SmokeWindow]::FindDialog($process.Id) } until($window -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
            if($window -eq [IntPtr]::Zero){throw 'No main dialog.'}
            do {$reply=[UIntPtr]::Zero;$ok=[SmokeWindow]::SendMessageTimeout($window,0,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$reply);if($ok -eq [IntPtr]::Zero){Start-Sleep -Milliseconds 100}}until($ok -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
            if($ok -eq [IntPtr]::Zero){throw 'Startup did not respond.'}
            & "$PSScriptRoot/Measure-UiLatency.ps1" -ProcessId $process.Id -WindowHandle $window.ToInt64() -Samples 6 -CsvPath "$dir/pass-$pass.csv" | Out-Null
            $samples=@(Import-Csv "$dir/pass-$pass.csv");if($samples.Count -ne 6 -or ($samples|Where-Object responded -ne 'True')){throw 'GUI did not respond.'}
            if($pass -eq 0){
                if(-not [SmokeWindow]::PostMessage($window,0x111,[UIntPtr]10247,[IntPtr]::Zero)){throw 'Cannot open direct download.'}
                $deadline=[DateTime]::UtcNow.AddSeconds(10)
                do{Start-Sleep -Milliseconds 100;$link=[SmokeWindow]::FindLinkDialog($process.Id)}until($link -ne [IntPtr]::Zero -or [DateTime]::UtcNow -gt $deadline)
                if($link -eq [IntPtr]::Zero){throw 'No link dialog.'}
                $reply=[UIntPtr]::Zero;$ok=[SmokeWindow]::SendText([SmokeWindow]::GetDlgItem($link,2010),0xc,[UIntPtr]::Zero,'ed2k://|file|synthetic-normal.bin|65536|852A956D761490D5119DBD557121DB18|/',3,5000,[ref]$reply)
                if($ok -eq [IntPtr]::Zero -or $reply -eq [UIntPtr]::Zero -or -not [SmokeWindow]::PostMessage($link,0x111,[UIntPtr]1,[IntPtr]::Zero)){throw 'Cannot add owned fixture.'}
                $deadline=[DateTime]::UtcNow.AddSeconds(30)
                do{Start-Sleep -Milliseconds 100;$met=@(Get-ChildItem "$dir/Temp" -Filter '*.part.met.bak' -File)}until($met.Count -eq 1 -or [DateTime]::UtcNow -gt $deadline)
                if($met.Count -ne 1){throw 'No durable metadata backup.'}
            } else {
                $list=[SmokeWindow]::FindDownloadList($window,$process.Id);$count=[UIntPtr]::Zero
                if($list -eq [IntPtr]::Zero -or [SmokeWindow]::SendMessageTimeout($list,0x1004,[UIntPtr]::Zero,[IntPtr]::Zero,3,500,[ref]$count) -eq [IntPtr]::Zero -or $count.ToUInt64() -ne 1){throw 'Existing download not reloaded.'}
            }
            if(-not [SmokeWindow]::PostMessage($window,0x10,[UIntPtr]::Zero,[IntPtr]::Zero) -or -not $process.WaitForExit(30000)){throw 'Normal close timed out.'}
            $process.Refresh();if($process.ExitCode -ne 0){throw "Exit code $($process.ExitCode)"}
        } finally {if(-not $process.HasExited){$process.Kill();$process.WaitForExit()}}
        $after=[IO.File]::ReadAllText("$config/preferences.ini")
        foreach($key in @("Nick=NormalProfileSentinel$directoryMode",'MaxDownload=-1','MaxUpload=123','MaxConnections=333','UnknownNormal=preserve-this-value',"TempDir=$dir\Temp","IncomingDir=$dir\Incoming")){if(-not $after.Contains($key)){throw "Preference not preserved: $key"}}
        $afterDat=[IO.File]::ReadAllBytes("$config/preferences.dat");if($afterDat.Length -ne 61 -or [BitConverter]::ToString($afterDat,1,16) -ne [BitConverter]::ToString($identity)){throw 'User identity changed.'}
        if((Get-FileHash "$config/preserve-sentinel.txt").Hash -ne $sentinel -or (Get-ItemPropertyValue $reg -Name UsePublicUserDirectories) -ne $registryMode){throw 'Profile selection or unrelated config changed.'}
        if($directoryMode -in @(0,1) -and (Test-Path "$dir/config/preferences.ini")){throw 'Portable mode forced unexpectedly.'}
        $part=@(Get-ChildItem "$dir/Temp" -Filter '*.part' -File);$met=@(Get-ChildItem "$dir/Temp" -Filter '*.part.met' -File)
        if($part.Count -ne 1 -or $part[0].Length -ne 0 -or $met.Count -ne 1){throw 'Download data changed unexpectedly.'}
        $bytes=[IO.File]::ReadAllBytes($met[0].FullName);if([BitConverter]::ToString($bytes,5,16).Replace('-','') -ne '852A956D761490D5119DBD557121DB18'){throw 'Metadata identity changed.'}
    }
    $results+=@{directoryMode=$directoryMode;status='PASS';restarts=2;guiSamples=12;profilePreserved=$true;identityPreserved=$true;downloadReloaded=$true;networkBlocked=$true;exeSha256=(Get-FileHash $exe).Hash}
    Write-Output "PASS normal mode $directoryMode`: existing profile/identity, metadata reload, 12 GUI replies and safe close"
}
@{status='PASS';modes=$results;observer=$false;realUserData=$false} | ConvertTo-Json -Depth 6 | Set-Content "$out/result.json"
