// Candilix Session - plays SFZ instruments with the sfizz library, then shapes the sound. No host code. AGPL-3.0-or-later (sfizz: BSD 2-Clause).
#pragma once
#include "Common.h"
#include <atomic>
#include <memory>
#include <string>
#include <sfizz.hpp>
static const char* const kTitle = "SESSION";
namespace eng
{
enum { LowG, MidG, HighG, Cutoff, Attack, Release, Octave, Tune, Velo, Trem, TremRate, Drive, Chorus, Echo, Reverb, Width, Volume, kNum };
static const char* const kOct[] { "-2", "-1", "0", "+1", "+2", nullptr };
static const Param kParams[kNum] {
    { "low", "Low", "TONE", -12, 12, 0, nullptr, " dB", 1, "Weight below about 150 Hz" },
    { "mid", "Mid", "TONE", -12, 12, 0, nullptr, " dB", 1, "Body and presence around 1 kHz" },
    { "high", "High", "TONE", -12, 12, 0, nullptr, " dB", 1, "Air and sparkle above about 5 kHz" },
    { "cutoff", "Cutoff", "TONE", 80, 20000, 20000, nullptr, " Hz", .25f, "Lower is darker. All the way up is off" },
    { "attack", "Attack", "SHAPE", 0, 100, 0, nullptr, "%", 1, "Fades each new note in" },
    { "release", "Release", "SHAPE", 0, 100, 0, nullptr, "%", 1, "Longer tail after you let go" },
    { "octave", "Octave", "PLAYING", 0, 4, 2, kOct, "", 1, "Moves the keyboard up or down" },
    { "tune", "Tune", "PLAYING", -100, 100, 0, nullptr, " ct", 1, "Fine tuning. 100 is one semitone" },
    { "velo", "Touch", "PLAYING", 0, 100, 100, nullptr, "%", 1, "How much playing harder changes the sound" },
    { "trem", "Tremolo", "MOVEMENT", 0, 100, 0, nullptr, "%", 1, "Moves the sound left and right" },
    { "tremrate", "Trem speed", "MOVEMENT", .5f, 10, 5, nullptr, " Hz", 1, "Speed of the tremolo" },
    { "drive", "Drive", "EFFECTS", 0, 100, 0, nullptr, "%", 1, "Warmth, then grit" },
    { "chorus", "Chorus", "EFFECTS", 0, 100, 0, nullptr, "%", 1, "Shimmering width" },
    { "echo", "Echo", "EFFECTS", 0, 100, 0, nullptr, "%", 1, "Echoes left and right, in time with your project" },
    { "reverb", "Reverb", "EFFECTS", 0, 100, 0, nullptr, "%", 1, "Space around the sound" },
    { "width", "Width", "OUTPUT", 0, 150, 100, nullptr, "%", 1, "Mono to extra wide" },
    { "volume", "Volume", "OUTPUT", -36, 12, 0, nullptr, " dB", 1, "Overall level" },
};

struct Space
{
    std::vector<float> d[8]; int p[8] {}; float lp[8] {};
    void prep (double sr) { static const int n[8] { 1423, 1627, 1801, 1999, 2203, 2411, 2617, 2837 }; for (int i = 0; i < 8; ++i) { d[i].assign ((size_t) (n[i] * sr / 44100), 0); p[i] = 0; lp[i] = 0; } }
    void go (float in, float& l, float& r) { float o[8], s = 0; for (int i = 0; i < 8; ++i) { o[i] = d[i][(size_t) p[i]]; lp[i] += .45f * (o[i] - lp[i]); s += lp[i]; } s *= .25f; l = (o[0] - o[2] + o[4] - o[6]) * .5f; r = (o[1] - o[3] + o[5] - o[7]) * .5f; for (int i = 0; i < 8; ++i) { d[i][(size_t) p[i]] = in * .35f + (lp[i] - s) * .8f + 1e-20f; if (++p[i] >= (int) d[i].size()) p[i] = 0; } }
};
inline const std::vector<float>& sineTable() { static const auto t = [] { std::vector<float> r (4097); for (int i = 0; i <= 4096; ++i) r[(size_t) i] = (float) std::sin (kTau * i / 4096); return r; }(); return t; }

constexpr int kMaxBlock = 256;
inline std::unique_ptr<sfz::Sfizz> openSfz (const std::string& path, double sr) { auto s = std::make_unique<sfz::Sfizz>(); s->setSampleRate ((float) sr); s->setSamplesPerBlock (kMaxBlock); s->setNumVoices (96); if (! s->loadSfzFile (path) || s->getNumRegions() == 0) return {}; return s; }

// A new instrument is opened on another thread and handed over through "next". The audio thread fades the old one out, swaps, and leaves the old one in "done" for that other thread to delete.
struct Engine
{
    double sr = 44100; float v[kNum] {}, s[kNum] {}; std::unique_ptr<sfz::Sfizz> cur; std::atomic<sfz::Sfizz*> next { nullptr }, done { nullptr }; Space space; std::vector<float> cb[2], eb[2]; int cp = 0, ep = 0; double cph = 0, tph = 0; float fade = 1, lpL[2] {}, lpH[2] {}, hz[2] {}, hy[2] {}; Svf mid[2], cut[2]; bool first = true, free = false; int sent[128] {}; float waiting[128] {}; float lastA = -1, lastR = -1, lastT = 1e9f; float tmp[2][kMaxBlock] {};
    Engine() { for (int i = 0; i < kNum; ++i) v[i] = s[i] = kParams[i].def; for (auto& x : sent) x = -1; }
    ~Engine() { delete next.exchange (nullptr); delete done.exchange (nullptr); }
    void prepare (double r) { sr = r; space.prep (r); for (auto& b : cb) b.assign ((size_t) (r * .06), 0); for (auto& b : eb) b.assign ((size_t) (r * 2.1), 0); cp = ep = 0; fade = 1; first = true; for (auto& f : mid) f = {}; for (auto& f : cut) f = {}; for (int c = 0; c < 2; ++c) lpL[c] = lpH[c] = hz[c] = hy[c] = 0; for (auto& x : sent) x = -1; }
    void set (const float* n) { std::copy (n, n + kNum, v); }
    static float touch (float vel, float amt) { return std::clamp (.8f + (vel - .8f) * amt, .01f, 1.f); }
    void noteOn (int n, float vel) { noteOff (n); if (! cur || next.load()) { waiting[n] = vel; return; } const int k = n + ((int) v[Octave] - 2) * 12; if (k < 0 || k > 127) return; sent[n] = k; cur->hdNoteOn (0, k, touch (vel, v[Velo] / 100)); }
    void noteOff (int n) { waiting[n] = 0; if (cur && sent[n] >= 0) cur->hdNoteOff (0, sent[n], 0); sent[n] = -1; }
    void cc (int n, float x) { if (cur && n != 72 && n != 73) cur->hdcc (0, n, x); }
    void bend (float x) { if (cur) cur->hdPitchWheel (0, x); }
    void allOff() { if (cur) cur->hdcc (0, 64, 0); for (int i = 0; i < 128; ++i) if (sent[i] >= 0 || waiting[i] > 0) noteOff (i); }
    void take() { auto* n = next.load(); if (! n) return; sfz::Sfizz* none = nullptr; auto* old = cur.get(); if (old && ! done.compare_exchange_strong (none, old)) return; cur.release(); cur.reset (next.exchange (nullptr)); for (auto& x : sent) x = -1; lastA = lastR = -1; lastT = 1e9f; fade = 1; if (free) cur->enableFreeWheeling(); setup(); for (int i = 0; i < 128; ++i) if (const float w = waiting[i]; w > 0) noteOn (i, w); }
    void setup() { if (! cur) return; if (v[Attack] != lastA) { lastA = v[Attack]; cur->hdcc (0, 73, lastA * lastA / 1e4f); } if (v[Release] != lastR) { lastR = v[Release]; cur->hdcc (0, 72, lastR * lastR / 1e4f); } if (v[Tune] != lastT) { lastT = v[Tune]; cur->setTuningFrequency (440 * std::exp2 (lastT / 1200)); } }
    void begin() { if (! cur && next.load()) take(); setup(); }          // call before the notes of a block
    void offline (bool on) { if (on == free) return; free = on; if (cur) on ? cur->enableFreeWheeling() : cur->disableFreeWheeling(); }

    void process (float* L, float* R, int n, double ppq, double bpm, bool)
    {
        const auto& st = sineTable(); auto sn = [&] (double p) { const double x = wrap (p) * 4096; const int i = (int) x; return st[(size_t) i] + (st[(size_t) i + 1] - st[(size_t) i]) * (float) (x - i); }; const float k = 1 - (float) std::exp (-1 / (.02 * sr)); (void) ppq;
        const float kL = 1 - (float) std::exp (-kTau * 150 / sr), kH = 1 - (float) std::exp (-kTau * 5000 / sr), hc = 1 - (float) (kTau * 12 / sr); const size_t ed = (size_t) std::clamp (.75 * 60 / bpm * sr, 64.0, (double) eb[0].size() - 2);
        for (int at = 0; at < n;)
        {
            const int m = std::min (kMaxBlock, n - at); if (next.load() && (! cur || fade <= 0)) take(); const bool leaving = next.load() != nullptr;
            if (cur)
            {
                setup();
                float* o[2] { tmp[0], tmp[1] }; cur->bpmTempo (0, (float) bpm); cur->renderBlock (o, (size_t) m, 1);
            }
            else for (auto& t : tmp) std::fill (t, t + m, 0.f);
            const bool fresh = first; if (first) { first = false; s[Cutoff] = v[Cutoff]; } const float cutHz = (s[Cutoff] += (v[Cutoff] - s[Cutoff]) * std::min (1.f, k * (float) m)); const bool filt = cutHz < 19500; if (filt) for (auto& f : cut) f.set (cutHz, .72, sr); for (auto& f : mid) f.set (1000, .7, sr);
            const float drv = v[Drive] / 100, pre = 1 + drv * drv * 14 + drv * 2, post = std::pow (pre, -.62f), gl = std::pow (10.f, v[LowG] / 20) - 1, gm = std::pow (10.f, v[MidG] / 20) - 1, gh = std::pow (10.f, v[HighG] / 20) - 1, vol = std::pow (10.f, v[Volume] / 20); if (fresh) { s[LowG] = gl; s[MidG] = gm; s[HighG] = gh; s[Volume] = vol; s[Drive] = drv; for (int i : { Trem, Chorus, Echo, Reverb, Width }) s[i] = v[i] / 100; }
            for (int q = 0; q < m; ++q)
            {
                if (leaving) fade = std::max (0.f, fade - (float) (1 / (.008 * sr))); auto sm = [&] (int i, float t) { return s[i] += (t - s[i]) * k; };
                const float G[4] { sm (LowG, gl), sm (MidG, gm), sm (HighG, gh), sm (Volume, vol) }, sD = sm (Drive, drv), sT = sm (Trem, v[Trem] / 100), sC = sm (Chorus, v[Chorus] / 100), sE = sm (Echo, v[Echo] / 100), sR = sm (Reverb, v[Reverb] / 100), sW = sm (Width, v[Width] / 100); float y[2] { tmp[0][q] * fade, tmp[1][q] * fade };
                for (int c = 0; c < 2; ++c) { float x = y[c]; lpL[c] += (x - lpL[c]) * kL; lpH[c] += (x - lpH[c]) * kH; x += lpL[c] * G[0] + (float) mid[c].band (y[c]) * G[1] + (y[c] - lpH[c]) * G[2]; if (filt) x = (float) cut[c].low (x); if (sD > .0005f) { const float d = std::tanh (x * pre * 1.4f) / 1.4f * post; const float w = std::min (1.f, sD * 12); x += (d - x) * w; } y[c] = x; }
                const float M = .5f * (y[0] + y[1]), S = .5f * (y[0] - y[1]) * sW; float a = (M + S) * G[3], b = (M - S) * G[3];
                tph = wrap (tph + v[TremRate] / sr); if (sT > .001f) { const float t = sT * .5f * sn (tph); a *= 1 - sT * .5f + t; b *= 1 - sT * .5f - t; }
                cb[0][(size_t) cp] = a; cb[1][(size_t) cp] = b; const int N = (int) cb[0].size(); cph = wrap (cph + .6 / sr); if (sC > .001f) { auto rd = [&] (int c, double ph) { double x = cp - (.011 + .0032 * sn (ph)) * sr; if (x < 0) x += N; const int i = (int) x; const float f = (float) (x - i); return cb[c][(size_t) (i % N)] * (1 - f) + cb[c][(size_t) ((i + 1) % N)] * f; }; const float x = rd (0, cph), z = rd (1, cph + .33), w = sC * .6f; a = a * (1 - w * .3f) + x * w; b = b * (1 - w * .3f) + z * w; } if (++cp >= N) cp = 0;
                { const size_t E = eb[0].size(), r = ((size_t) ep + E - ed) % E; const float x = eb[0][r], z = eb[1][r]; eb[0][(size_t) ep] = .5f * (a + b) * sE + z * .42f; eb[1][(size_t) ep] = x * .8f; if (++ep >= (int) E) ep = 0; a += x * .7f; b += z * .7f; }
                float x = 0, z = 0; space.go ((a + b) * .5f * (sR > .001f ? 1 : 0), x, z); a += x * sR; b += z * sR;
                for (int c = 0; c < 2; ++c) { float& u = c ? b : a; const float w = hc * (hy[c] + u - hz[c]); hz[c] = u; hy[c] = std::abs (w) < 1e-15f ? 0 : w; u = soft (hy[c]); } L[at + q] = a; R[at + q] = b;
            }
            at += m;
        }
    }
};
}
