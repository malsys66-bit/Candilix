# Starts the finished program on Windows and checks that it really works.
$ErrorActionPreference = "Stop"
cmake --install build --prefix portable | Out-Null
Add-Type -AssemblyName System.Windows.Forms, System.Drawing
Add-Type @"
using System; using System.Text; using System.Runtime.InteropServices;
public class Win {
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll", CharSet=CharSet.Unicode)] public static extern int GetWindowText(IntPtr h, StringBuilder s, int n);
  [DllImport("user32.dll")] public static extern bool ShowWindow(IntPtr h, int c);
  [DllImport("user32.dll")] public static extern bool SetForegroundWindow(IntPtr h);
}
"@
function Title { $b = New-Object Text.StringBuilder 300; [void][Win]::GetWindowText([Win]::GetForegroundWindow(), $b, 300); $b.ToString() }

try { Set-DisplayResolution -Width 1920 -Height 1080 -Force } catch { Write-Output "Screen size stays: $_" }

$settings = Join-Path $env:RUNNER_TEMP "settings"
New-Item -ItemType Directory $settings | Out-Null
$media = (Resolve-Path "tools/candilix/test").Path
# A large karaoke folder is open on the left. It must not freeze the window.
$karaoke = Join-Path $env:RUNNER_TEMP "karaoke songs"
New-Item -ItemType Directory $karaoke | Out-Null
$bytes = New-Object byte[] 30000
for ($i = 1; $i -le 5000; $i++) { [IO.File]::WriteAllBytes("$karaoke\Song $i.cdg", $bytes); [IO.File]::WriteAllBytes("$karaoke\Song $i.mp3", $bytes) }
@"
[Config]
Version 2.5.7
hide_menubar 0
show_menubar_hint 0

[Candilix]
explorer_path $($karaoke -replace '\\','/')
"@ | Set-Content "$settings/mixxx.cfg"

# The real list of versions, read from the internet
$env:CANDILIX_TEST_FREEZE = "9"
$p = Start-Process portable/CandilixDJ.exe -PassThru -ArgumentList "--log-flush-level","debug","--settings-path","`"$settings`"","`"$media\karaoke.zip`"","`"$media\video.mp4`""
$log = "$settings/mixxx.log"
$last = ""
for ($i = 0; $i -lt 45; $i++) {
    Start-Sleep 2
    if ($p.HasExited) { Get-Content $log -Tail 40; throw "Candilix DJ closed by itself, code $($p.ExitCode)" }
    $title = Title
    if ($title -ne $last) { Write-Output "Window: $title"; $last = $title }
    if ($title -match "library directory|Browse|Select Folder") { [Windows.Forms.SendKeys]::SendWait("{ESC}") }
    # Build machines have no sound card and no graphics card
    elseif ($title -match "Sound|Output Devices|OpenGL|Direct Rendering") { [Windows.Forms.SendKeys]::SendWait("{ENTER}") }
    if ((Test-Path $log) -and (Select-String -Path $log -Pattern "Shows video from" -Quiet)) { break }
}
Start-Sleep 12
$p.Refresh()
if (-not $p.HasExited) { [void][Win]::ShowWindow($p.MainWindowHandle, 3); [void][Win]::SetForegroundWindow($p.MainWindowHandle); Start-Sleep 4 }

$area = [Windows.Forms.Screen]::PrimaryScreen.Bounds
$bitmap = New-Object Drawing.Bitmap $area.Width, $area.Height
$graphics = [Drawing.Graphics]::FromImage($bitmap)
$graphics.CopyFromScreen($area.Location, [Drawing.Point]::Empty, $area.Size)
$jpeg = New-Object IO.MemoryStream
$bitmap.Save($jpeg, [Drawing.Imaging.ImageFormat]::Jpeg)
Write-Output "Window at the end: $(Title)"
Write-Output "Screen $($area.Width)x$($area.Height)"
$text = [Convert]::ToBase64String($jpeg.ToArray())
for ($i = 0; $i -lt $text.Length; $i += 4000) { Write-Output ("PICTURE:" + $text.Substring($i, [Math]::Min(4000, $text.Length - $i))) }

# The report about a frozen window, with the names of the functions
$report = "$settings/freeze.txt"
for ($i = 0; $i -lt 30 -and -not ((Test-Path $report) -and (Select-String -Path $report -Pattern "Responding again" -Quiet)); $i++) { Start-Sleep 1 }
if (Test-Path $report) { & "$PSScriptRoot/freeze_symbols.ps1" $report } else { throw "No report about the frozen window" }

# A second picture, with both decks playing
if (-not $p.HasExited) {
    [void][Win]::SetForegroundWindow($p.MainWindowHandle)
    [Windows.Forms.SendKeys]::SendWait("d"); [Windows.Forms.SendKeys]::SendWait("l")
    Start-Sleep 3
    $graphics.CopyFromScreen($area.Location, [Drawing.Point]::Empty, $area.Size)
    $jpeg = New-Object IO.MemoryStream
    $bitmap.Save($jpeg, [Drawing.Imaging.ImageFormat]::Jpeg)
    $text = [Convert]::ToBase64String($jpeg.ToArray())
    for ($i = 0; $i -lt $text.Length; $i += 4000) { Write-Output ("PLAYING:" + $text.Substring($i, [Math]::Min(4000, $text.Length - $i))) }
}

$frozen = @(Select-String -Path $report -Pattern "not responded for 6 s").Count
Write-Output "Times frozen: $frozen (1 is the test)"
if ($frozen -ne 1) { throw "The window froze" }

$update = @(Select-String -Path $log -Pattern "Update check: (newest version is|version .* is available)")
if ($update.Count -eq 0) { Get-Content $log | Select-String "Update check"; throw "The list of versions was not read" }
Write-Output $update[0].Line

Get-Content $log | Select-String "Karaoke|Video|Skin|Warning|Critical|OpenGL|ANGLE|WaveformWidgetFactory" | ForEach-Object { $_.Line } | Select-Object -First 80
if ($p.HasExited) { throw "Candilix DJ closed by itself, code $($p.ExitCode)" }
foreach ($need in "Shows karaoke lyrics from", "Shows video from") {
    if (-not (Select-String -Path $log -Pattern $need -Quiet)) { throw "Not in the log: $need" }
}
if (Select-String -Path $log -Pattern "No pictures in" -Quiet) { throw "The video could not be read" }
# The test songs last 6 seconds. It asks before closing while one plays.
Start-Sleep 8
[void]$p.CloseMainWindow()
if (-not $p.WaitForExit(20000)) { Stop-Process $p; throw "Still open after 20 seconds: $(Title)" }
else { Write-Output "Closed with code $($p.ExitCode)" }
exit 0
