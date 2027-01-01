// The AI button and its prompt window. It holds no account and no key: Send hands the prompt to the Claude app on this PC, signed in as whoever uses it. AGPL-3.0-or-later.
#pragma once
#include "Link.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace candilixAi
{
const juce::Colour back (0xff17181d), box (0xff101116), raised (0xff2c2d37), edge (0xff3a3c48), hot (0xffff8c24), light (0xffeeeeee), soft (0xffaeb0bb);

// "claude://" opens the Claude app with the prompt filled in for the user to check and send
inline juce::String promptFor (const CandilixLink& l, const juce::String& typed) { return "Use the Candilix Connector on \"" + l.getPlugin() + "\" (id " + l.getId() + "), which is open in my DAW. " + typed.trim(); }
inline juce::String linkFor (const juce::String& prompt)
{
    juce::String u ("claude://claude.ai/new?q="); const char* p = prompt.toRawUTF8();
    for (; *p; ++p) { const auto c = (unsigned char) *p; if (std::isalnum (c) || c == '-' || c == '_' || c == '.' || c == '~') u << juce::String::charToString ((juce::juce_wchar) c); else u << "%" << juce::String::toHexString ((int) c).paddedLeft ('0', 2).toUpperCase(); }
    return u;
}

struct Skin : juce::LookAndFeel_V4
{
    Skin()
    {
        using namespace juce; setColour (TextEditor::backgroundColourId, box); setColour (TextEditor::textColourId, light); setColour (TextEditor::outlineColourId, edge); setColour (TextEditor::focusedOutlineColourId, hot); setColour (TextEditor::highlightColourId, hot.withAlpha (.4f)); setColour (CaretComponent::caretColourId, hot);
        setColour (TextButton::buttonColourId, raised); setColour (TextButton::textColourOffId, light); setColour (TextButton::textColourOnId, back); setColour (ComboBox::outlineColourId, edge); setColour (ScrollBar::thumbColourId, edge);
    }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return lato (14.f, true); }
};

struct Panel : juce::Component, private juce::Timer
{
    CandilixLink& link; Skin skin; juce::TextEditor text; juce::TextButton send { "Send to Claude" }, copy { "Copy prompt" }; juce::OwnedArray<juce::TextButton> ideas; juce::String note; bool bad = false;
    Panel (CandilixLink& l, const juce::StringArray& examples) : link (l)
    {
        using namespace juce; setLookAndFeel (&skin); addAndMakeVisible (text); text.setMultiLine (true); text.setReturnKeyStartsNewLine (true); text.setFont (lato (17.f, false)); text.setIndents (10, 8); text.setInputRestrictions (1200); text.setTextToShowWhenEmpty ("Describe the sound or change you want...", soft); text.setTitle ("Your prompt");
        for (auto& e : examples) { auto* b = ideas.add (new TextButton (e)); addAndMakeVisible (b); b->onClick = [this, e] { text.setText (e); text.grabKeyboardFocus(); text.moveCaretToEnd(); }; }
        addAndMakeVisible (send); addAndMakeVisible (copy); send.setColour (TextButton::buttonColourId, hot); send.setColour (TextButton::textColourOffId, back); send.onClick = [this] { go(); }; copy.onClick = [this] { if (ready()) { SystemClipboard::copyTextToClipboard (promptFor (link, text.getText())); say ("Copied. Paste it into Claude, or another AI app that has the Candilix Connector.", false); } };
        say ({}, false); setSize (560, 380); startTimer (400);
    }
    ~Panel() override { stopTimer(); setLookAndFeel (nullptr); }
    void say (const juce::String& s, bool isBad) { note = s; bad = isBad; repaint(); }
    bool ready() { if (text.getText().trim().isEmpty()) { say ("Type what you'd like first, or pick an idea above.", true); return false; } if (! link.isOn()) link.setOn (true); return true; }        // the AI can't reach the plugin with Link off
    void go()
    {
        if (! ready()) return; const auto p = promptFor (link, text.getText()); const auto u = linkFor (p); juce::SystemClipboard::copyTextToClipboard (p);
        const bool fits = u.length() < 2000; const bool ok = opener()(fits ? u : juce::String ("claude://claude.ai/new"));
        say (! ok ? "The Claude app didn't open. Install it free from claude.ai/download. Your prompt is copied, ready to paste." : fits ? "Claude is opening with your prompt. Check it there, then press send." : "Claude is opening. Your prompt is long, so press Ctrl + V there to paste it.", ! ok);
    }
    static std::function<bool (const juce::String&)>& opener() { static std::function<bool (const juce::String&)> f = [] (const juce::String& u) { return juce::Process::openDocument (u, {}); }; return f; }
    bool keyPressed (const juce::KeyPress& k) override { if (k == juce::KeyPress (juce::KeyPress::returnKey, juce::ModifierKeys::ctrlModifier, 0)) { go(); return true; } return false; }
    void timerCallback() override { if (last != link.isOn()) { last = link.isOn(); repaint(); } }
    bool last = false;
    void resized() override { auto r = getLocalBounds().reduced (18, 0); r.removeFromTop (62); text.setBounds (r.removeFromTop (118)); r.removeFromTop (10); for (auto* b : ideas) { b->setBounds (r.removeFromTop (28)); r.removeFromTop (5); } auto f = getLocalBounds().reduced (18, 14).removeFromBottom (34); send.setBounds (f.removeFromRight (150)); f.removeFromRight (8); copy.setBounds (f.removeFromRight (120)); }
    void paint (juce::Graphics& g) override
    {
        using namespace juce; g.fillAll (back); g.setColour (light); g.setFont (lato (20.f, true)); g.drawText ("Ask AI", 18, 12, 200, 24, Justification::centredLeft); g.setColour (soft); g.setFont (lato (13.5f, false)); g.drawFittedText ("Changes " + link.getPlugin() + ". Uses the Claude app on this PC and your own Claude account.", 18, 36, getWidth() - 36, 20, Justification::centredLeft, 1);
        g.setColour (bad ? Colour (0xffffb968) : soft); g.setFont (lato (13.f, false)); const String s = note.isNotEmpty() ? note : link.isOn() ? "Link is on. You need the Candilix Connector in the Claude app." : "Sending turns Link on. You need the Candilix Connector in the Claude app."; g.drawFittedText (s, 18, getHeight() - 52, getWidth() - 36 - 292, 40, Justification::centredLeft, 3, .9f);
    }
};

struct Window : juce::DocumentWindow
{
    Window (CandilixLink& l, const juce::StringArray& e, juce::Component* near) : DocumentWindow (l.getPlugin() + " - Ask AI", back, DocumentWindow::closeButton)
    { setUsingNativeTitleBar (true); setAlwaysOnTop (true); setResizable (false, false); setContentOwned (new Panel (l, e), true); centreAroundComponent (near, getWidth(), getHeight()); setVisible (true); toFront (true); panel().text.grabKeyboardFocus(); }
    Panel& panel() { return *static_cast<Panel*> (getContentComponent()); }
    void closeButtonPressed() override { setVisible (false); }                    // keeps what was typed until the plugin window closes
};
}

struct AiButton : juce::TextButton
{
    CandilixLink& link; juce::StringArray examples; std::unique_ptr<candilixAi::Window> window;
    AiButton (CandilixLink& l, juce::StringArray e) : TextButton ("AI"), link (l), examples (std::move (e)) { setTooltip ("Describe a sound in your own words and let Claude set it up"); onClick = [this] { open(); }; }
    void open() { if (! window) window = std::make_unique<candilixAi::Window> (link, examples, getTopLevelComponent()); else { window->setVisible (true); window->toFront (true); window->panel().text.grabKeyboardFocus(); } }
};
