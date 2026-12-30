param(
    [Parameter(Mandatory)][int]$ProcessId,
    [Parameter(Mandatory)][string]$CsvPath,
    [ValidateRange(1,3600)][int]$Samples = 600,
    [long]$WindowHandle = 0
)
$ErrorActionPreference = 'Stop'
if (Test-Path -LiteralPath $CsvPath) { throw 'El CSV ya existe; use otra ruta.' }
Add-Type @'
using System;
using System.Runtime.InteropServices;
public static class EmuleUiProbe {
    [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr hwnd, out uint pid);
    [DllImport("user32.dll", SetLastError=true)]
    public static extern IntPtr SendMessageTimeout(IntPtr hwnd, uint msg,
        UIntPtr wparam, IntPtr lparam, uint flags, uint timeout, out UIntPtr result);
}
'@
$target = Get-Process -Id $ProcessId
$started = $target.StartTime
$writer = [IO.StreamWriter]::new([IO.File]::Open($CsvPath, [IO.FileMode]::CreateNew))
try {
    $writer.WriteLine('utc,process_id,elapsed_ms,responded,win32_error')
    for ($sample = 0; $sample -lt $Samples; $sample++) {
        $target.Refresh()
        if ($target.HasExited -or $target.StartTime -ne $started) { break }
        $window = if ($WindowHandle) { [IntPtr]::new($WindowHandle) } else { $target.MainWindowHandle }
        if ($window -eq [IntPtr]::Zero) { throw 'No hay ventana principal para medir.' }
        [uint32]$owner = 0
        [EmuleUiProbe]::GetWindowThreadProcessId($window, [ref]$owner) | Out-Null
        if ($owner -ne $ProcessId) { throw 'La ventana ya no pertenece al proceso indicado.' }
        $clock = [Diagnostics.Stopwatch]::StartNew()
        $result = [UIntPtr]::Zero
        $responded = [EmuleUiProbe]::SendMessageTimeout($window, 0,
            [UIntPtr]::Zero, [IntPtr]::Zero, 3, 500, [ref]$result) -ne [IntPtr]::Zero
        $lastError = [Runtime.InteropServices.Marshal]::GetLastWin32Error()
        $clock.Stop()
        $elapsed = $clock.Elapsed.TotalMilliseconds.ToString('F3', [Globalization.CultureInfo]::InvariantCulture)
        $writer.WriteLine("$([DateTime]::UtcNow.ToString('o')),$ProcessId,$elapsed,$responded,$lastError")
        $writer.Flush()
        Start-Sleep -Milliseconds 1000
    }
} finally { $writer.Dispose() }
Write-Output "Captura terminada: $CsvPath (WM_NULL muestreado; no mide toda interacción)."
