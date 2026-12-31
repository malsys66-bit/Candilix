// Candilix Effects - shared engine base. (C) 2026 Mark Lindley (Candilix), GNU GPL v3 or later.
#pragma once
#include <juce_dsp/juce_dsp.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <atomic>
#include <cmath>
#include <complex>
#include <vector>
using std::vector; using cplx = std::complex<float>;
struct P { const char *id, *name, *unit; float lo, hi, def, mid; const char* choices; const char* group; }; // mid=0: linear. choices "a|b|c"; "on" = switch
struct Preset { const char* name; vector<std::pair<const char*, float>> v; };
inline P K (const char* id, const char* n, const char* u, float lo, float hi, float d, float mid, const char* g) { return { id, n, u, lo, hi, d, mid, nullptr, g }; }
inline P C (const char* id, const char* n, const char* ch, int d, const char* g) { int c = 1; for (auto* s = ch; *s; ++s) c += *s == '|'; return { id, n, "", 0, float (c - 1), (float) d, 0, ch, g }; }
inline P S (const char* id, const char* n, bool d, const char* g) { return { id, n, "", 0, 1, d ? 1.f : 0.f, 0, "on", g }; }
struct Info { const char *name, *cat, *about, *credit; };
struct FxBase
{
    double sr = 48000; vector<float> p; // smoothed values, order of defs()
    std::atomic<float> gr[4] {}; int numGr = 0; const char* grNames[4] { "Reduction", "", "", "" }; // dB, positive = reduction
    std::atomic<float> read[8] {}; // read-outs for special displays
    virtual ~FxBase() = default;
    virtual void prepare (double s) { sr = s; }
    virtual void process (float* L, float* R, int n) = 0; // n <= 64
    virtual int latency() const { return 0; }
    virtual bool hasCurve() const { return false; }
    virtual float curve (const vector<float>&, float) const { return 0; } // dB at Hz, from raw parameters (UI thread)
    virtual double tail() const { return 0; }
};
inline float dB (float g) { return 20.f * std::log10 (std::max (g, 1e-9f)); }
inline float gn (float d) { return std::pow (10.f, d * 0.05f); }
constexpr float PI = 3.14159265358979f;
struct Bq
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    float operator() (float x) { double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; }
    void clear() { z1 = z2 = 0; }
    enum T { LP, HP, BP, NOTCH, PEAK, LS, HS };
    void set (T t, double sr, double f, double q, double g = 0)
    {
        f = juce::jlimit (5.0, sr * 0.49, f); double w = 2 * 3.141592653589793 * f / sr, c = std::cos (w), s = std::sin (w), al = s / (2 * q), A = std::pow (10.0, g / 40), a0 = 1;
        switch (t) {
            case LP: b1 = 1 - c; b0 = b2 = b1 / 2; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
            case HP: b1 = -(1 + c); b0 = b2 = (1 + c) / 2; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
            case BP: b0 = al; b1 = 0; b2 = -al; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
            case NOTCH: b0 = b2 = 1; b1 = -2 * c; a0 = 1 + al; a1 = -2 * c; a2 = 1 - al; break;
            case PEAK: b0 = 1 + al * A; b1 = -2 * c; b2 = 1 - al * A; a0 = 1 + al / A; a1 = -2 * c; a2 = 1 - al / A; break;
            case LS: { double r = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) - (A - 1) * c + r); b1 = 2 * A * ((A - 1) - (A + 1) * c); b2 = A * ((A + 1) - (A - 1) * c - r); a0 = (A + 1) + (A - 1) * c + r; a1 = -2 * ((A - 1) + (A + 1) * c); a2 = (A + 1) + (A - 1) * c - r; break; }
            case HS: { double r = 2 * std::sqrt (A) * al; b0 = A * ((A + 1) + (A - 1) * c + r); b1 = -2 * A * ((A - 1) + (A + 1) * c); b2 = A * ((A + 1) + (A - 1) * c - r); a0 = (A + 1) - (A - 1) * c + r; a1 = 2 * ((A - 1) - (A + 1) * c); a2 = (A + 1) - (A - 1) * c - r; break; }
        }
        b0 /= a0; b1 /= a0; b2 /= a0; a1 /= a0; a2 /= a0;
    }
    double mag (double f, double sr) const { std::complex<double> z = std::polar (1.0, -2 * 3.141592653589793 * f / sr); return std::abs ((b0 + b1 * z + b2 * z * z) / (1.0 + a1 * z + a2 * z * z)); }
};
struct Bq2 { Bq l, r; void set (Bq::T t, double sr, double f, double q, double g = 0) { l.set (t, sr, f, q, g); auto a = r.z1, b = r.z2; r = l; r.z1 = a; r.z2 = b; } void run (float& a, float& b) { a = l (a); b = r (b); } void clear() { l.clear(); r.clear(); } };
struct Env { float e = 0, a = 0, r = 0; void set (double sr, float ams, float rms) { a = std::exp (-1.f / float (sr * 0.001 * std::max (ams, 0.01f))); r = std::exp (-1.f / float (sr * 0.001 * std::max (rms, 0.1f))); } float operator() (float x) { e = x + (x > e ? a : r) * (e - x); return e; } };
struct Delay
{
    vector<float> b; int w = 0;
    void init (int n) { b.assign ((size_t) juce::nextPowerOfTwo (n + 8), 0.f); w = 0; }
    void push (float x) { b[(size_t) w] = x; w = (w + 1) & int (b.size() - 1); }
    float at (float d) const { int i = (int) d; float f = d - i; int m = int (b.size() - 1); auto g = [&] (int k) { return b[size_t ((w - 1 - k) & m)]; }; float y0 = g (std::max (i - 1, 0)), y1 = g (i), y2 = g (i + 1), y3 = g (i + 2), c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2); return ((c3 * f + c2) * f + c1) * f + y1; }
};
// 75% overlap, sqrt-Hann in and out. fn (left bins, right bins, count)
struct Stft
{
    int N = 0, H = 0, pos = 0, cnt = 0; std::unique_ptr<juce::dsp::FFT> fft; vector<float> win, in[2], out[2], t[2];
    void init (int order) { N = 1 << order; H = N / 4; fft = std::make_unique<juce::dsp::FFT> (order); win.resize ((size_t) N); for (int i = 0; i < N; ++i) win[(size_t) i] = std::sqrt (.5f - .5f * std::cos (2 * PI * i / N)); for (int c = 0; c < 2; ++c) { in[c].assign ((size_t) N, 0.f); out[c].assign ((size_t) N, 0.f); t[c].assign ((size_t) N * 2, 0.f); } pos = cnt = 0; }
    template <class F> void run (float* L, float* R, int n, F&& fn)
    {
        float* io[2] { L, R };
        for (int i = 0; i < n; ++i)
        {
            for (int c = 0; c < 2; ++c) { in[c][(size_t) pos] = io[c][i]; io[c][i] = out[c][(size_t) pos]; out[c][(size_t) pos] = 0; }
            pos = (pos + 1) % N;
            if (++cnt == H)
            {
                cnt = 0;
                for (int c = 0; c < 2; ++c) { for (int k = 0; k < N; ++k) t[c][(size_t) k] = in[c][size_t ((pos + k) % N)] * win[(size_t) k]; std::fill (t[c].begin() + N, t[c].end(), 0.f); fft->performRealOnlyForwardTransform (t[c].data()); }
                fn (reinterpret_cast<cplx*> (t[0].data()), reinterpret_cast<cplx*> (t[1].data()), N / 2 + 1);
                for (int c = 0; c < 2; ++c) { auto* z = reinterpret_cast<cplx*> (t[c].data()); for (int k = 1; k < N / 2; ++k) z[N - k] = std::conj (z[k]); fft->performRealOnlyInverseTransform (t[c].data()); for (int k = 0; k < N; ++k) out[c][size_t ((pos + k) % N)] += t[c][(size_t) k] * win[(size_t) k] * 0.5f; }
            }
        }
    }
};
// steady gain computer, dB in, dB of change out. soft knee
inline float compDb (float x, float thr, float ratio, float knee) { float o = x - thr; if (o <= -knee / 2) return 0; float s = 1.f / ratio - 1.f; if (o < knee / 2) return s * (o + knee / 2) * (o + knee / 2) / (2 * knee); return s * o; }
struct Comp { Env env; float g = 0; void set (double sr, float a, float r) { env.set (sr, a, r); } float operator() (float peak, float thr, float ratio, float knee = 6) { float want = -compDb (dB (peak), thr, ratio, knee); g = -env (want); return g; } }; // returns dB (<=0), smooth in dB
struct Peak // look-ahead limiter that also sees the peaks between samples (4x interpolation)
{
    static constexpr int T = 12; vector<float> l, r, g, box; int w = 0, gw = 0, len = 0, ln = 0; float gain = 1, red = 0; double sum = 0; float hl[T] {}, hr[T] {}, co[3][T]; int hp = 0;
    static int lat (double sr) { return (int) (sr * .003) + T / 2; }
    void init (double sr) { len = (int) (sr * .003); ln = lat (sr); l.assign ((size_t) ln, 0.f); r = l; g.assign ((size_t) len, 1.f); box = g; sum = len; w = gw = hp = 0; gain = 1; std::memset (hl, 0, sizeof hl); std::memset (hr, 0, sizeof hr); for (int k = 0; k < 3; ++k) for (int i = 0; i < T; ++i) { float x = i - (T / 2 - 1) - (k + 1) * .25f, s = std::abs (x) < 1e-5f ? 1.f : std::sin (PI * x) / (PI * x), q = x / (T / 2); co[k][i] = s * (std::abs (q) < 1 ? std::cos (PI * q * .5f) * std::cos (PI * q * .5f) : 0.f); } }
    void run (float& a, float& b, float ceil, float relMs, double sr)
    {
        hl[hp] = a; hr[hp] = b; hp = (hp + 1) % T; int mid = (hp + T / 2 - 1) % T; float pk = std::max (std::abs (hl[mid]), std::abs (hr[mid]));
        if (pk > ceil * .5f) for (auto& c : co) { float x = 0, y = 0; for (int i = 0; i < T; ++i) { int q = (hp + i) % T; x += c[i] * hl[q]; y += c[i] * hr[q]; } pk = std::max (pk, std::max (std::abs (x), std::abs (y))); }
        float rel = std::exp (-1.f / float (sr * .001 * relMs)), want = pk > ceil ? ceil / pk : 1.f; g[(size_t) gw] = want; float mn = 1; if (gain < .99999f || want < 1 || hot > 0) { for (float x : g) mn = std::min (mn, x); hot = mn < 1 ? len : std::max (0, hot - 1); } gain = mn < gain ? mn : mn + rel * (gain - mn); sum += gain - box[(size_t) gw]; box[(size_t) gw] = gain; gw = (gw + 1) % len;
        float s = std::min (1.f, float (sum / len)); std::swap (a, l[(size_t) w]); std::swap (b, r[(size_t) w]); w = (w + 1) % ln; a = juce::jlimit (-ceil, ceil, a * s); b = juce::jlimit (-ceil, ceil, b * s); red = -dB (s);
    }
    int hot = 0;
};
