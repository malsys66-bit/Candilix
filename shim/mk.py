# wraps the chosen Airwindows classes in their own namespaces (their headers reuse the same constant names)
import re,pathlib
A=pathlib.Path('/home/claude/fx/third/airwindows/plugins/LinuxVST/src'); o=pathlib.Path('/home/claude/fx/shim/air'); o.mkdir(exist_ok=True)
inc='#pragma once\n#include "audioeffectx.h"\n'
for n in ['Tube2','ToTape6','LeadAmp','GrindAmp','BassAmp','MidAmp','Cabs']:
    t=''
    for f in (f'{n}.h',f'{n}.cpp',f'{n}Proc.cpp'):
        s=(A/n/f).read_text(errors='replace')
        s=re.sub(r'(?m)^\s*#\s*include.*$','',s); s=re.sub(r'(?m)^\s*#(ifndef|define|endif).*$','',s); s=re.sub(r'(?m)^\s*const unsigned long kUniqueId.*$','const unsigned long kUniqueId = 0;',s)
        s=re.sub(r'(?m)^AudioEffect\* createEffectInstance.*$','',s)
        t+=f'// ---- {n}/{f}\n'+s+'\n'
    (o/f'{n}.inc').write_text(f'// Airwindows {n}, Copyright (c) Chris Johnson, MIT licence (see licences/Airwindows.txt)\nnamespace air {{ namespace {n} {{\n{t}\n}} }}\n')
    inc+=f'#include "air/{n}.inc"\n'
(o.parent/'Air.h').write_text(inc)
