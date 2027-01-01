// Candilix Link - lets the Candilix connector on this PC talk to a plugin. Off until the user turns it on. AGPL-3.0-or-later.
// It listens on 127.0.0.1 only, and every request needs a random key that lives in the user's own private folder.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <random>

class CandilixLink : private juce::Thread, private juce::Timer
{
public:
    using Handler = std::function<juce::var (const juce::String& command, const juce::var& args, juce::String& error)>;        // always called on the message thread
    CandilixLink (juce::String pluginName, Handler h) : Thread ("Candilix Link"), plugin (std::move (pluginName)), life (std::make_shared<Life>())
    {
        life->handler = std::move (h); std::random_device rd; if (muted()) return; for (int i = 0; i < 8; ++i) key << juce::String::toHexString ((int) rd()).paddedLeft ('0', 8); id = key.substring (0, 6); key = key.substring (6); timerCallback(); startTimer (1000);
    }
    ~CandilixLink() override { stopTimer(); { const juce::ScopedLock l (life->lock); life->handler = nullptr; } close(); }
    static bool& muted() { static bool m = false; return m; }          // for a silent copy made only to measure a sound (message thread)
    juce::String getId() const { return id; }
    juce::String getPlugin() const { return plugin; }
    bool isOn() const { return flag().existsAsFile(); }
    void setOn (bool on) { if (on) { folder().createDirectory(); flag().replaceWithText ("on"); } else flag().deleteFile(); timerCallback(); }
    void setTrack (const juce::String& t) { if (t == track) return; track = t; if (isThreadRunning()) announce(); }
    static juce::File folder()
    {
        const auto env = juce::SystemStats::getEnvironmentVariable ("CANDILIX_LINK_DIR", {}); if (env.isNotEmpty()) return juce::File (env);
       #if JUCE_WINDOWS
        return juce::File::getSpecialLocation (juce::File::windowsLocalAppData).getChildFile ("DJ Candilix").getChildFile ("Link");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("DJ Candilix").getChildFile ("Link");
       #endif
    }

private:
    struct Life { juce::CriticalSection lock; Handler handler; };
    struct Reply { juce::WaitableEvent done; juce::String text; };
    juce::String plugin, id, key, track; std::shared_ptr<Life> life; std::unique_ptr<juce::StreamingSocket> listener; int port = 0;

    juce::File flag() const { return folder().getChildFile (plugin + ".on"); }
    juce::File card() const { return folder().getChildFile (id + ".json"); }
    void timerCallback() override { const bool on = isOn(); if (on && ! isThreadRunning()) open(); else if (! on && isThreadRunning()) close(); }        // the switch covers every copy of this plugin
    void open() { listener = std::make_unique<juce::StreamingSocket>(); if (! listener->createListener (0, "127.0.0.1")) { listener = nullptr; return; } port = listener->getBoundPort(); startThread(); announce(); }
    void close() { signalThreadShouldExit(); card().deleteFile(); stopThread (4000); listener = nullptr; }
    void announce() const { auto* o = new juce::DynamicObject(); juce::var v (o); o->setProperty ("id", id); o->setProperty ("plugin", plugin); o->setProperty ("track", track); o->setProperty ("port", port); o->setProperty ("key", key); card().replaceWithText (juce::JSON::toString (v)); }
    void run() override
    {
        while (! threadShouldExit()) if (listener->waitUntilReady (true, 150) == 1) { std::unique_ptr<juce::StreamingSocket> c (listener->waitForNextConnection()); if (c && c->isLocal()) serve (*c); }
    }
    static juce::String problem (const juce::String& s) { auto* o = new juce::DynamicObject(); juce::var v (o); o->setProperty ("error", s); return juce::JSON::toString (v, true); }
    void serve (juce::StreamingSocket& c)
    {
        juce::MemoryOutputStream in; const auto t0 = juce::Time::getMillisecondCounter(); bool whole = false; char b[4096];
        while (! whole && ! threadShouldExit() && juce::Time::getMillisecondCounter() - t0 < 3000 && in.getDataSize() < 262144) { if (c.waitUntilReady (true, 100) != 1) continue; const int n = c.read (b, sizeof (b), false); if (n <= 0) return; in.write (b, (size_t) n); whole = memchr (b, '\n', (size_t) n) != nullptr; }
        if (! whole) return; const auto q = juce::JSON::parse (in.toUTF8()); if (! q.isObject() || q["key"].toString() != key) return;                      // wrong key: hang up and say nothing
        const juce::String cmd = q["cmd"].toString(); const juce::var args = q["args"]; auto r = std::make_shared<Reply>();
        juce::MessageManager::callAsync ([r, cmd, args, l = life]
        {
            const juce::ScopedLock g (l->lock); juce::String error; juce::var out; if (! l->handler) error = "The plugin was closed."; else try { out = l->handler (cmd, args, error); } catch (const std::exception& e) { error = e.what(); }
            if (error.isNotEmpty()) r->text = problem (error); else { auto* o = new juce::DynamicObject(); juce::var v (o); o->setProperty ("result", out); r->text = juce::JSON::toString (v, true); } r->done.signal();
        });
        const auto t1 = juce::Time::getMillisecondCounter(); bool ok = false; while (! threadShouldExit() && ! (ok = r->done.wait (50)) && juce::Time::getMillisecondCounter() - t1 < (cmd == "rackload" || cmd == "preset" ? 55000u : 12000u)) {}
        const juce::String s = (ok ? r->text : problem ("The plugin is busy. A window may be open in your DAW.")) + "\n"; const char* p = s.toRawUTF8(); int left = (int) s.getNumBytesAsUTF8(); while (left > 0) { const int n = c.write (p, left); if (n <= 0) break; p += n; left -= n; }
    }
};

inline juce::var linkObject (std::initializer_list<std::pair<const char*, juce::var>> v) { auto* o = new juce::DynamicObject(); juce::var r (o); for (auto& [k, x] : v) o->setProperty (k, x); return r; }

// The on/off button, the same in every plugin
struct LinkButton : juce::TextButton, private juce::Timer
{
    CandilixLink& link; explicit LinkButton (CandilixLink& l) : link (l) { onClick = [this] { link.setOn (! link.isOn()); show(); }; setTooltip ("Lets the Candilix Connector in the Claude app on this PC use this plugin"); show(); startTimer (700); }
    void show() { const bool on = link.isOn(); setButtonText (on ? "Link on" : "Link off"); setToggleState (on, juce::dontSendNotification); }
    void timerCallback() override { show(); }
};
