$k = "HKCU:\Software\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\microphone"
function Used($t) { "== $t"; Get-ChildItem "$k\NonPackaged" -ErrorAction SilentlyContinue | ForEach-Object { $p = Get-ItemProperty $_.PSPath; "$($_.PSChildName) start $($p.LastUsedTimeStart) stop $($p.LastUsedTimeStop)" } }
Get-CimInstance Win32_SoundDevice | ForEach-Object { $_.Name }
Get-ItemProperty $k -ErrorAction SilentlyContinue | Select-Object Value
Used "before"
$dll = Get-ChildItem portable -Recurse -Filter portaudio*.dll | Select-Object -First 1; $dll.FullName
$text = [Text.Encoding]::ASCII.GetString([IO.File]::ReadAllBytes($dll.FullName)); "ASIO in library: " + ($text -match "Steinberg|ASIOInit|asio.dll|PaAsio")
@"
import ctypes, os, sys, time, winreg
os.add_dll_directory(sys.argv[1]); p = ctypes.CDLL(sys.argv[2])
class D(ctypes.Structure): _fields_=[('v',ctypes.c_int),('name',ctypes.c_char_p),('api',ctypes.c_int),('i',ctypes.c_int),('o',ctypes.c_int)]
class H(ctypes.Structure): _fields_=[('v',ctypes.c_int),('t',ctypes.c_int),('name',ctypes.c_char_p),('n',ctypes.c_int)]
p.Pa_GetDeviceInfo.restype=ctypes.POINTER(D); p.Pa_GetHostApiInfo.restype=ctypes.POINTER(H)
print('init', p.Pa_Initialize())
for a in range(p.Pa_GetHostApiCount()): h=p.Pa_GetHostApiInfo(a).contents; print('API', h.name, h.n)
for d in range(p.Pa_GetDeviceCount()): x=p.Pa_GetDeviceInfo(d).contents; print(d, x.api, x.name, 'in', x.i, 'out', x.o)
time.sleep(3); p.Pa_Terminate()
"@ | Set-Content pa.py
python pa.py $dll.DirectoryName $dll.FullName
Used "after listing the sound devices"
New-Item -ItemType Directory s | Out-Null
"[Config]`nVersion 2.5.7" | Set-Content s/mixxx.cfg
$p = Start-Process portable/CandilixDJ.exe -PassThru -ArgumentList "--log-flush-level","debug","--settings-path","`"$PWD\s`""
Add-Type -AssemblyName System.Windows.Forms
for ($i = 0; $i -lt 12; $i++) { Start-Sleep 3; [Windows.Forms.SendKeys]::SendWait($(if ($i % 2) { "{ESC}" } else { "{ENTER}" })) }
Used "Candilix DJ running"
Get-Content s/mixxx.log | Select-String "input sound|output sound|PortAudio|Input channels" | ForEach-Object Line
Stop-Process $p -Force; exit 0
