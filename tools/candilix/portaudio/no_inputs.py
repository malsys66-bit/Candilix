#!/usr/bin/env python3
"""Changes PortAudio so that it leaves recording devices alone when it starts.

PortAudio looks at every sound device in the computer when a program starts,
microphones included, and loads all ASIO drivers. Many of those open the
microphone as well, and Windows then shows that the program uses it.
With this change only outputs are looked at, unless the program has set
CANDILIX_AUDIO_INPUTS=1. Usage: no_inputs.py <portaudio source folder>
"""
import pathlib, sys

R = pathlib.Path(sys.argv[1]) / "src/hostapi"
CHECK = """
/* Candilix DJ: see tools/candilix/portaudio/no_inputs.py */
static int CandilixInputs( void )
{
    char value[4];
    return GetEnvironmentVariableA( "CANDILIX_AUDIO_INPUTS", value, sizeof(value) ) > 0 && value[0] == '1';
}

"""


def change(name, before, *pairs):
    f = R / name
    t = f.read_text(encoding="utf-8", errors="surrogateescape").replace("\r\n", "\n")
    assert t.count(before) >= 1, (name, before)
    i = t.index(before)
    t = t[:i] + CHECK.lstrip("\n") + t[i:]
    for a, b in pairs:
        assert t.count(a) >= 1, (name, a)
        t = t.replace(a, b)
    f.write_text(t, encoding="utf-8", errors="surrogateescape")


change("wmme/pa_win_wmme.c", "PaError PaWinMme_Initialize( PaUtilHostApiRepresentation **hostApi, PaHostApiIndex hostApiIndex )\n{",
       ("inputDeviceCount = waveInGetNumDevs();", "inputDeviceCount = CandilixInputs() ? waveInGetNumDevs() : 0;"))
change("dsound/pa_win_ds.c", "PaError PaWinDs_Initialize( PaUtilHostApiRepresentation **hostApi, PaHostApiIndex hostApiIndex )\n{",
       ("    paWinDsDSoundEntryPoints.DirectSoundCaptureEnumerateW(", "    if( CandilixInputs() )\n        paWinDsDSoundEntryPoints.DirectSoundCaptureEnumerateW("))
change("wasapi/pa_win_wasapi.c", "static PaError CreateDeviceList(",
       ("EnumAudioEndpoints(pEnumerator, eAll,", "EnumAudioEndpoints(pEnumerator, CandilixInputs() ? eAll : eRender,"))
change("wdmks/pa_win_wdmks.c", "PaWinWdmFilter** BuildFilterList( int* pFilterCount, int* pNoOfPaDevices, PaError* pResult )\n{",
       ("        if(!aliasFlags)\n", "        if(!(aliasFlags & Alias_kRender) && !CandilixInputs())\n            aliasFlags = 0;\n        if(!aliasFlags)\n"))
change("asio/pa_asio.cpp", "PaError PaAsio_Initialize( PaUtilHostApiRepresentation **hostApi, PaHostApiIndex hostApiIndex )\n{",
       ("    PaAsioDeviceInfo *deviceInfoArray;\n    char **names;\n", "    PaAsioDeviceInfo *deviceInfoArray;\n    char **names;\n\n    if( !CandilixInputs() )\n    {\n        *hostApi = NULL;\n        return paNoError;\n    }\n"))
print("PortAudio changed: outputs only")
