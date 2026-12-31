#pragma once
#include "CandilixFx.h"
#if FX_DEESSER
struct FX : FxBase {
    static Info info() { return { "De-Esser", "Dynamics", "Softens harsh S and T sounds in vocals.", "Candilix" }; }
    static vector<P> defs() { return { C ("mode", "Mode", "Multiband|Broadband", 0, "De-ess"), K ("thr", "Threshold", "dB", -60, 0, -30, 0, "De-ess"), K ("freq", "Centre", "Hz", 1500, 12000, 6500, 5500, "De-ess"), K ("bw", "Bandwidth", "Hz", 500, 8000, 4000, 3000, "De-ess"), K ("max", "Most cut", "dB", 0, 30, 14, 0, "De-ess"), S ("listen", "Listen to S", false, "Output") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Male vocal", { { "freq", 5500.f }, { "bw", 3500.f }, { "thr", -32.f } } }, { "Female vocal", { { "freq", 7500.f }, { "bw", 4500.f }, { "thr", -32.f } } }, { "Heavy lisp", { { "thr", -42.f }, { "max", 24.f } } }, { "Tame cymbals", { { "freq", 9500.f }, { "bw", 7000.f }, { "thr", -36.f }, { "max", 8.f } } } }; }
    Bq2 det, a, b; Comp c; void prepare (double s) override { sr = s; c.set (s, 0.5f, 60); numGr = 1; det.clear(); a.clear(); }
    void process (float* L, float* R, int n) override {
        det.set (Bq::BP, sr, p[2], juce::jlimit (0.3f, 12.f, p[2] / p[3])); a = a; a.set (Bq::BP, sr, p[2], juce::jlimit (0.3f, 12.f, p[2] / p[3])); float m = 0;
        for (int i = 0; i < n; ++i) { float l = L[i], r = R[i], x = l, y = r; det.run (x, y); float g = std::max (-p[4], c (std::max (std::abs (x), std::abs (y)), p[1], 8.f)), k = gn (g); m = std::min (m, g);
            if (p[5] > .5f) { L[i] = x * (1 - k); R[i] = y * (1 - k); } else if (p[0] < .5f) { L[i] = l + (k - 1) * x; R[i] = r + (k - 1) * y; } else { L[i] = l * k; R[i] = r * k; } }
        gr[0] = -m; } };
#elif FX_DYNAMICS
struct FX : FxBase {
    static Info info() { return { "Dynamics", "Dynamics", "Gate, compressor, expander and limiter in one.", "Candilix" }; }
    static vector<P> defs() { return { S ("gon", "On", false, "Gate"), K ("gthr", "Threshold", "dB", -90, 0, -50, 0, "Gate"), K ("gatt", "Attack", "ms", .1f, 100, 1, 8, "Gate"), K ("grel", "Release", "ms", 5, 2000, 120, 200, "Gate"), K ("ghold", "Hold", "ms", 0, 500, 60, 80, "Gate"),
        S ("con", "On", true, "Compressor"), K ("cthr", "Threshold", "dB", -60, 0, -20, 0, "Compressor"), K ("crat", "Ratio", ":1", 1, 30, 3, 5, "Compressor"), K ("catt", "Attack", "ms", .1f, 200, 10, 20, "Compressor"), K ("crel", "Release", "ms", 5, 2000, 120, 200, "Compressor"), K ("cgain", "Make-up", "dB", 0, 24, 3, 0, "Compressor"),
        S ("eon", "On", false, "Expander"), K ("ethr", "Threshold", "dB", -90, 0, -45, 0, "Expander"), K ("erat", "Ratio", ":1", 1, 10, 2, 3, "Expander"),
        S ("lon", "On", true, "Limiter"), K ("lthr", "Ceiling", "dB", -24, 0, -1, 0, "Limiter"), K ("lrel", "Release", "ms", 5, 1000, 80, 120, "Limiter") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Gentle vocal", { { "cthr", -24.f }, { "crat", 2.5f }, { "catt", 8.f }, { "crel", 150.f }, { "cgain", 4.f } } }, { "Punchy drums", { { "cthr", -18.f }, { "crat", 4.f }, { "catt", 25.f }, { "crel", 90.f }, { "cgain", 5.f } } }, { "Noise gate", { { "con", 0.f }, { "gon", 1.f }, { "gthr", -42.f } } }, { "Clean podcast", { { "eon", 1.f }, { "ethr", -48.f }, { "cthr", -24.f }, { "crat", 4.f }, { "cgain", 7.f } } }, { "Just limit", { { "con", 0.f }, { "lthr", -1.f } } } }; }
    Env ge, xe, pk; Comp c; Peak lim; int hold = 0; void prepare (double s) override { sr = s; lim.init (s); numGr = 3; grNames[0] = "Gate"; grNames[1] = "Comp"; grNames[2] = "Limit"; ge.e = 0; hold = 0; } int latency() const override { return Peak::lat (sr); }
    void process (float* L, float* R, int n) override {
        ge.set (sr, p[2], p[3]); c.set (sr, p[8], p[9]); xe.set (sr, 80, 5); pk.set (sr, .05f, 25); float mg = 0, mc = 0, ml = 0;
        for (int i = 0; i < n; ++i) { float x = std::max (std::abs (L[i]), std::abs (R[i])), lv = dB (pk (x)), g = 0;
            if (p[0] > .5f) { if (lv > p[1]) hold = int (sr * .001 * p[4]); else if (hold > 0) --hold; float o = ge (hold > 0 || lv > p[1] ? 1.f : 0.f); float d = std::max (dB (o), -90.f); g += d; mg = std::max (mg, -d); }
            if (p[11] > .5f) { float w = std::min (60.f, std::max (0.f, (p[12] - lv) * (p[13] - 1))); g -= xe (w); mg = std::max (mg, xe.e); }
            if (p[5] > .5f) { float d = c (x, p[6], p[7]); mc = std::max (mc, -d); g += d + p[10]; }
            float k = gn (g); L[i] *= k; R[i] *= k; lim.run (L[i], R[i], p[14] > .5f ? gn (p[15]) : 1000.f, p[16], sr); ml = std::max (ml, lim.red); }
        gr[0] = mg; gr[1] = mc; gr[2] = ml; } };
#elif FX_MULTIBAND
struct FX : FxBase {
    static Info info() { return { "Multiband Compressor", "Dynamics", "Four compressors, one for each part of the sound.", "Candilix, with JUCE crossover filters" }; }
    static vector<P> defs() { vector<P> v { K ("x1", "Low / Low-mid", "Hz", 40, 500, 120, 140, "Crossovers"), K ("x2", "Low-mid / High-mid", "Hz", 400, 4000, 1200, 1300, "Crossovers"), K ("x3", "High-mid / High", "Hz", 3000, 15000, 6000, 6500, "Crossovers"), K ("out", "Output", "dB", -18, 18, 0, 0, "Crossovers"), S ("lim", "Limiter", true, "Crossovers") };
        static const char* ids[4][6] { { "t1", "r1", "a1", "l1", "g1", "s1" }, { "t2", "r2", "a2", "l2", "g2", "s2" }, { "t3", "r3", "a3", "l3", "g3", "s3" }, { "t4", "r4", "a4", "l4", "g4", "s4" } }; static const char* gs[4] { "Low", "Low-mid", "High-mid", "High" };
        for (int b = 0; b < 4; ++b) { float at[] { 20, 12, 6, 3 }, re[] { 200, 150, 110, 80 }; v.push_back (K (ids[b][0], "Threshold", "dB", -60, 0, -22, 0, gs[b])); v.push_back (K (ids[b][1], "Ratio", ":1", 1, 20, 2.5f, 4, gs[b])); v.push_back (K (ids[b][2], "Attack", "ms", .1f, 200, at[b], 20, gs[b])); v.push_back (K (ids[b][3], "Release", "ms", 5, 1000, re[b], 150, gs[b])); v.push_back (K (ids[b][4], "Gain", "dB", -18, 18, 2, 0, gs[b])); v.push_back (S (ids[b][5], "Solo", false, gs[b])); } return v; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Club master", { { "t1", -26.f }, { "r1", 3.5f }, { "g1", 4.f }, { "t2", -22.f }, { "g2", 1.f }, { "t3", -24.f }, { "g3", 2.f }, { "t4", -28.f }, { "g4", 3.5f } } }, { "Radio loud", { { "t1", -30.f }, { "r1", 4.f }, { "g1", 6.f }, { "t2", -30.f }, { "r2", 4.f }, { "g2", 5.f }, { "t3", -30.f }, { "r3", 4.f }, { "g3", 6.f }, { "t4", -32.f }, { "r4", 4.f }, { "g4", 7.f } } }, { "Tighten bass", { { "t1", -30.f }, { "r1", 6.f }, { "g1", 3.f }, { "r2", 1.f }, { "g2", 0.f }, { "r3", 1.f }, { "g3", 0.f }, { "r4", 1.f }, { "g4", 0.f } } }, { "Soften harshness", { { "r1", 1.f }, { "g1", 0.f }, { "r2", 1.f }, { "g2", 0.f }, { "t3", -34.f }, { "r3", 4.f }, { "g3", 0.f }, { "t4", -36.f }, { "r4", 4.f }, { "g4", 0.f } } } }; }
    using LR = juce::dsp::LinkwitzRileyFilter<float>; LR f[3], ap[3]; Comp c[4]; Peak lim;
    void prepare (double s) override { sr = s; for (auto* q : { f, ap }) for (int i = 0; i < 3; ++i) { q[i].prepare ({ s, 64, 2 }); q[i].reset(); q[i].setType (q == f ? juce::dsp::LinkwitzRileyFilterType::lowpass : juce::dsp::LinkwitzRileyFilterType::allpass); } lim.init (s); numGr = 4; grNames[0] = "Low"; grNames[1] = "Low-mid"; grNames[2] = "High-mid"; grNames[3] = "High"; }
    int latency() const override { return Peak::lat (sr); }
    void process (float* L, float* R, int n) override {
        float x1 = p[0], x2 = std::max (p[1], x1 * 1.5f), x3 = std::min (std::max (p[2], x2 * 1.5f), float (sr * .45)); f[0].setCutoffFrequency (x2); f[1].setCutoffFrequency (x1); f[2].setCutoffFrequency (x3); ap[0].setCutoffFrequency (x3); ap[1].setCutoffFrequency (x1);
        bool any = false; for (int b = 0; b < 4; ++b) { any |= p[(size_t) (10 + b * 6)] > .5f; c[b].set (sr, p[(size_t) (7 + b * 6)], p[(size_t) (8 + b * 6)]); } float m[4] {}, og = gn (p[3]);
        for (int i = 0; i < n; ++i) { float b[4][2]; float* io[2] { L, R };
            for (int ch = 0; ch < 2; ++ch) { float lo, hi; f[0].processSample (ch, io[ch][i], lo, hi); lo = ap[0].processSample (ch, lo); hi = ap[1].processSample (ch, hi); f[1].processSample (ch, lo, b[0][ch], b[1][ch]); f[2].processSample (ch, hi, b[2][ch], b[3][ch]); }
            float o[2] {}; for (int k = 0; k < 4; ++k) { auto* q = &p[(size_t) (5 + k * 6)]; float d = c[k] (std::max (std::abs (b[k][0]), std::abs (b[k][1])), q[0], q[1]); m[k] = std::max (m[k], -d); if (any && q[5] < .5f) continue; float g = gn (d + q[4]); o[0] += b[k][0] * g; o[1] += b[k][1] * g; }
            L[i] = o[0] * og; R[i] = o[1] * og; lim.run (L[i], R[i], p[4] > .5f ? .891f : 1000.f, 80, sr); }
        for (int k = 0; k < 4; ++k) gr[k] = m[k]; } };
#elif FX_LEVELER
struct FX : FxBase {
    static Info info() { return { "Speech Leveler", "Dynamics", "Evens out quiet and loud talking, without raising the room noise.", "Candilix" }; }
    static vector<P> defs() { return { K ("target", "Target level", "dB", -36, -6, -18, 0, "Level"), K ("amount", "Amount", "%", 0, 100, 70, 0, "Level"), K ("boost", "Most boost", "dB", 0, 36, 18, 0, "Level"), K ("speed", "Speed", "ms", 50, 1500, 300, 350, "Level"), K ("gate", "Ignore below", "dB", -80, -20, -50, 0, "Level"), S ("comp", "Smooth peaks", true, "Level") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Podcast", { { "target", -17.f }, { "amount", 85.f } } }, { "Two people, one mic", { { "amount", 100.f }, { "boost", 22.f }, { "speed", 180.f } } }, { "Gentle", { { "amount", 45.f }, { "speed", 600.f } } } }; }
    Bq2 hp; float ms = 0, g = 0; Peak lim; void prepare (double s) override { sr = s; hp.set (Bq::HP, s, 120, .7); lim.init (s); ms = 0; g = 0; numGr = 1; grNames[0] = "Gain change"; } int latency() const override { return Peak::lat (sr); }
    void process (float* L, float* R, int n) override { float kr = std::exp (-1.f / float (sr * .05)), kg = std::exp (-1.f / float (sr * .001 * p[3])), kf = std::exp (-1.f / float (sr * .001 * std::min (p[3], 60.f)));
        for (int i = 0; i < n; ++i) { float a = L[i], b = R[i]; hp.run (a, b); float e = .5f * (a * a + b * b); ms = e + kr * (ms - e); float lv = 10 * std::log10 (ms + 1e-12f); if (lv > p[4]) { float w = juce::jlimit (-30.f, p[2], (p[0] - lv) * p[1] * .01f); g = w + (w < g ? kf : kg) * (g - w); }
            float k = gn (g); L[i] *= k; R[i] *= k; lim.run (L[i], R[i], p[5] > .5f ? gn (std::min (-1.f, p[0] + 12)) : .97f, 60, sr); } gr[0] = std::abs (g); read[0] = g; } };
#elif FX_TUBECOMP
#include "../shim/Air.h"
struct FX : FxBase {
    static Info info() { return { "Tube Compressor", "Dynamics", "Warm compression with a valve stage after it.", "Tube stage: Tube2 by Airwindows (MIT)" }; }
    static vector<P> defs() { return { K ("thr", "Threshold", "dB", -60, 0, -20, 0, "Compress"), K ("rat", "Ratio", ":1", 1, 20, 3, 4, "Compress"), K ("att", "Attack", "ms", .1f, 200, 15, 20, "Compress"), K ("rel", "Release", "ms", 10, 2000, 180, 250, "Compress"), K ("gain", "Make-up", "dB", 0, 24, 3, 0, "Compress"), K ("drive", "Tube drive", "%", 0, 100, 35, 0, "Tube"), K ("mix", "Mix", "%", 0, 100, 100, 0, "Tube"), K ("out", "Output", "dB", -24, 12, 0, 0, "Tube") }; }
    static vector<Preset> presets() { return { { "Default", {} }, { "Soul vocal", { { "thr", -24.f }, { "rat", 3.f }, { "drive", 45.f }, { "gain", 5.f } } }, { "Fat bass", { { "thr", -26.f }, { "rat", 5.f }, { "att", 30.f }, { "drive", 60.f }, { "gain", 6.f } } }, { "Smashed drums", { { "thr", -34.f }, { "rat", 12.f }, { "att", 2.f }, { "rel", 80.f }, { "gain", 12.f }, { "drive", 55.f }, { "mix", 45.f } } }, { "Mix glue", { { "thr", -16.f }, { "rat", 1.8f }, { "att", 30.f }, { "gain", 1.5f }, { "drive", 20.f } } } }; }
    Comp c; std::unique_ptr<air::Tube2::Tube2> t; void prepare (double s) override { sr = s; air::rate = (float) s; t = std::make_unique<air::Tube2::Tube2> (nullptr); numGr = 1; }
    void process (float* L, float* R, int n) override { c.set (sr, p[2], p[3]); float dl[64], dr[64], m = 0; for (int i = 0; i < n; ++i) { dl[i] = L[i]; dr[i] = R[i]; float d = c (std::max (std::abs (L[i]), std::abs (R[i])), p[0], p[1], 10); m = std::max (m, -d); float k = gn (d + p[4]); L[i] *= k; R[i] *= k; }
        t->setParameter (0, .5f); t->setParameter (1, p[5] * .01f); float* io[2] { L, R }; float a = p[5] > .5f ? 1.f : 0.f; if (a > 0) t->processReplacing (io, io, n); float w = p[6] * .01f, o = gn (p[7]); for (int i = 0; i < n; ++i) { L[i] = (L[i] * w + dl[i] * (1 - w)) * o; R[i] = (R[i] * w + dr[i] * (1 - w)) * o; } gr[0] = m; } };
#endif
