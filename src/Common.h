// Candilix DnB instruments - parts shared by the bass and the keys. Plain C++, no host code. AGPL-3.0-or-later.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

struct Param { const char *id, *name, *group; float lo, hi, def; const char* const* choices; const char* unit; float skew; const char* tip; };     // choices end with nullptr
struct Preset { const char *name, *group; std::vector<std::pair<int, float>> v; };
constexpr double kPi = 3.14159265358979323846, kTau = 2 * kPi;

static const char* const kRates[] { "1 bar", "1/2", "1/4 dot", "1/4", "1/8 dot", "1/4 trip", "1/8", "1/8 trip", "1/16", "1/32", nullptr };
static const double kBeats[] { 4, 2, 1.5, 1, .75, 2.0 / 3, .5, 1.0 / 3, .25, .125 };

inline double wrap (double p) { return p - std::floor (p); }
inline double blep (double t, double d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
inline double saw (double p, double d) { return 2 * p - 1 - blep (p, d); }
inline double pulse (double p, double d, double w) { return (p < w ? 1 : -1) + blep (p, d) - blep (wrap (p + 1 - w), d); }
inline float soft (float x) { const float a = std::abs (x); return a < .7f ? x : std::copysign (.7f + .3f * std::tanh ((a - .7f) / .3f), x); }       // clean until loud, never past 1

struct Svf      // zero-delay state variable filter
{
    double a = 0, b = 0, g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0;
    void set (double hz, double q, double sr) { g = std::tan (kPi * std::clamp (hz, 10.0, sr * .45) / sr); k = 1 / q; a1 = 1 / (1 + g * (g + k)); a2 = g * a1; a3 = g * a2; }
    void go (double x, double& lp, double& bp, double& hp) { const double v3 = x - b, v1 = a1 * a + a2 * v3, v2 = b + a2 * a + a3 * v3; a = 2 * v1 - a; b = 2 * v2 - b; lp = v2; bp = v1; hp = x - k * v1 - v2; }
    double low (double x) { double l, p, h; go (x, l, p, h); return l; }
    double high (double x) { double l, p, h; go (x, l, p, h); return h; }
    double band (double x) { double l, p, h; go (x, l, p, h); return p * k; }
};

struct Env
{
    enum { Off, A, D, R } st = Off; double v = 0, ca = 0, cd = 0, cr = 0, s = 1;
    void set (double a, double d, double sus, double r, double sr) { auto c = [sr] (double t) { return 1 - std::exp (-1 / (std::max (.0008, t) * sr)); }; ca = c (a * .6); cd = c (d * .35); cr = c (r * .28); s = sus; }
    void on() { st = A; }
    void off() { if (st != Off) st = R; }
    double go()
    {
        switch (st) { case A: v += ca * (1.25 - v); if (v >= 1) { v = 1; st = D; } break; case D: v += cd * (s - v); if (s < 1e-4 && v < 2e-5) { v = 0; st = Off; } break; case R: v -= cr * v; if (v < 2e-5) { v = 0; st = Off; } break; default: break; }
        return v;
    }
};

struct Half     // 2x down-sampling
{
    static constexpr int N = 48; float h[N] {}, z[N * 2] {}; int p = 0;
    Half() { double s = 0; for (int i = 0; i < N; ++i) { const double t = i - (N - 1) / 2.0, x = .46 * t, w = .42 - .5 * std::cos (kTau * i / (N - 1)) + .08 * std::cos (2 * kTau * i / (N - 1)); h[i] = (float) (w * std::sin (kPi * x) / (kPi * x) * .46); s += h[i]; } for (auto& c : h) c /= (float) s; }
    float go (float a, float b) { for (float x : { a, b }) { p = p == 0 ? N - 1 : p - 1; z[p] = z[p + N] = x; } float s = 0; for (int i = 0; i < N; ++i) s += h[i] * z[p + i]; return s; }
};

struct Clock    // follows the host's beat while it plays, keeps going at the same speed when it stops
{
    double beat = 0, step = 0;
    void block (double ppq, double bpm, bool playing, double sr) { step = bpm / 60 / sr; if (playing) beat = ppq; }
    void next() { beat += step; }
    double phase (int rate) const { return wrap (beat / kBeats[rate]); }
};
