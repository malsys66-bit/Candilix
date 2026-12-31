#pragma once
#include "CandilixFx.h"
#if FX_DENOISE
extern "C" {
#include "specbleach_denoiser.h"
#include "rnnoise.h"
}
struct FX : FxBase {
    static Info info() { return { "DeNoise", "Restoration", "Takes out hiss, fans and room noise. Speech mode uses a small voice AI that runs on your PC.", "libspecbleach by Luciano Dato (LGPL), RNNoise by Jean-Marc Valin and Xiph (BSD)" }; }
    static vector<P> defs() { return { C ("mode", "Made for", "Music and any sound|Speech", 0, "Clean"), K ("amt", "Amount", "%", 0, 100, 60, 0, "Clean"), K ("sens", "Sensitivity", "dB", -12, 12, 0, 0, "Clean"), K ("smooth", "Smoothing", "%", 0, 100, 50, 0, "Clean"), K ("lo", "Low focus", "dB", -12, 12, 0, 0, "Focus"), K ("mid", "Middle focus", "dB", -12, 12, 0, 0, "Focus"), K ("hi", "High focus", "dB", -12, 12, 0, 0, "Focus"), S ("noise", "Hear only the noise", false, "Output"), K ("gain", "Output", "dB", -12, 12, 0, 0, "Output") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Light", { { "amt", 35.f } } }, { "Heavy", { { "amt", 90.f }, { "sens", 4.f } } }, { "Podcast voice", { { "mode", 1.f }, { "amt", 85.f } } }, { "Tape hiss", { { "hi", 6.f }, { "lo", -8.f }, { "amt", 65.f } } }, { "Air conditioner", { { "lo", 6.f }, { "mid", 3.f }, { "amt", 75.f } } } }; }
    specbleach_denoiser* h[2] {}; DenoiseState* rn[2] {}; int slat = 0, lat = 0; vector<float> bias; Delay dl[2], ds[2]; vector<float> last; float vad = 0;
    struct RS { juce::WindowedSincInterpolator up, dn; vector<float> q48, o48, outq; } rs[2]; int fill = 0; double ratio = 1;
    void freeAll() { for (int c = 0; c < 2; ++c) { if (h[c]) specbleach_denoiser_free (h[c]); if (rn[c]) rnnoise_destroy (rn[c]); h[c] = nullptr; rn[c] = nullptr; } } ~FX() override { freeAll(); }
    void prepare (double s) override { sr = s; freeAll(); last.clear(); for (int c = 0; c < 2; ++c) { h[c] = specbleach_denoiser_initialize ((uint32_t) s, SPB_FRAME, 0); rn[c] = rnnoise_create (nullptr); } slat = h[0] ? (int) specbleach_denoiser_get_latency (h[0]) : 0; bias.assign (h[0] ? specbleach_denoiser_get_noise_profile_size (h[0]) : 0, 0.f);
        ratio = s / 48000.0; rlat = (int) std::ceil (s * .035); lat = std::max (slat, rlat); for (int c = 0; c < 2; ++c) { dl[c].init (lat + 128); ds[c].init (lat + 128); rs[c].up.reset(); rs[c].dn.reset(); rs[c].q48.clear(); rs[c].o48.clear(); rs[c].outq.assign ((size_t) 0, 0.f); inq[c].clear(); } primed = false; }
    int rlat = 0; bool primed = false; vector<float> inq[2]; int latency() const override { return lat; }
    void process (float* L, float* R, int n) override {
        float* io[2] { L, R }; float dry[2][64], wet[2][64]; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { dl[c].push (io[c][i]); dry[c][i] = dl[c].at ((float) lat); }
        if (p[0] < .5f) { vector<float> q (p.begin(), p.begin() + 7); bool ch = q.size() != last.size(); if (! ch) for (size_t i = 0; i < q.size(); ++i) ch |= std::abs (q[i] - last[i]) > .05f;
            if (ch) { last = q; for (size_t k = 0; k < bias.size(); ++k) { float hz = float (k * sr * .5 / std::max<size_t> (1, bias.size() - 1)), x = std::log2 (std::max (hz, 20.f) / 700.f) / 2.3f; bias[k] = p[5] * std::exp (-x * x) + (x < 0 ? p[4] : p[6]) * (1 - std::exp (-x * x)); }
                SpecbleachDenoiserParameters a = specbleach_denoiser_get_default_parameters(); a.learn_noise = SPECBLEACH_LEARN_OFF; a.reduction_gain = gn (-p[1] * .36f); a.tonal_reduction_gain = a.reduction_gain; a.smoothing_factor = p[3] * .01f; a.smoothing_mode = SPECBLEACH_SMOOTHING_TEMPORAL; a.adaptive_noise = true; a.noise_estimation_method = SPECBLEACH_NOISE_ESTIMATION_SPP_MMSE; a.masking_depth = .3f; a.suppression_strength = .35f + .45f * p[1] * .01f; a.noise_profile_scale = gn (2 * (p[2] + 5)); a.transient_protection_enable = true; a.reduction_curve_bias = bias.data(); a.reduction_curve_enabled = true; a.reduction_curve_size = (uint32_t) bias.size(); for (auto* x : h) if (x) specbleach_denoiser_load_parameters (x, &a, SPECBLEACH_PARAMETERS_SIZE); }
            for (int c = 0; c < 2; ++c) { if (! h[c] || ! specbleach_denoiser_process (h[c], (uint32_t) n, io[c], wet[c])) std::copy (io[c], io[c] + n, wet[c]); for (int i = 0; i < n; ++i) { ds[c].push (wet[c][i]); wet[c][i] = ds[c].at (float (lat - slat)); } } }
        else { float mixW = std::pow (p[1] * .01f, .6f); for (int c = 0; c < 2; ++c) { auto& r = rs[c]; auto& iq = inq[c]; iq.insert (iq.end(), io[c], io[c] + n);
                if (! primed) { r.outq.assign (size_t (rlat - (int) std::ceil (480 * ratio) - (std::abs (ratio - 1) < 1e-6 ? 480 : 0) + 0), 0.f); if (std::abs (ratio - 1) < 1e-6) r.outq.assign ((size_t) (rlat - 480), 0.f); else { double l = r.up.getBaseLatency() * ratio + r.dn.getBaseLatency() * ratio + 480 * ratio; r.outq.assign ((size_t) std::max (0.0, rlat - l), 0.f); } }
                if (std::abs (ratio - 1) < 1e-6) { r.q48.insert (r.q48.end(), iq.begin(), iq.end()); iq.clear(); }
                else { int out = (int) ((iq.size() - 4) / ratio); if ((int) iq.size() > 8 && out > 0) { size_t o = r.q48.size(); r.q48.resize (o + (size_t) out); int used = r.up.process (ratio, iq.data(), r.q48.data() + o, out, (int) iq.size(), 0); iq.erase (iq.begin(), iq.begin() + std::min (used, (int) iq.size())); } }
                while (r.q48.size() >= 480) { float a[480], b[480]; for (int i = 0; i < 480; ++i) a[i] = r.q48[(size_t) i] * 32768; vad = rnnoise_process_frame (rn[c], b, a); size_t o = r.o48.size(); r.o48.resize (o + 480); for (int i = 0; i < 480; ++i) r.o48[o + (size_t) i] = b[i] / 32768; r.q48.erase (r.q48.begin(), r.q48.begin() + 480); }
                if (std::abs (ratio - 1) < 1e-6) { r.outq.insert (r.outq.end(), r.o48.begin(), r.o48.end()); r.o48.clear(); }
                else { int out = (int) ((double) r.o48.size() * ratio) - 8; if (out > 0) { size_t o = r.outq.size(); r.outq.resize (o + (size_t) out); int used = r.dn.process (1 / ratio, r.o48.data(), r.outq.data() + o, out, (int) r.o48.size(), 0); r.o48.erase (r.o48.begin(), r.o48.begin() + std::min (used, (int) r.o48.size())); } }
                for (int i = 0; i < n; ++i) wet[c][i] = 0; int have = std::min (n, (int) r.outq.size()); std::copy (r.outq.begin(), r.outq.begin() + have, wet[c] + (n - have)); r.outq.erase (r.outq.begin(), r.outq.begin() + have); for (int i = 0; i < n; ++i) { ds[c].push (wet[c][i]); wet[c][i] = ds[c].at (float (lat - rlat)); wet[c][i] = dry[c][i] + (wet[c][i] - dry[c][i]) * mixW; } } primed = true; }
        float g = gn (p[8]); bool hear = p[7] > .5f; for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) io[c][i] = g * (hear ? dry[c][i] - wet[c][i] : wet[c][i]); }
    static constexpr float SPB_FRAME = 40.f; };
#elif FX_DEREVERB
struct FX : FxBase { // late-reverberation spectral suppression, after Lebart and Habets
    static Info info() { return { "DeReverb", "Restoration", "Dries out a voice recorded in an echoey room.", "Candilix" }; }
    static vector<P> defs() { return { K ("amt", "Amount", "%", 0, 100, 60, 0, "Dry it out"), K ("t60", "Room length", "s", .15f, 3, .7f, .8f, "Dry it out"), K ("lo", "Low focus", "dB", -12, 12, 0, 0, "Focus"), K ("hi", "High focus", "dB", -12, 12, 0, 0, "Focus"), S ("listen", "Hear only the room", false, "Output"), K ("gain", "Output", "dB", -12, 12, 0, 0, "Output") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Small room", { { "t60", .35f } } }, { "Kitchen or bathroom", { { "t60", .9f }, { "amt", 80.f }, { "hi", 3.f } } }, { "Big hall", { { "t60", 1.8f }, { "amt", 75.f } } } }; }
    Stft st; vector<float> psd[8], late, g; int w = 0; int latency() const override { return 2048; } double tail() const override { return .1; } void prepare (double s) override { sr = s; st.init (11); for (auto& q : psd) q.assign (1025, 0.f); late.assign (1025, 0.f); g.assign (1025, 1.f); w = 0; }
    void process (float* L, float* R, int n) override { float hop = float (st.H / sr); int D = juce::jlimit (1, 7, juce::roundToInt (.045f / hop)); float decay = std::exp (-2 * 6.908f / p[1] * hop * D), a = std::exp (-hop / .03f), over = 1 + 3.2f * p[0] * .01f, fl = gn (-28 * p[0] * .01f), og = gn (p[5]); bool hear = p[4] > .5f;
        st.run (L, R, n, [&] (cplx* x, cplx* y, int m) { for (int k = 0; k < m; ++k) { float e = .5f * (std::norm (x[k]) + std::norm (y[k])); size_t i = (size_t) k; float pv = psd[(w + 7) & 7][i]; psd[w][i] = e + a * (pv - e); late[i] = decay * psd[(w + 8 - D) & 7][i]; float hz = float (k * sr / st.N), f = hz < 900 ? gn (p[2]) : gn (p[3]); float want = p[0] < .5f ? 1.f : std::sqrt (std::max (0.f, 1 - over * f * late[i] / (e + 1e-14f))); want = std::max (want, fl); g[i] = want > g[i] ? want + .15f * (g[i] - want) : want + .62f * (g[i] - want); float q = hear ? 1 - g[i] : g[i]; x[k] *= q * og; y[k] *= q * og; } w = (w + 1) & 7; }); } };
#elif FX_DECLICK || FX_DECLIP
// Finds damaged samples, then rebuilds them by least-squares autoregressive interpolation (Janssen, Veldhuis and Vries, 1986)
struct FX : FxBase {
#if FX_DECLICK
    static Info info() { return { "Click Remover", "Restoration", "Repairs clicks, pops and vinyl crackle as it plays.", "Candilix" }; }
    static vector<P> defs() { return { K ("sens", "Sensitivity", "%", 0, 100, 50, 0, "Repair"), K ("size", "Largest click", "ms", .1f, 3, 1, 0, "Repair"), S ("listen", "Hear only the clicks", false, "Repair") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Vinyl crackle", { { "sens", 68.f }, { "size", .8f } } }, { "Big pops", { { "sens", 40.f }, { "size", 3.f } } }, { "Mouth clicks", { { "sens", 60.f }, { "size", 1.5f } } } }; }
#else
    static Info info() { return { "DeClipper", "Restoration", "Rebuilds the flattened tops of audio recorded too loud.", "Candilix" }; }
    static vector<P> defs() { return { K ("thr", "Clip level", "dB", -24, 0, -.3f, 0, "Repair"), S ("aut", "Find the level for me", true, "Repair"), K ("gain", "Room for peaks", "dB", -24, 0, -6, 0, "Repair") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Badly clipped", { { "gain", -10.f } } }, { "Set by hand", { { "aut", 0.f }, { "thr", -3.f } } } }; }
#endif
    static constexpr int B = 2048, O = 32, M = 512; vector<float> hist[2], outb[2]; int pos = 0; float top[2] {}; int latency() const override { return B + M; } int fixed = 0;
    void prepare (double s) override { sr = s; for (int c = 0; c < 2; ++c) { hist[c].assign ((size_t) (B + 2 * M), 0.f); outb[c].assign ((size_t) B, 0.f); top[c] = 0; } pos = 0; }
    static bool ar (const vector<double>& x, vector<double>& a) { int n = (int) x.size(); double r[O + 1]; for (int k = 0; k <= O; ++k) { r[k] = 0; for (int i = k; i < n; ++i) r[k] += x[(size_t) i] * x[size_t (i - k)]; } if (r[0] < 1e-9) return false; r[0] *= 1.00001; a.assign (O + 1, 0.0); a[0] = 1; double e = r[0]; for (int i = 1; i <= O; ++i) { double k = r[i]; for (int j = 1; j < i; ++j) k += a[(size_t) j] * r[i - j]; k = -k / e; auto t = a; for (int j = 1; j < i; ++j) t[(size_t) j] = a[(size_t) j] + k * a[size_t (i - j)]; t[(size_t) i] = k; a = t; e *= 1 - k * k; if (e <= 0) return false; } return true; }
    static void fill (vector<double>& x, const vector<int>& u, const vector<double>& a) { int m = (int) u.size(); if (! m) return; double b[O + 1]; for (int l = 0; l <= O; ++l) { b[l] = 0; for (int i = 0; i + l <= O; ++i) b[l] += a[(size_t) i] * a[size_t (i + l)]; } vector<char> miss (x.size(), 0); for (int i : u) miss[(size_t) i] = 1;
        vector<double> A ((size_t) (m * m), 0.0), y ((size_t) m, 0.0); for (int i = 0; i < m; ++i) { for (int j = 0; j < m; ++j) { int d = std::abs (u[(size_t) i] - u[(size_t) j]); if (d <= O) A[size_t (i * m + j)] = b[d]; } A[size_t (i * m + i)] *= 1.0000001; for (int l = -O; l <= O; ++l) { int k = u[(size_t) i] + l; if (k >= 0 && k < (int) x.size() && ! miss[(size_t) k]) y[(size_t) i] -= b[std::abs (l)] * x[(size_t) k]; } }
        for (int j = 0; j < m; ++j) { double s = A[size_t (j * m + j)]; for (int k = 0; k < j; ++k) s -= A[size_t (j * m + k)] * A[size_t (j * m + k)]; if (s <= 1e-12) return; s = std::sqrt (s); A[size_t (j * m + j)] = s; for (int i = j + 1; i < m; ++i) { double t = A[size_t (i * m + j)]; for (int k = std::max (0, 0); k < j; ++k) t -= A[size_t (i * m + k)] * A[size_t (j * m + k)]; A[size_t (i * m + j)] = t / s; } }
        for (int i = 0; i < m; ++i) { double t = y[(size_t) i]; for (int k = 0; k < i; ++k) t -= A[size_t (i * m + k)] * y[(size_t) k]; y[(size_t) i] = t / A[size_t (i * m + i)]; } for (int i = m - 1; i >= 0; --i) { double t = y[(size_t) i]; for (int k = i + 1; k < m; ++k) t -= A[size_t (k * m + i)] * y[(size_t) k]; y[(size_t) i] = t / A[size_t (i * m + i)]; } for (int i = 0; i < m; ++i) x[(size_t) u[(size_t) i]] = y[(size_t) i]; }
    void block (int c) { auto& H = hist[c]; vector<double> x (H.begin(), H.end()), a; vector<char> bad (x.size(), 0); int N = (int) x.size();
#if FX_DECLICK
        if (ar (x, a)) { vector<double> e ((size_t) N, 0.0), s; for (int i = O; i < N; ++i) for (int k = 0; k <= O; ++k) e[(size_t) i] += a[(size_t) k] * x[size_t (i - k)]; for (double v : e) s.push_back (std::abs (v)); double thr = 22 - 17.5 * p[0] * .01; int hop = 256; for (int q = 0; q < N; q += hop) { int lo = std::max (O, q - 256), hi = std::min (N, q + hop + 256); vector<double> t (s.begin() + lo, s.begin() + hi); std::nth_element (t.begin(), t.begin() + (long) t.size() / 2, t.end()); double md = t[t.size() / 2] / .6745 + 1e-7; for (int i = std::max (O, q); i < std::min (N, q + hop); ++i) if (s[(size_t) i] > thr * md) bad[(size_t) i] = 1; }
            int mx = std::max (4, int (sr * .001 * p[1])), i = O; while (i < N) { if (! bad[(size_t) i]) { ++i; continue; } int j = i, l = i; while (j < N && j - l <= 12) { if (bad[(size_t) j]) l = j; ++j; } int s0 = std::max (O, i - 3), e0 = std::min (N - 1, l + 3); if (e0 - s0 + 1 <= mx + 6) for (int k = s0; k <= e0; ++k) bad[(size_t) k] = 1; else for (int k = i; k <= l; ++k) bad[(size_t) k] = 0; i = l + 4; } }
        int rounds = 2;
#else
        float pk = 0; for (float v : H) pk = std::max (pk, std::abs (v)); top[c] = std::max (pk, top[c] * .995f); double lim = p[1] > .5f ? top[c] * .985 : gn (p[0]); if (p[1] > .5f) { int near = 0; for (float v : H) near += std::abs (v) > lim; int runs = 0, r = 0; for (float v : H) { if (std::abs (v) > lim) { if (++r == 3) ++runs; } else r = 0; } if (runs < 1 || pk < .05f) lim = 10; }
        for (int i = 0; i < N; ++i) if (std::abs (x[(size_t) i]) >= lim) bad[(size_t) i] = 1; int rounds = 3;
#endif
        vector<int> u; for (int i = O; i < N - O; ++i) if (bad[(size_t) i]) u.push_back (i); fixed = (int) u.size(); if (! u.empty() && (int) u.size() < N * 9 / 20) { vector<double> y = x; for (int r = 0; r < rounds; ++r) { if (! ar (y, a)) break;
                size_t q = 0; while (q < u.size()) { vector<int> g; size_t z = q; g.push_back (u[z++]); while (z < u.size() && u[z] - u[z - 1] <= O && g.size() < 420) g.push_back (u[z++]); fill (y, g, a); q = z; } }
            for (int i : u) { double v = y[(size_t) i], o = x[(size_t) i]; if (! std::isfinite (v)) v = o;
#if FX_DECLIP
                v = o > 0 ? juce::jlimit (o, o * 3, v) : juce::jlimit (o * 3, o, v);
#else
                v = juce::jlimit (-4.0, 4.0, v);
#endif
                x[(size_t) i] = v; } }
        for (int i = 0; i < B; ++i) outb[c][(size_t) i] = (float) x[size_t (M + i)]; }
    void process (float* L, float* R, int n) override { float* io[2] { L, R };
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { float in = io[c][i]; float o = outb[c][(size_t) pos];
#if FX_DECLICK
                if (p[2] > .5f) o = dry[c][(size_t) pos] - o;
#else
                o *= gn (p[2]);
#endif
                io[c][i] = o; hist[c][size_t (2 * M + pos)] = in; }
            if (++pos == B) { pos = 0; for (int c = 0; c < 2; ++c) { for (int k = 0; k < B; ++k) dry[c][(size_t) k] = hist[c][size_t (M + k)]; block (c); std::copy (hist[c].begin() + B, hist[c].end(), hist[c].begin()); } gr[0] = std::min (24.f, fixed * .1f); } } }
    vector<float> dry[2] { vector<float> (B, 0.f), vector<float> (B, 0.f) }; };
#endif
