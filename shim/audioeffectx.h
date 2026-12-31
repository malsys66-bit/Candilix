// Minimal stand-in so Airwindows (MIT) DSP classes compile without the VST2 SDK. Written for Candilix Effects.
#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <set>
#include <string>
#define __audioeffect__
typedef int32_t VstInt32; typedef void* audioMasterCallback; enum VstPlugCategory { kPlugCategEffect = 1 };
enum { kVstMaxProgNameLen = 24, kVstMaxParamStrLen = 32, kVstMaxProductStrLen = 64, kVstMaxVendorStrLen = 64 };
inline void vst_strncpy (char* d, const char* s, size_t n) { std::strncpy (d, s, n); }
inline void float2string (float v, char* t, int n) { std::snprintf (t, (size_t) n, "%.3f", v); } inline void int2string (int v, char* t, int n) { std::snprintf (t, (size_t) n, "%d", v); } inline void dB2string (float v, char* t, int n) { float2string (v, t, n); }
namespace air { inline float rate = 44100; }
struct AudioEffect { virtual ~AudioEffect() = default; };
struct AudioEffectX : AudioEffect { AudioEffectX (audioMasterCallback, int, int) {} float getSampleRate() { return air::rate; }
  void setNumInputs (int) {} void setNumOutputs (int) {} void setUniqueID (unsigned long) {} void canProcessReplacing() {} void canDoubleReplacing() {} void programsAreChunks (bool) {} };
