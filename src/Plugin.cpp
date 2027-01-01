// Host side and window for Candilix Session. AGPL-3.0-or-later.
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "Look.h"
#include "Ai.h"
#include "Mixes.h"
using namespace eng;

static String show (int i, float v)
{
    const auto& p = kParams[i]; if (p.choices) return p.choices[jlimit (0, (int) p.hi, roundToInt (v))]; const String u (p.unit);
    if (u == " Hz") return v >= 1000 ? String (v / 1000, 1) + " kHz" : v < 20 ? String (v, 1) + " Hz" : String (roundToInt (v)) + " Hz"; if (u == " s") return v < 1 ? String (roundToInt (v * 1000)) + " ms" : String (v, 2) + " s"; if (u == " dB") return String (v, 1) + " dB"; return String (roundToInt (v)) + u;
}
static AudioProcessorValueTreeState::ParameterLayout layout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < kNum; ++i)
    {
        const auto& p = kParams[i];
        if (p.choices) { StringArray c; for (auto* q = p.choices; *q; ++q) c.add (*q); l.add (std::make_unique<AudioParameterChoice> (ParameterID (p.id, 1), p.name, c, (int) p.def)); }
        else l.add (std::make_unique<AudioParameterFloat> (ParameterID (p.id, 1), p.name, NormalisableRange<float> (p.lo, p.hi, 0, p.skew), p.def, AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return show (i, v); })));
    }
    return l;
}
static File presetFolder() { return File::getSpecialLocation (File::userDocumentsDirectory).getChildFile ("DJ Candilix").getChildFile (JucePlugin_Name); }

static File instruments()          // where the installer puts the recordings
{
    const auto env = SystemStats::getEnvironmentVariable ("CANDILIX_SESSION_DIR", {}); if (env.isNotEmpty()) return File (env);
    return File::getSpecialLocation (File::commonApplicationDataDirectory).getChildFile ("DJ Candilix").getChildFile ("Candilix Session").getChildFile ("Instruments");
}
static File myBanks() { return presetFolder().getChildFile ("Soundbanks"); }
// Expansion packs: every folder in Expansions has an index.txt with one sound a line: pack|category|name|file|knob=value knob=value
static File expansions()
{
    const auto env = SystemStats::getEnvironmentVariable ("CANDILIX_EXPANSIONS_DIR", {}); if (env.isNotEmpty()) return File (env);
    return File::getSpecialLocation (File::commonApplicationDataDirectory).getChildFile ("DJ Candilix").getChildFile ("Candilix Session").getChildFile ("Expansions");
}
static void addExpansions (std::vector<Sound>& r)
{
    auto all = expansions().findChildFiles (File::findDirectories, false); all.sort();
    for (auto& d : all)
    {
        StringArray lines; d.getChildFile ("index.txt").readLines (lines);
        for (auto& l : lines)
        {
            StringArray q; q.addTokens (l, "|", ""); if (q.size() < 4 || q[2].isEmpty() || q[3].contains ("..")) continue; if (r.size() > 20000) return;
            Sound s { q[2].toStdString(), q[1].toStdString(), d.getChildFile (q[3]).getFullPathName().toStdString(), {}, q[0].toStdString() };
            StringArray k; k.addTokens (q[4], " ", ""); for (auto& x : k) for (int i = 0; i < kNum; ++i) if (x.upToFirstOccurrenceOf ("=", false, false) == kParams[i].id) s.v.push_back ({ i, jlimit (kParams[i].lo, kParams[i].hi, x.fromFirstOccurrenceOf ("=", false, false).getFloatValue()) });
            r.push_back (std::move (s));
        }
    }
}
static std::vector<Sound>& sounds()          // built-in sounds that are installed, then any SFZ files the user keeps in their own Soundbanks folder
{
    static std::vector<Sound> all = []
    {
        std::vector<Sound> r; for (auto& q : builtIn()) if (instruments().getChildFile (q.file).existsAsFile()) { auto x = q; if (const float t = trimFor (q.name); t != 0) x.v.push_back ({ Volume, t }); r.push_back (x); }
        auto f = myBanks().findChildFiles (File::findFiles, true, "*.sfz"); f.sort(); if (f.size() > 400) f.removeRange (400, f.size()); for (auto& x : f) r.push_back ({ x.getFileNameWithoutExtension().toStdString(), "My soundbanks", x.getFullPathName().toStdString(), {} });
        addExpansions (r); if (r.empty()) r.push_back ({ "Instruments not found", "Keys", "", {} }); return r;
    }();
    return all;
}
static int ownSounds() { static const int n = [] { int k = 0; for (auto& q : sounds()) k += q.pack.empty(); return jmax (1, k); }(); return n; }          // the sounds before the expansion packs. Only these are offered to the host as programs
static std::string pathFor (const String& f)          // UTF-8
{
    String p = f.isEmpty() ? f : File::isAbsolutePath (f) ? f : instruments().getChildFile (f).getFullPathName();
    return p.toStdString();
}

// opens instruments away from the audio and window threads, and deletes old ones
struct Loader : Thread
{
    Engine& e; CriticalSection lock; String want; double sr = 44100; bool fresh = false; std::atomic<bool> busy { false }, failed { false }; WaitableEvent ready { true };
    explicit Loader (Engine& x) : Thread ("Candilix Session loader"), e (x) { startThread(); }
    ~Loader() override { stopThread (20000); }
    void ask (const String& f, double rate) { { const ScopedLock l (lock); if (f == want && rate == sr && ! failed) return; want = f; sr = rate; fresh = true; busy = true; ready.reset(); } notify(); }
    void run() override
    {
        while (! threadShouldExit())
        {
            delete e.done.exchange (nullptr); String f; double r = 0; { const ScopedLock l (lock); if (fresh) { fresh = false; f = want; r = sr; } else if (busy) { busy = false; ready.signal(); } }
            if (r > 0) { auto x = f.isEmpty() ? nullptr : openSfz (pathFor (f), r); failed = x == nullptr; if (x) delete e.next.exchange (x.release()); continue; } wait (e.next.load() || e.done.load() ? 30 : 400);
        }
    }
};

struct Proc : AudioProcessor
{
    AudioProcessorValueTreeState params; Engine engine; Loader loader { engine }; String file; std::atomic<float>* raw[kNum]; MidiKeyboardState keys; std::atomic<int> program { 0 }; String custom; CriticalSection nameLock;
    struct Test { int64 at; int note; float vel; }; std::vector<Test> tests; SpinLock testLock; std::atomic<bool> hush { false }; std::vector<MemoryBlock> undo; double rate = 44100;
    CandilixLink link { JucePlugin_Name, [this] (const String& c, const var& a, String& e) { return command (c, a, e); } };
    static constexpr int kScope = 2048; float scope[kScope] {}; std::atomic<int> scopeAt { 0 };
    Proc() : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)), params (*this, nullptr, "SESSION", layout()) { for (int i = 0; i < kNum; ++i) raw[i] = params.getRawParameterValue (kParams[i].id); load (0); }
    void put (int i, float v) { if (auto* p = params.getParameter (kParams[i].id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); }
    void load (int n) { if (! isPositiveAndBelow (n, (int) sounds().size())) return; file = String (sounds()[(size_t) n].file); loader.ask (file, rate); float v[kNum]; for (int i = 0; i < kNum; ++i) v[i] = kParams[i].def; for (auto& [i, x] : sounds()[(size_t) n].v) v[i] = x; for (int i = 0; i < kNum; ++i) put (i, v[i]); program = n; setName ({}); }
    bool openFile (const File& f) { if (! f.existsAsFile()) return false; for (int i = 0; i < kNum; ++i) put (i, kParams[i].def); file = f.getFullPathName(); loader.ask (file, rate); setName (f.getFileNameWithoutExtension()); return true; }          // any SFZ file on this PC
    void settle (const String& was, const String& f)          // find the saved instrument again
    {
        for (int i = 0; i < (int) sounds().size(); ++i) if (was == String (sounds()[(size_t) i].name) && (f.isEmpty() || f == String (sounds()[(size_t) i].file))) { program = i; file = String (sounds()[(size_t) i].file); loader.ask (file, rate); return; }
        file = f; loader.ask (file, rate); if (! File (pathFor (f)).existsAsFile()) setName ("Soundbank missing: " + (f.isEmpty() ? was : f.replaceCharacter ('\\', '/').fromLastOccurrenceOf ("/", false, false)));
    }
    void setName (const String& s) { const ScopedLock l (nameLock); custom = s; }
    String presetName() const { const ScopedLock l (nameLock); return custom.isNotEmpty() ? custom : String (sounds()[(size_t) program.load()].name); }
    bool save (const File& f) { f.getParentDirectory().createDirectory(); auto x = params.copyState().createXml(); if (x) (x->setAttribute ("sound", String (sounds()[(size_t) program.load()].name)), x->setAttribute ("file", file)); if (! x || ! x->writeTo (f)) return false; setName (f.getFileNameWithoutExtension()); return true; }
    void open (const File& f) { if (auto x = parseXML (f)) if (x->hasTagName (params.state.getType())) { const String was = x->getStringAttribute ("sound"), f2 = x->getStringAttribute ("file"); for (auto* a : { "sound", "file" }) x->removeAttribute (a); params.replaceState (ValueTree::fromXml (*x)); setName (f.getFileNameWithoutExtension()); settle (was, f2); } }

    //---------------------------------------------------------------------------- commands from the connector (message thread)
    void updateTrackProperties (const TrackProperties& t) override { MessageManager::callAsync ([w = WeakReference<Proc> (this), n = t.name.value_or (String())] { if (w) w->link.setTrack (n); }); }
    void remember() { MemoryBlock d; getStateInformation (d); undo.push_back (d); if (undo.size() > 50) undo.erase (undo.begin()); }
    var knob (int i) const { const float v = raw[i]->load(); var o = linkObject ({ { "id", kParams[i].id }, { "name", kParams[i].name }, { "group", kParams[i].group }, { "value", kParams[i].choices ? var (show (i, v)) : var (roundToInt (v * 1000) / 1000.0) }, { "shown", show (i, v) }, { "what", kParams[i].tip } }); if (kParams[i].choices) { Array<var> c; for (auto* q = kParams[i].choices; *q; ++q) c.add (*q); o.getDynamicObject()->setProperty ("choices", c); } else { o.getDynamicObject()->setProperty ("min", kParams[i].lo); o.getDynamicObject()->setProperty ("max", kParams[i].hi); } return o; }
    var state() const { auto* k = new DynamicObject(); var kv (k); for (int i = 0; i < kNum; ++i) k->setProperty (kParams[i].id, show (i, raw[i]->load())); return linkObject ({ { "preset", presetName() }, { "knobs", kv } }); }
    struct Heard { int note; double start, length; float vel; };
    static bool notesFrom (const var& a, std::vector<Heard>& out, String& e)
    {
        if (auto* n = a["notes"].getArray()) for (auto& x : *n) out.push_back ({ (int) x["note"], (double) x.getProperty ("start", 0), (double) x.getProperty ("length", .5), (float) (double) x.getProperty ("velocity", .8) }); if (out.empty()) out.push_back ({ 60, 0, 1.5, .8f });
        if (out.size() > 128) { e = "That's too many notes. Send up to 128."; return false; } for (auto& x : out) if (x.note < 0 || x.note > 127 || ! (x.start >= 0 && x.start <= 30) || ! (x.length > 0 && x.length <= 30) || ! (x.vel > 0 && x.vel <= 1)) { e = "Notes must be 0 to 127, start within 30 seconds, last up to 30 seconds and have a velocity above 0 and up to 1."; return false; } return true;
    }
    var command (const String& c, const var& a, String& e)
    {
        if (c == "hello") return linkObject ({ { "preset", presetName() } });
        if (c == "info") { Array<var> k, s; for (int i = 0; i < kNum; ++i) k.add (knob (i)); for (auto& q : sounds()) if (q.pack.empty()) s.add (linkObject ({ { "name", String (q.name) }, { "group", String (q.group) } })); for (auto& f : presetFolder().findChildFiles (File::findFiles, true, "*.candilix")) s.add (linkObject ({ { "name", f.getFileNameWithoutExtension() }, { "group", "My sounds" } })); return linkObject ({ { "preset", presetName() }, { "knobs", k }, { "presets", s } }); }
        if (c == "set")
        {
            auto* o = a["knobs"].getDynamicObject(); if (! o || o->getProperties().isEmpty()) { e = "No knobs were given."; return {}; } std::vector<std::pair<int, float>> want;
            for (auto& q : o->getProperties())
            {
                int i = 0; while (i < kNum && ! q.name.toString().equalsIgnoreCase (kParams[i].id) && ! q.name.toString().equalsIgnoreCase (kParams[i].name)) ++i; if (i == kNum) { e = "There's no knob called \"" + q.name.toString() + "\"."; return {}; } float v = 0;
                if (kParams[i].choices) { int n = 0; while (kParams[i].choices[n] && ! q.value.toString().equalsIgnoreCase (kParams[i].choices[n])) ++n; if (! kParams[i].choices[n]) { e = String (kParams[i].name) + " can't be set to \"" + q.value.toString() + "\"."; return {}; } v = (float) n; }
                else { if (! q.value.isDouble() && ! q.value.isInt() && ! q.value.isInt64()) { e = String (kParams[i].name) + " needs a number."; return {}; } v = (float) (double) q.value; if (! (v >= kParams[i].lo && v <= kParams[i].hi)) { e = String (kParams[i].name) + " goes from " + String (kParams[i].lo) + " to " + String (kParams[i].hi) + "."; return {}; } }
                want.push_back ({ i, v });
            }
            remember(); for (auto& [i, v] : want) put (i, v); return state();              // all or nothing
        }
        if (c == "preset") { const String n = a["name"].toString(); for (int i = 0; i < (int) sounds().size(); ++i) if (n.equalsIgnoreCase (String (sounds()[(size_t) i].name))) { remember(); load (i); return state(); } for (auto& f : presetFolder().findChildFiles (File::findFiles, true, "*.candilix")) if (n.equalsIgnoreCase (f.getFileNameWithoutExtension())) { remember(); open (f); return state(); } e = "There's no sound called \"" + n + "\"."; return {}; }
        if (c == "save") { const String n = File::createLegalFileName (a["name"].toString()).trim().trimCharactersAtStart (".").substring (0, 60).trim(); if (n.isEmpty()) { e = "The sound needs a name."; return {}; } const auto f = presetFolder().getChildFile (n + ".candilix").getNonexistentSibling(); if (! save (f)) { e = "The sound couldn't be saved."; return {}; } return linkObject ({ { "saved", f.getFileNameWithoutExtension() } }); }
        if (c == "undo") { if (undo.empty()) { e = "There's nothing to undo."; return {}; } const auto d = undo.back(); undo.pop_back(); setStateInformation (d.getData(), (int) d.getSize()); return state(); }
        if (c == "play") { std::vector<Heard> n; if (! notesFrom (a, n, e)) return {}; std::vector<Test> t; double end = 0; for (auto& x : n) { t.push_back ({ (int64) (x.start * rate), x.note, x.vel }); t.push_back ({ (int64) ((x.start + x.length) * rate), x.note, 0 }); end = jmax (end, x.start + x.length); } std::stable_sort (t.begin(), t.end(), [] (auto& x, auto& y) { return x.at != y.at ? x.at < y.at : x.vel < y.vel; }); { const SpinLock::ScopedLockType l (testLock); hush = true; tests.swap (t); } return linkObject ({ { "playing", (int) n.size() }, { "seconds", end } }); }
        if (c == "stop") { const SpinLock::ScopedLockType l (testLock); tests.clear(); hush = true; return linkObject ({ { "stopped", true } }); }
        if (c == "measure")
        {
            std::vector<Heard> n; if (! notesFrom (a, n, e)) return {}; double end = 0; for (auto& x : n) end = jmax (end, x.start + x.length); if (end > 8) { e = "Measure up to 8 seconds of notes."; return {}; } auto g = std::make_unique<Engine>(); constexpr double sr = 44100; g->prepare (sr); auto z = openSfz (pathFor (file), sr); if (! z) { e = "This instrument's files couldn't be opened."; return {}; } g->offline (true); g->next = z.release(); { float q[2][64]; g->process (q[0], q[1], 64, 0, 120, true); } float v[kNum]; for (int i = 0; i < kNum; ++i) v[i] = raw[i]->load(); const double bpm = lastBpm;
            const int len = (int) ((end + .5) * sr); std::vector<float> L ((size_t) len), R ((size_t) len); static const double edge[] { 25, 60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000 }; Svf lo[9][2], hi[9][2]; for (int k = 0; k < 9; ++k) for (int q = 0; q < 2; ++q) { hi[k][q].set (edge[k], q ? 1.31 : .54, sr); lo[k][q].set (edge[k + 1], q ? 1.31 : .54, sr); }
            for (int at = 0; at < len; at += 64) { for (auto& x : n) { const int on = (int) (x.start * sr) / 64 * 64, off = (int) ((x.start + x.length) * sr) / 64 * 64; if (off == at) g->noteOff (x.note); if (on == at) { g->set (v); g->noteOn (x.note, x.vel); } } g->set (v); g->process (&L[(size_t) at], &R[(size_t) at], jmin (64, len - at), at / sr * bpm / 60, bpm, true); }
            double pk = 0, e2 = 0, side = 0, mid = 0, band[9] {}; for (int i = 0; i < len; ++i) { const double l = L[(size_t) i], r = R[(size_t) i], m = .5 * (l + r), s = .5 * (l - r); pk = jmax (pk, std::abs (l), std::abs (r)); e2 += .5 * (l * l + r * r); mid += m * m; side += s * s; for (int k = 0; k < 9; ++k) { const double y = lo[k][1].low (lo[k][0].low (hi[k][1].high (hi[k][0].high (m)))); band[k] += y * y; } }
            auto db = [] (double x) { return roundToInt (100 * std::log10 (jmax (1e-12, x))) / 10.0; }; double top = 1e-12; for (double x : band) top = jmax (top, x); auto* o = new DynamicObject(); var bv (o); static const char* nm[] { "25-60 Hz sub", "60-120 Hz bass", "120-250 Hz", "250-500 Hz", "500-1k", "1k-2k", "2k-4k", "4k-8k", "8k-16k" }; for (int k = 0; k < 9; ++k) o->setProperty (nm[k], db (band[k] / top));
            return linkObject ({ { "peak_dB", 2 * db (pk) }, { "average_level_dB", db (e2 / len) }, { "bands_dB_below_loudest", bv }, { "width_side_vs_mid_dB", db (side / jmax (1e-12, mid)) }, { "close_to_clipping", pk > .97 } });
        }
        e = "Unknown command."; return {};
    }
    std::atomic<double> lastBpm { 120 };
    JUCE_DECLARE_WEAK_REFERENCEABLE (Proc)

    void prepareToPlay (double sr, int) override { rate = sr; engine.prepare (sr); loader.ask (file, sr); }
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& l) const override { return l.getMainOutputChannelSet() == AudioChannelSet::stereo(); }
    void processBlock (AudioBuffer<float>& b, MidiBuffer& m) override
    {
        ScopedNoDenormals nd; const int n = b.getNumSamples(); if (isNonRealtime()) loader.ready.wait (30000); engine.offline (isNonRealtime()); if (n == 0 || b.getNumChannels() < 2) return;
        { const SpinLock::ScopedTryLockType tl (testLock); if (tl.isLocked()) { if (hush.exchange (false)) m.addEvent (MidiMessage::allNotesOff (1), 0); size_t k = 0; for (; k < tests.size() && tests[k].at < n; ++k) m.addEvent (tests[k].vel > 0 ? MidiMessage::noteOn (1, tests[k].note, tests[k].vel) : MidiMessage::noteOff (1, tests[k].note), (int) jmax ((int64) 0, tests[k].at)); if (k) tests.erase (tests.begin(), tests.begin() + (long) k); for (auto& t : tests) t.at -= n; } } keys.processNextMidiBuffer (m, 0, n, true);
        double ppq = 0, bpm = 125; bool playing = false; if (auto* h = getPlayHead()) if (auto p = h->getPosition()) { bpm = p->getBpm().orFallback (125); ppq = p->getPpqPosition().orFallback (0); playing = p->getIsPlaying() && p->getPpqPosition().hasValue(); } if (! (bpm > 10 && bpm < 1000)) bpm = 125; lastBpm = bpm;
        float v[kNum]; for (int i = 0; i < kNum; ++i) v[i] = raw[i]->load(); engine.set (v); engine.begin(); int at = 0;
        auto run = [&] (int to) { if (to > at) { engine.process (b.getWritePointer (0, at), b.getWritePointer (1, at), to - at, ppq + at / getSampleRate() * bpm / 60, bpm, playing); at = to; } };
        for (const auto x : m)
        {
            run (jlimit (0, n, x.samplePosition)); const auto e = x.getMessage();
            if (e.isNoteOn()) engine.noteOn (e.getNoteNumber(), e.getFloatVelocity()); else if (e.isNoteOff()) engine.noteOff (e.getNoteNumber()); else if (e.isPitchWheel()) engine.bend ((float) ((e.getPitchWheelValue() - 8192) / 8192.0));
            else if (e.isAllNotesOff() || e.isAllSoundOff()) engine.allOff(); else if (e.isController()) engine.cc (e.getControllerNumber(), (float) e.getControllerValue() / 127.f);
        }
        run (n); m.clear(); int q = scopeAt; for (int i = 0; i < n; ++i) { scope[q] = .5f * (b.getSample (0, i) + b.getSample (1, i)); q = (q + 1) % kScope; } scopeAt = q;
    }
    AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    const String getName() const override { return JucePlugin_Name; } bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return ownSounds(); } int getCurrentProgram() override { return jmin (program.load(), ownSounds() - 1); } void setCurrentProgram (int i) override { if (i != getCurrentProgram()) load (i); } const String getProgramName (int i) override { return isPositiveAndBelow (i, (int) sounds().size()) ? String (sounds()[(size_t) i].name) : String(); } void changeProgramName (int, const String&) override {}
    void getStateInformation (MemoryBlock& d) override { if (auto x = params.copyState().createXml()) { x->setAttribute ("preset", program.load()); { const ScopedLock l (nameLock); x->setAttribute ("name", custom); } (x->setAttribute ("sound", String (sounds()[(size_t) program.load()].name)), x->setAttribute ("file", file)); copyXmlToBinary (*x, d); } }
    void setStateInformation (const void* p, int n) override { if (auto x = getXmlFromBinary (p, n)) if (x->hasTagName (params.state.getType())) { program = jlimit (0, (int) sounds().size() - 1, x->getIntAttribute ("preset")); setName (x->getStringAttribute ("name")); const String was = x->getStringAttribute ("sound"), f2 = x->getStringAttribute ("file"); for (auto* a : { "preset", "name", "sound", "file" }) x->removeAttribute (a); params.replaceState (ValueTree::fromXml (*x)); settle (was, f2); } }
};

struct Editor : AudioProcessorEditor, private Timer
{
    static constexpr int W = 900, H = 530, kTop = 48, kScreen = 104;
    struct Knob : Component
    {
        int i; Slider s { Slider::RotaryHorizontalVerticalDrag, Slider::NoTextBox }; std::unique_ptr<AudioProcessorValueTreeState::SliderAttachment> a;
        Knob (Proc& p, int n) : i (n) { addAndMakeVisible (s); a = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (p.params, kParams[n].id, s); s.setTooltip (kParams[n].tip); s.onValueChange = [this] { repaint(); }; if (auto* q = p.params.getParameter (kParams[n].id)) s.setDoubleClickReturnValue (true, q->convertFrom0to1 (q->getDefaultValue())); }
        void resized() override { s.setBounds (getLocalBounds().removeFromTop (50).withSizeKeepingCentre (50, 50)); }
        void paint (Graphics& g) override { g.setColour (text); g.setFont (lato (12.5f, true)); g.drawFittedText (kParams[i].name, 0, 50, getWidth(), 15, Justification::centred, 1, .8f); g.setColour (dim); g.setFont (lato (12)); g.drawText (show (i, (float) s.getValue()), 0, 64, getWidth(), 15, Justification::centred); }
    };
    struct Group { String name; Rectangle<int> r; };
    struct Pads : Component, SettableTooltipClient          // for drum kits: what's on each of the sixteen main keys
    {
        Proc& p; String seen; StringArray names; float glow[16] {}; int held = -1; explicit Pads (Proc& q) : p (q) { setTooltip ("Click to hear a drum. They play from C3 and from C5"); }
        bool ready() const { return names.size() == 16; } Rectangle<float> box (int i) const { const float w = (float) getWidth() / 16; return Rectangle<float> (w * (float) i, 0, w, (float) getHeight()).reduced (1.5f, 0); }
        void tick() { if (p.file != seen) { seen = p.file; names.clear(); if (File f (pathFor (p.file)); seen.replaceCharacter ('\\', '/').startsWith ("Drums/") | seen.replaceCharacter ('\\', '/').contains ("/Drum Machines/") && f.existsAsFile()) { StringArray l; f.readLines (l); StringArray n; for (int i = 0; i < 16; ++i) n.add ({}); int got = 0; for (auto& x : l) { if (x.startsWith ("<region>")) break; if (x.startsWith ("label_key")) { const int k = x.substring (9).getIntValue() - 36; if (isPositiveAndBelow (k, 16)) { n.set (k, x.fromFirstOccurrenceOf ("=", false, false)); ++got; } } } if (got == 16) names = n; } setVisible (ready()); repaint(); } if (! ready()) return; bool draw = false; for (int i = 0; i < 16; ++i) { const float was = glow[i]; glow[i] = p.keys.isNoteOnForChannels (0xffff, 36 + i) || p.keys.isNoteOnForChannels (0xffff, 60 + i) ? 1 : glow[i] * .85f; draw |= std::abs (was - glow[i]) > .004f; } if (draw) repaint(); }
        void off() { if (held >= 0) p.keys.noteOff (1, held, 0); held = -1; } void mouseDown (const MouseEvent& e) override { off(); const int i = jlimit (0, 15, (int) (e.position.x * 16 / (float) getWidth())); held = 36 + i; p.keys.noteOn (1, held, jmap (e.position.y / (float) getHeight(), 1.f, .45f)); } void mouseUp (const MouseEvent&) override { off(); }
        void paint (Graphics& g) override { for (int i = 0; i < names.size(); ++i) { const auto b = box (i); g.setColour (panelHi.interpolatedWith (orange, glow[i])); g.fillRoundedRectangle (b, 4); g.setColour (glow[i] > .5f ? bg : text); g.setFont (lato (10.5f, true)); g.drawFittedText (names[i], b.reduced (2, 1).toNearestInt(), Justification::centred, 2, .75f); } }
    };
    //---------------------------------------------------------------------------- pick from everything: pack, category, sound, or type part of a name
    struct Browser : Component
    {
        struct List : ListBoxModel
        {
            Browser& b; int which; List (Browser& x, int w) : b (x), which (w) {} StringArray rows; std::vector<int> ids;
            int getNumRows() override { return rows.size(); }
            void paintListBoxItem (int i, Graphics& g, int w, int h, bool on) override { if (! isPositiveAndBelow (i, rows.size())) return; if (on) { g.setColour (orange); g.fillRoundedRectangle (Rectangle<int> (w, h).reduced (2, 1).toFloat(), 4); } const String right = which == 2 && isPositiveAndBelow (i, (int) ids.size()) ? b.where (ids[(size_t) i]) : String(); g.setColour (on ? bg : text); g.setFont (lato (14.5f, on)); g.drawFittedText (rows[i], 10, 0, right.isEmpty() ? w - 16 : w * 55 / 100, h, Justification::centredLeft, 1, .85f); if (right.isNotEmpty()) { g.setColour (on ? bg : dim); g.setFont (lato (12)); g.drawFittedText (right, w * 55 / 100 + 14, 0, w * 45 / 100 - 24, h, Justification::centredRight, 1, .8f); } }
            void selectedRowsChanged (int r) override { b.picked (which, r); }
            void returnKeyPressed (int) override { b.close(); } void listBoxItemDoubleClicked (int, const MouseEvent&) override { if (which == 2) b.close(); }
            String getNameForRow (int i) override { return rows[i]; }
        };
        Proc& p; List mods[3] { { *this, 0 }, { *this, 1 }, { *this, 2 } }; ListBox lists[3]; TextEditor find; TextButton done { "Close" }, mine { "My sounds" }; std::function<void()> onMine; bool quiet = false;
        explicit Browser (Proc& q) : p (q)
        {
            static const char* const names[] { "Packs", "Categories", "Sounds" };
            for (int i = 0; i < 3; ++i) { addAndMakeVisible (lists[i]); lists[i].setModel (&mods[i]); lists[i].setRowHeight (23); lists[i].setColour (ListBox::backgroundColourId, panel); lists[i].setTitle (names[i]); }
            addAndMakeVisible (find); find.setFont (lato (16)); find.setTextToShowWhenEmpty ("Search all " + String (sounds().size()) + " sounds", dim); find.setColour (TextEditor::backgroundColourId, panelHi); find.setColour (TextEditor::textColourId, text); find.setColour (TextEditor::outlineColourId, line); find.setColour (TextEditor::focusedOutlineColourId, orange); find.setIndents (10, 7);
            find.onTextChange = [this] { fill (2); }; find.onEscapeKey = [this] { if (find.isEmpty()) close(); else { find.clear(); fill (2); } }; find.onReturnKey = [this] { lists[2].grabKeyboardFocus(); lists[2].selectRow (0); }; addAndMakeVisible (done); done.onClick = [this] { close(); }; addAndMakeVisible (mine); mine.setTooltip ("Sounds you saved, and the Session menu"); mine.onClick = [this] { close(); if (onMine) onMine(); }; setVisible (false);
        }
        ~Browser() override { for (auto& l : lists) l.setModel (nullptr); }
        static String packOf (const Sound& s) { return s.pack.empty() ? String ("Session") : String (s.pack); }
        String where (int i) const { const auto& s = sounds()[(size_t) i]; return find.isEmpty() && lists[0].getSelectedRow() > 0 && lists[1].getSelectedRow() > 0 ? String() : find.isEmpty() && lists[0].getSelectedRow() > 0 ? String (s.group) : packOf (s) + ", " + String (s.group); }
        void open() { setVisible (true); toFront (false); if (mods[0].rows.isEmpty()) { quiet = true; fill (0); lists[0].selectRow (0); fill (1); lists[1].selectRow (0); quiet = false; } const auto& s = sounds()[(size_t) p.program.load()]; quiet = true; if (find.isEmpty() && ! s.pack.empty()) { lists[0].selectRow (jmax (0, mods[0].rows.indexOf (packOf (s)))); fill (1); lists[1].selectRow (jmax (0, mods[1].rows.indexOf (String (s.group)))); } fill (2); for (int i = 0; i < (int) mods[2].ids.size(); ++i) if (mods[2].ids[(size_t) i] == p.program) lists[2].selectRow (i); quiet = false; find.grabKeyboardFocus(); }
        void close() { setVisible (false); }
        void fill (int w)
        {
            const String pk = lists[0].getSelectedRow() > 0 ? mods[0].rows[lists[0].getSelectedRow()] : String(), ct = lists[1].getSelectedRow() > 0 ? mods[1].rows[lists[1].getSelectedRow()] : String(); auto& m = mods[w]; m.rows.clear(); m.ids.clear(); StringArray words; words.addTokens (find.getText().trim(), " ", ""); words.removeEmptyStrings();
            if (w == 0) m.rows.add ("Everything"); if (w == 1) m.rows.add ("All categories");
            for (int i = 0; i < (int) sounds().size(); ++i)
            {
                const auto& s = sounds()[(size_t) i]; const String k = packOf (s), g (s.group);
                if (w == 0) { m.rows.addIfNotAlreadyThere (k); continue; } if (w == 1) { if (pk.isNotEmpty() && k == pk) m.rows.addIfNotAlreadyThere (g); continue; }
                if (! words.isEmpty()) { const String t = String (s.name) + " " + k + " " + g; bool all = true; for (auto& x : words) all = all && t.containsIgnoreCase (x); if (! all) continue; }          // searching looks everywhere
                else if ((pk.isNotEmpty() && k != pk) || (ct.isNotEmpty() && g != ct)) continue;
                m.rows.add (String (s.name)); m.ids.push_back (i);
            }
            lists[w].updateContent(); if (w == 2) { const bool q = quiet; quiet = true; lists[2].deselectAllRows(); quiet = q; } lists[w].repaint(); lists[w].scrollToEnsureRowIsOnscreen (0);
        }
        void picked (int w, int r) { if (quiet || r < 0) return; if (w < 2) { quiet = true; if (! find.isEmpty()) find.setText ({}, false); if (w == 0) { fill (1); lists[1].selectRow (0); } fill (2); quiet = false; return; } if (isPositiveAndBelow (r, (int) mods[2].ids.size())) p.load (mods[2].ids[(size_t) r]); }
        void resized() override { auto r = getLocalBounds().reduced (10); auto t = r.removeFromTop (34); done.setBounds (t.removeFromRight (80)); t.removeFromRight (8); mine.setBounds (t.removeFromRight (100)); t.removeFromRight (8); find.setBounds (t); r.removeFromTop (8); lists[0].setBounds (r.removeFromLeft (190)); r.removeFromLeft (8); lists[1].setBounds (r.removeFromLeft (200)); r.removeFromLeft (8); lists[2].setBounds (r); }
        void paint (Graphics& g) override { g.fillAll (bg); }
        void mouseDown (const MouseEvent&) override {}
    };
    Proc& p; Browser browser { p }; Look look; OwnedArray<Knob> knobs; std::vector<Group> groups; OwnedArray<TextButton> kinds; TextButton prev { "<" }, next { ">" }, saveB { "Save" }, openB { "Load SFZ" }; LinkButton linkB { p.link }; AiButton aiB { p.link, { "Give me a bright house piano and play me a chord", "Find me strings for a disco track", "Make this warmer with more space around it" } }; MidiKeyboardComponent board; Pads pads { p }; std::unique_ptr<FileChooser> chooser; TooltipWindow tips { this, 600 }; String shown; int kind = -1; Array<File> mine; StringArray families;
    static Rectangle<int> screen() { return { 10, kTop + 2, W - 20, kScreen - 10 }; }
    static Rectangle<int> nameBox() { return { 58, kTop + 14, 300, 40 }; }

    explicit Editor (Proc& q) : AudioProcessorEditor (q), p (q), board (q.keys, MidiKeyboardComponent::horizontalKeyboard)
    {
        setLookAndFeel (&look); for (auto& q : sounds()) if (q.pack.empty()) families.addIfNotAlreadyThere (String (q.group)); const bool packs = ownSounds() < (int) sounds().size(); if (packs) families.add ("Packs"); const int nk = families.size();
        for (int i = 0; i < nk; ++i) { auto* b = kinds.add (new TextButton (families[i])); addAndMakeVisible (b); b->setTooltip ("Jump to the first " + families[i] + " sound"); b->setConnectedEdges ((i ? Button::ConnectedOnLeft : 0) | (i < nk - 1 ? Button::ConnectedOnRight : 0)); b->onClick = [this, i] { if (families[i] == "Packs") { browser.open(); return; } for (int k = 0; k < (int) sounds().size(); ++k) if (families[i] == String (sounds()[(size_t) k].group)) { p.load (k); break; } }; }
        for (int i = 0; i < kNum; ++i) addAndMakeVisible (knobs.add (new Knob (p, i)));
        for (auto* c : { &prev, &next, &saveB, &openB }) addAndMakeVisible (c); addAndMakeVisible (linkB); addAndMakeVisible (aiB); aiB.setColour (TextButton::buttonColourId, orange); aiB.setColour (TextButton::textColourOffId, bg); prev.onClick = [this] { step (-1); }; next.onClick = [this] { step (1); }; saveB.onClick = [this] { save(); }; saveB.setTooltip ("Keep this sound in your own presets"); openB.setTooltip ("Play any SFZ soundbank on this PC"); openB.onClick = [this] { browse(); };
        addChildComponent (pads); addAndMakeVisible (board); board.setOctaveForMiddleC (5); board.setLowestVisibleKey (36); board.setKeyWidth (24); board.setColour (MidiKeyboardComponent::keyDownOverlayColourId, orange); board.setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, orange.withAlpha (.3f)); board.setColour (MidiKeyboardComponent::shadowColourId, Colours::transparentBlack); board.setColour (MidiKeyboardComponent::upDownButtonBackgroundColourId, panelHi); board.setColour (MidiKeyboardComponent::upDownButtonArrowColourId, text);
        addChildComponent (browser); browser.onMine = [this] { menu(); }; setSize (W, H); startTimerHz (30);
    }
    ~Editor() override { stopTimer(); setLookAndFeel (nullptr); }
    void step (int d) { const int n = (int) sounds().size(); p.load ((p.program + d + n) % n); }
    void save()
    {
        presetFolder().createDirectory(); chooser = std::make_unique<FileChooser> ("Save this sound", presetFolder().getChildFile ("My sound.candilix"), "*.candilix");
        chooser->launchAsync (FileBrowserComponent::saveMode | FileBrowserComponent::canSelectFiles | FileBrowserComponent::warnAboutOverwriting, [this] (const FileChooser& c) { if (c.getResult() != File()) p.save (c.getResult().withFileExtension ("candilix")); });
    }
    void browse()
    {
        myBanks().createDirectory(); chooser = std::make_unique<FileChooser> ("Choose an SFZ soundbank", File (p.file).existsAsFile() && File::isAbsolutePath (p.file) ? File (p.file) : myBanks(), "*.sfz");
        chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [this] (const FileChooser& c) { if (c.getResult() != File()) p.openFile (c.getResult()); });
    }
    void menu()
    {
        PopupMenu m, sub; String g; if (ownSounds() < (int) sounds().size()) { m.addItem (999999, "Search all sounds and expansion packs..."); m.addSeparator(); } for (size_t i = 0; i < (size_t) ownSounds(); ++i) { if (g.isNotEmpty() && g != String (sounds()[i].group)) { m.addSubMenu (g, sub); sub.clear(); } g = String (sounds()[i].group); sub.addItem ((int) i + 1, String (sounds()[i].name), true, p.program == (int) i && p.presetName() == String (sounds()[i].name)); } m.addSubMenu (g, sub);
        mine = presetFolder().findChildFiles (File::findFiles, true, "*.candilix"); mine.sort(); if (! mine.isEmpty()) { PopupMenu u; for (int i = 0; i < mine.size(); ++i) u.addItem (1000 + ownSounds() + i, mine[i].getFileNameWithoutExtension()); m.addSeparator(); m.addSubMenu ("My sounds", u); }
        m.setLookAndFeel (&look); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withTargetScreenArea (localAreaToGlobal (nameBox())), [w = SafePointer<Editor> (this)] (int r) { if (! w) return; if (r == 999999) { w->browser.open(); return; } if (r >= 1000 + ownSounds()) { if (r - 1000 - ownSounds() < w->mine.size()) w->p.open (w->mine[r - 1000 - ownSounds()]); } else if (r > 0) w->p.load (r - 1); });
    }
    void mouseDown (const MouseEvent& e) override { if (nameBox().contains (e.getPosition())) { if (browser.isVisible()) browser.close(); else if (ownSounds() < (int) sounds().size()) browser.open(); else menu(); } }
    void timerCallback() override { pads.tick(); const auto& now = sounds()[(size_t) p.program.load()]; const int k = now.pack.empty() ? families.indexOf (String (now.group)) : families.indexOf ("Packs"); if (k != kind) { kind = k; for (int i = 0; i < kinds.size(); ++i) kinds[i]->setToggleState (i == k, dontSendNotification); } repaint (screen()); }
    void resized() override
    {
        saveB.setBounds (W - 90, 11, 80, 27); linkB.setBounds (W - 178, 11, 80, 27); aiB.setBounds (W - 234, 11, 48, 27); openB.setBounds (W - 326, 11, 84, 27); prev.setBounds (20, kTop + 14, 32, 40); next.setBounds (364, kTop + 14, 32, 40);
        auto t = Rectangle<int> (10, kTop + kScreen, W - 20, 30); const int bw = t.getWidth() / kinds.size(); for (auto* b : kinds) b->setBounds (b == kinds.getLast() ? t : t.removeFromLeft (bw));
        groups.clear(); const int cell = 70, gap = 8; int x = 10, y = kTop + kScreen + 40;                       // panels flow left to right over two rows, then stretch to fill
        std::vector<std::vector<std::pair<String, std::vector<Knob*>>>> rows (1); int used = 0;
        for (int i = 0; i < knobs.size();) { std::vector<Knob*> k; const String g (kParams[knobs[i]->i].group); while (i < knobs.size() && g == kParams[knobs[i]->i].group) k.push_back (knobs[i++]); const int w = (int) k.size() * cell + gap; if (used + w > W - 12 && rows.size() < 2) { rows.emplace_back(); used = 0; } used += w; rows.back().push_back ({ g, k }); }
        for (auto& row : rows)
        {
            int count = 0; for (auto& g : row) count += (int) g.second.size(); const float cw = (float) (W - 20 - gap * ((int) row.size() - 1)) / (float) count; float fx = (float) x;
            for (auto& g : row) { const float w = cw * (float) g.second.size(); groups.push_back ({ g.first, Rectangle<float> (fx, (float) y, w, 108).toNearestInt() }); for (size_t k = 0; k < g.second.size(); ++k) g.second[k]->setBounds (Rectangle<float> (fx + cw * (float) k, (float) y + 24, cw, 80).toNearestInt()); fx += w + gap; }
            y += 114;
        }
        browser.setBounds (0, kTop + 66, W, H - 74 - kTop - 66); board.setBounds (10, H - 74, W - 20, 64); pads.setBounds (10, H - 109, W - 20, 30);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (bg); drawMark (g, { 10, 8, 32, 32 }); g.setColour (text); g.setFont (lato (21, true)); g.drawText ("CANDILIX", 51, 8, 110, 20, Justification::centredLeft); g.setColour (orange); g.drawText (kTitle, 149, 8, 160, 20, Justification::centredLeft); g.setColour (dim); g.setFont (lato (10, true, .14f)); g.drawText ("GENRES BOW TO NO ONE", 52, 28, 200, 12, Justification::centredLeft);
        const auto s = screen(); g.setColour (Colour (0xff101116)); g.fillRoundedRectangle (s.toFloat(), 6);
        const auto nb = nameBox().toFloat(); g.setColour (panelHi); g.fillRoundedRectangle (nb, 5); g.setColour (text); g.setFont (lato (19, true)); g.drawFittedText (p.presetName(), nb.toNearestInt().reduced (12, 0), Justification::centred, 1, .8f);
        g.setColour (dim); g.setFont (lato (12.5f)); g.drawText ((p.loader.busy ? String ("Loading...") : p.loader.failed ? String ("These files couldn't be opened") : (sounds()[(size_t) p.program.load()].pack.empty() ? String() : String (sounds()[(size_t) p.program.load()].pack) + ": ") + String (sounds()[(size_t) p.program.load()].group)) + String ("   ") + String (p.program + 1) + " / " + String (sounds().size()) + "    Click the name for all sounds", 20, kTop + 62, 376, 20, Justification::centred);
        const auto r = Rectangle<int> (416, s.getY() + 8, W - 436, s.getHeight() - 16).toFloat(); g.setColour (line.withAlpha (.5f)); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
        int at = p.scopeAt; float best = 0; int from = 0; for (int i = 0; i < 1100; ++i) { const float a = p.scope[(at + i) % Proc::kScope], b = p.scope[(at + i + 1) % Proc::kScope]; if (a <= 0 && b > 0 && b - a > best) { best = b - a; from = i; if (i > 0 && best > .0005f) break; } }
        Path w; for (int i = 0; i < 900; ++i) { const float yy = r.getCentreY() - jlimit (-1.f, 1.f, p.scope[(at + from + i) % Proc::kScope] * 1.6f) * r.getHeight() * .5f, xx = r.getX() + r.getWidth() * (float) i / 899.f; if (i == 0) w.startNewSubPath (xx, yy); else w.lineTo (xx, yy); } g.setColour (orange); g.strokePath (w, PathStrokeType (1.8f));
        for (auto& q : groups) { g.setColour (panel); g.fillRoundedRectangle (q.r.toFloat(), 6); g.setColour (pale); g.setFont (lato (11, true, .1f)); g.drawText (q.name, q.r.withHeight (22).withTrimmedLeft (10), Justification::centredLeft); }
    }
};
AudioProcessorEditor* Proc::createEditor() { return new Editor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }

#if CANDILIX_TEST
int main (int argc, char** a)
{
    ScopedJuceInitialiser_GUI gui; int bad = 0; auto check = [&] (bool ok, const String& s) { printf ("%s  %s\n", ok ? "ok  " : "FAIL", s.toRawUTF8()); fflush (stdout); bad += ! ok; }; constexpr double sr = 48000;
    auto fresh = [&] { auto p = std::make_unique<Proc>(); p->setNonRealtime (true); p->setRateAndBufferSizeDetails (sr, 512); p->prepareToPlay (sr, 512); return p; }; auto P = fresh(); auto& p = *P; AudioBuffer<float> b (2, 512);
    auto go = [&] (Proc& q, int n, MidiBuffer m = {}) { float pk = 0; for (int i = 0; i < n; ++i) { q.processBlock (b, m); m.clear(); pk = jmax (pk, b.getMagnitude (0, 512)); } return pk; }; auto note = [] (bool on, int k = 60, float v = .8f) { MidiBuffer m; m.addEvent (on ? MidiMessage::noteOn (1, k, v) : MidiMessage::noteOff (1, k), 0); return m; }; auto ctl = [] (int n, int v) { MidiBuffer m; m.addEvent (MidiMessage::controllerEvent (1, n, v), 0); return m; }; auto quiet = [&] (Proc& q) { MidiBuffer m; m.addEvent (MidiMessage::allNotesOff (1), 0); return go (q, 10, m); };
    if (argc > 2 && String (a[1]) == "render")          // render events.txt out.f [sound name]
    {
        for (int i = 0; i < (int) sounds().size(); ++i) if (String (a[4]) == String (sounds()[(size_t) i].name)) p.load (i); if (File::isAbsolutePath (a[4])) p.openFile (File (a[4])); for (int i = 5; i < argc; ++i) { const String t (a[i]); for (int k = 0; k < kNum; ++k) if (t.upToFirstOccurrenceOf ("=", false, false) == kParams[k].id) p.put (k, t.fromFirstOccurrenceOf ("=", false, false).getFloatValue()); }
        StringArray L; File (String (a[2])).readLines (L); const double len = L[0].getDoubleValue(); struct Ev { int64 t; MidiMessage m; }; std::vector<Ev> e; for (int i = 1; i < L.size(); ++i) { StringArray t; t.addTokens (L[i], " ", ""); if (t.size() < 4) continue; const int n = t[1].getIntValue(); e.push_back ({ int64 (t[0].getDoubleValue() * sr), MidiMessage::noteOn (1, n, t[2].getFloatValue()) }); e.push_back ({ int64 ((t[0].getDoubleValue() + t[3].getDoubleValue()) * sr), MidiMessage::noteOff (1, n) }); }
        std::stable_sort (e.begin(), e.end(), [] (auto& x, auto& y) { return x.t != y.t ? x.t < y.t : x.m.isNoteOff() && y.m.isNoteOn(); }); File o (File::getCurrentWorkingDirectory().getChildFile (a[3])); o.deleteFile(); FileOutputStream f (o); size_t j = 0; go (p, 4); for (int64 t = 0; t < (int64) (len * sr); t += 512) { MidiBuffer m; while (j < e.size() && e[j].t < t + 512) { m.addEvent (e[j].m, (int) (e[j].t - t)); ++j; } p.processBlock (b, m); for (int i = 0; i < 512; ++i) { const float x[2] { b.getSample (0, i), b.getSample (1, i) }; f.write (x, 8); } } return 0;
    }
    printf ("%d sounds\n", (int) sounds().size());
    p.load (0); check (go (p, 20) == 0, "silent until played"); check (go (p, 40, note (true)) > .05f, "plays a note"); go (p, 1, note (false)); quiet (p); go (p, 300);
    { go (p, 1, ctl (64, 127)); go (p, 20, note (true)); go (p, 1, note (false)); go (p, 40); const float h = go (p, 5); go (p, 1, ctl (64, 0)); go (p, 200); check (h > .01f && go (p, 5) < h * .05f, "sustain pedal holds, then lets go"); }
    { go (p, 20, note (true)); quiet (p); go (p, 500); check (go (p, 4) < 1e-3f, "all notes off"); }
    { p.put (Octave, 3); go (p, 5, note (true)); p.put (Octave, 1); go (p, 1, note (false)); go (p, 500); check (go (p, 4) < 1e-3f, "no stuck note when the octave changes"); p.put (Octave, 2); }
    for (int i = 0; i < (int) sounds().size(); ++i) if (sounds()[(size_t) i].name == "Full Strings") p.load (i); p.put (Release, 77); { MemoryBlock d; p.getStateInformation (d); auto q = fresh(); q->setStateInformation (d.getData(), (int) d.getSize()); bool same = q->presetName() == p.presetName() && q->file == p.file; for (int i = 0; i < kNum; ++i) same &= std::abs (q->raw[i]->load() - p.raw[i]->load()) < 1e-3f * (kParams[i].hi - kParams[i].lo); check (same && go (*q, 40, note (true)) > .02f, "project save and reopen, and it plays"); }
    { const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile ("My test.candilix"); check (p.save (f), "saves a sound"); p.load (0); p.open (f); check (std::abs (p.raw[Release]->load() - 77) < .1f && p.presetName() == "My test" && p.file.contains ("Full Strings"), "loads it back"); f.deleteFile(); }
    { const auto f = File::getSpecialLocation (File::tempDirectory).getChildFile (String::fromUTF8 ("Caf\xc3\xa9 bank.sfz")); f.replaceWithText ("<region> sample=*sine key=60\n"); check (p.openFile (f) && go (p, 40, note (true)) > .02f, "plays the user's own SFZ file"); MemoryBlock d; p.getStateInformation (d); f.deleteFile(); auto q = fresh(); q->setStateInformation (d.getData(), (int) d.getSize()); go (*q, 5); check (q->presetName().contains ("missing"), "says so when a soundbank is missing"); f.replaceWithText ("garbage \x01\x02 <region sample"); p.openFile (f); go (p, 20, note (true)); f.deleteFile(); check (true, "a damaged file doesn't crash it"); quiet (p); }
    { Random r (1); float pk = 0; bool ok = true; for (int i = 0; i < 600; ++i) { if (i % 40 == 0) p.load (r.nextInt ((int) sounds().size())); if (i % 7 == 0) p.put (r.nextInt (kNum), r.nextFloat() * 2); MidiBuffer m; for (int k = 0; k < 3; ++k) m.addEvent (r.nextBool() ? MidiMessage::noteOn (1, 24 + r.nextInt (72), r.nextFloat()) : MidiMessage::noteOff (1, 24 + r.nextInt (72)), r.nextInt (512)); p.processBlock (b, m); for (int c = 0; c < 2; ++c) for (int q = 0; q < 512; ++q) ok &= std::isfinite (b.getSample (c, q)); pk = jmax (pk, b.getMagnitude (0, 512)); } check (ok && pk <= 1.01f, "random playing while changing sounds and knobs: peak " + String (pk, 2)); quiet (p); }
    { String e; auto x = p.command ("measure", JSON::parse ("{}"), e); check (e.isEmpty() && x.hasProperty ("peak_dB"), "measure command"); auto y = p.command ("preset", JSON::parse ("{\"name\":\"Marimba\"}"), e); check (e.isEmpty() && p.presetName() == "Marimba", "preset command"); }
    { int bads = 0; for (int i = 0; i < (int) sounds().size(); ++i) { quiet (p); p.load (i); go (p, 30); const String g (sounds()[(size_t) i].group), nm (sounds()[(size_t) i].name); const bool drum = g == "Drums" || g == "Beat kits", low = nm.contains ("Bass") && ! nm.contains ("Brass"); const int k = drum ? 36 : low ? 40 : 60; float pk = 0; double e2 = 0; int64 n = 0; MidiBuffer m; for (int c : { 0, 3, 7 }) if (c == 0 || ! (low || drum)) m.addEvent (MidiMessage::noteOn (1, k + c, .8f), 0); for (int q = 0; q < 90; ++q) { p.processBlock (b, m); m.clear(); pk = jmax (pk, b.getMagnitude (0, 512)); for (int s = 0; s < 512; ++s) e2 += square (b.getSample (0, s)) + square (b.getSample (1, s)); n += 1024; } const double rms = 10 * std::log10 (e2 / (double) n + 1e-12); const bool ok = pk > .05f && pk < .98f; bads += ! ok; printf ("LEVEL|%s|%.3f|%.1f%s\n", nm.toRawUTF8(), pk, rms, ok ? "" : "  <--"); } check (bads == 0, "every sound plays at a sensible level"); }
    quiet (p); p.load (argc > 2 ? String (a[2]).getIntValue() : 0); go (p, 10); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); if (argc > 3) { auto* q = dynamic_cast<Editor*> (e.get()); q->browser.open(); if (argc > 4) { q->browser.find.setText (a[4], true); check (q->browser.mods[2].rows.size() > 0, "search finds " + String (q->browser.mods[2].rows.size())); q->browser.lists[2].selectRow (1); check (p.presetName() == q->browser.mods[2].rows[1], "picking a result loads it: " + p.presetName()); } else { q->browser.lists[0].selectRow (3); q->browser.lists[1].selectRow (2); q->browser.lists[2].selectRow (4); check (p.presetName() == q->browser.mods[2].rows[4], "browsing loads a sound: " + p.presetName()); } } { MidiBuffer m; for (int k : { 60, 64, 67 }) m.addEvent (MidiMessage::noteOn (1, k, .8f), 0); go (p, 30, m); }
    MessageManager::getInstance()->runDispatchLoopUntil (900); auto im = e->createComponentSnapshot (e->getLocalBounds(), true, 2.f); if (argc > 1) { File out (File::getCurrentWorkingDirectory().getChildFile (a[1])); out.deleteFile(); FileOutputStream o (out); PNGImageFormat().writeImageToStream (im, o); } printf ("%d failed\n", bad); return bad;
}
#endif
