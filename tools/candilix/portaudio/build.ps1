# Builds the PortAudio of the Mixxx build environment again, with no_inputs.py applied,
# and puts it in the place of the original. Needs MSVC, CMake and git.
param([string]$Environment)
$ErrorActionPreference = "Stop"
$installed = Join-Path $Environment "installed/x64-windows-release"
if (-not (Test-Path "$installed/bin/portaudio.dll")) { throw "No portaudio.dll in $installed" }
$work = Join-Path $env:RUNNER_TEMP "portaudio-build"
New-Item -ItemType Directory $work | Out-Null
Invoke-WebRequest https://www.steinberg.net/asiosdk -OutFile "$work/asiosdk.zip" -UserAgent "Mozilla/5.0"
Expand-Archive "$work/asiosdk.zip" "$work"
git clone -q https://github.com/PortAudio/portaudio "$work/portaudio"
git -C "$work/portaudio" checkout -q 147dd722548358763a8b649b3e4b41dfffbcfbb6
Get-ChildItem $work | ForEach-Object Name
python "$PSScriptRoot/no_inputs.py" "$work/portaudio"; if ($LASTEXITCODE) { throw "Changes failed" }
# PortAudio says long where recent ASIO kits say ASIOInt32. Both have 32 bits on Windows.
Get-ChildItem "$work/ASIOSDK" -Recurse -Filter *.h | ForEach-Object {
    $text = Get-Content $_.FullName -Raw
    if ($text -match "ASIOInt32") { $_.Name; [regex]::Matches($text, "(?m)^.*(typedef|define|using).*ASIOInt32.*$") | ForEach-Object Value }
    $new = $text -replace "typedef\s+[\w\s]+\bASIOInt32\s*;", "typedef long ASIOInt32;"
    if ($new -ne $text) { Set-Content $_.FullName $new -NoNewline }
}
# The headers of recent ASIO kits are found from its top folder
$env:CL = "/I`"$((Resolve-Path "$work/ASIOSDK").Path)`""
cmake -S "$work/portaudio" -B "$work/build" -G Ninja -DCMAKE_BUILD_TYPE=Release -DPA_USE_DS=ON -DPA_USE_WASAPI=ON -DPA_USE_WDMKS=ON -DPA_USE_WMME=ON -DPA_LIBNAME_ADD_SUFFIX=OFF -DPA_BUILD_SHARED=ON -DPA_BUILD_STATIC=OFF -DPA_DLL_LINK_WITH_STATIC_RUNTIME=OFF
if ($LASTEXITCODE) { throw "Configure failed" }
if (-not (Select-String -Path "$work/build/CMakeCache.txt" -Pattern "PA_USE_ASIO:BOOL=ON" -Quiet)) { throw "ASIO is missing" }
cmake --build "$work/build"; if ($LASTEXITCODE) { throw "Build failed" }
$env:CL = ""
$dll = Get-ChildItem "$work/build" -Recurse -Filter "portaudio*.dll" | Select-Object -First 1
$lib = Get-ChildItem "$work/build" -Recurse -Filter "portaudio*.lib" | Select-Object -First 1
Copy-Item $dll.FullName "$installed/bin/portaudio.dll" -Force
Copy-Item $lib.FullName "$installed/lib/portaudio.lib" -Force
"PortAudio replaced: $($dll.Length) bytes"
exit 0
