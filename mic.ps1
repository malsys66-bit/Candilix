
@"
#include <windows.h>
#include <stdio.h>
BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID x) { if (r == DLL_PROCESS_ATTACH) { FILE* f = fopen("C:\\asio-loaded.txt", "a"); if (f) { fprintf(f, "loaded\n"); fclose(f); } } return TRUE; }
"@ | Set-Content fake.c
gcc -shared -o C:\fakeasio.dll fake.c; Test-Path C:\fakeasio.dll
$id = "{0F0E0D0C-1111-2222-3333-444455556666}"
New-Item "HKLM:\SOFTWARE\ASIO\Fake ASIO" -Force | Out-Null
Set-ItemProperty "HKLM:\SOFTWARE\ASIO\Fake ASIO" CLSID $id; Set-ItemProperty "HKLM:\SOFTWARE\ASIO\Fake ASIO" Description "Fake ASIO"
New-Item "HKLM:\SOFTWARE\Classes\CLSID\$id\InprocServer32" -Force | Out-Null
Set-ItemProperty "HKLM:\SOFTWARE\Classes\CLSID\$id\InprocServer32" "(default)" "C:\fakeasio.dll"; Set-ItemProperty "HKLM:\SOFTWARE\Classes\CLSID\$id\InprocServer32" ThreadingModel "Apartment"
@"
import ctypes, os, sys
os.add_dll_directory(sys.argv[1]); p = ctypes.CDLL(os.path.join(sys.argv[1], 'portaudio.dll'))
class D(ctypes.Structure): _fields_=[('v',ctypes.c_int),('name',ctypes.c_char_p),('api',ctypes.c_int),('i',ctypes.c_int),('o',ctypes.c_int)]
class H(ctypes.Structure): _fields_=[('v',ctypes.c_int),('t',ctypes.c_int),('name',ctypes.c_char_p),('n',ctypes.c_int)]
p.Pa_GetDeviceInfo.restype=ctypes.POINTER(D); p.Pa_GetHostApiInfo.restype=ctypes.POINTER(H)
print('init', p.Pa_Initialize(), [p.Pa_GetHostApiInfo(a).contents.name.decode() for a in range(p.Pa_GetHostApiCount())])
r=[p.Pa_GetDeviceInfo(d).contents for d in range(p.Pa_GetDeviceCount())]
print('recording devices:', [x.name.decode() for x in r if x.i and not x.o]); print('outputs:', len([x for x in r if x.o]))
p.Pa_Terminate()
"@ | Set-Content pa.py
Add-Type -AssemblyName System.Windows.Forms
function Try-It($folder, $inputs, $extra) {
  "`n===== $folder, inputs=$inputs $extra"
  Remove-Item C:\asio-loaded.txt -ErrorAction SilentlyContinue
  $env:CANDILIX_AUDIO_INPUTS = $inputs
  python pa.py (Resolve-Path $folder).Path
  "library loads the ASIO driver: " + (Test-Path C:\asio-loaded.txt)
  Remove-Item C:\asio-loaded.txt -ErrorAction SilentlyContinue
  $env:CANDILIX_AUDIO_INPUTS = $null
  $s = "$PWD\s-$folder-$inputs"; New-Item -ItemType Directory $s | Out-Null
  "[Config]`nVersion 2.5.7`n`n[Candilix]`n$extra" | Set-Content "$s/mixxx.cfg"
  '<!DOCTYPE SoundManagerConfig><SoundManagerConfig api="Windows DirectSound" deck_count="4" force_network_clock="0" latency="5" samplerate="44100" sync_buffers="2"><SoundDevice name="Speakers (VB-Audio Virtual Cable)" portAudioIndex="19"><output channel="0" channel_count="2" index="0" type="Master"/></SoundDevice></SoundManagerConfig>' | Set-Content "$s/soundconfig.xml"
  $p = Start-Process "$folder/CandilixDJ.exe" -PassThru -ArgumentList "--log-flush-level","debug","--settings-path","`"$s`""
  for ($i = 0; $i -lt 9; $i++) { Start-Sleep 3; if ($i -gt 2) { [Windows.Forms.SendKeys]::SendWait("{ESC}") } }
  "Candilix DJ loads the ASIO driver: " + (Test-Path C:\asio-loaded.txt)
  Get-Content "$s/mixxx.log" | Select-String "input sound|output sound|SoundDevicePortAudio::open" | ForEach-Object Line
  Stop-Process $p -Force; Start-Sleep 2
}
Try-It old "0" ""
Try-It new "0" ""
Try-It new "1" "look_for_inputs 1"
exit 0
