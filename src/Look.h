// Shared Candilix look: colours, font, knobs and logo. AGPL-3.0-or-later.
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "DnbData.h"
using namespace juce;

namespace
{
const Colour bg (0xff17181d), panel (0xff22232b), panelHi (0xff2c2d37), line (0xff3a3c48), orange (0xffff8c24), pale (0xffffb968), text (0xffeeeeee), dim (0xff9b9ca8);

struct Fonts : DeletedAtShutdown
{
    Typeface::Ptr reg = Typeface::createSystemTypefaceFor (DnbData::LatoRegular_ttf, DnbData::LatoRegular_ttfSize),
                  bold = Typeface::createSystemTypefaceFor (DnbData::LatoBold_ttf, DnbData::LatoBold_ttfSize);
    ~Fonts() override { clearSingletonInstance(); }
    JUCE_DECLARE_SINGLETON_INLINE (Fonts, false)
};
Font lato (float h, bool bold = false, float track = 0)
{
    auto* f = Fonts::getInstance();
    return Font (FontOptions (bold ? f->bold : f->reg).withHeight (h).withKerningFactor (track));
}

struct Look : LookAndFeel_V4
{
    Look()
    {
        setColour (PopupMenu::backgroundColourId, panel); setColour (PopupMenu::textColourId, text);
        setColour (PopupMenu::highlightedBackgroundColourId, orange); setColour (PopupMenu::highlightedTextColourId, bg);
        setColour (Slider::textBoxTextColourId, text); setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
        setColour (TextButton::buttonColourId, panelHi); setColour (TextButton::buttonOnColourId, orange);
        setColour (TextButton::textColourOffId, text); setColour (TextButton::textColourOnId, bg);
        setColour (ComboBox::outlineColourId, line);
        setColour (ScrollBar::thumbColourId, orange.withAlpha (.75f));
        setColour (AlertWindow::backgroundColourId, panel); setColour (AlertWindow::textColourId, text);
        setColour (TooltipWindow::backgroundColourId, Colour (0xff0f1013)); setColour (TooltipWindow::textColourId, text);
    }
    Font getTextButtonFont (TextButton&, int h) override { return lato (jmin (14.f, (float) h * 0.62f), true); }
    Font getPopupMenuFont() override { return lato (15.f); }
    Font getLabelFont (Label&) override { return lato (13.f); }
    Font getSliderPopupFont (Slider&) override { return lato (14.f, true); }
    Font getAlertWindowTitleFont() override { return lato (18.f, true); }
    Font getAlertWindowMessageFont() override { return lato (15.f); }
    Font getAlertWindowFont() override { return lato (14.f); }
    Rectangle<int> getTooltipBounds (const String& t, Point<int> pos, Rectangle<int> area) override
    {
        const int w = roundToInt (GlyphArrangement::getStringWidth (lato (13.f), t)) + 16;
        return Rectangle<int> (pos.x > area.getCentreX() ? pos.x - w - 12 : pos.x + 18, pos.y > area.getCentreY() ? pos.y - 28 : pos.y + 16, w, 24).constrainedWithin (area);
    }
    void drawTooltip (Graphics& g, const String& t, int w, int h) override
    {
        g.fillAll (Colour (0xff0f1013)); g.setColour (line); g.drawRect (0, 0, w, h);
        g.setColour (text); g.setFont (lato (13.f)); g.drawText (t, 0, 0, w, h, Justification::centred);
    }
    void drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, Slider& s) override
    {
        auto r = Rectangle<int> (x, y, w, h).toFloat().reduced (3);
        const float rad = jmin (r.getWidth(), r.getHeight()) / 2, a = a0 + pos * (a1 - a0);
        const auto c = r.getCentre();
        const bool mid = s.getMinimum() < 0 && s.getMaximum() == -s.getMinimum();
        Path back, on, ptr;
        back.addCentredArc (c.x, c.y, rad, rad, 0, a0, a1, true);
        on.addCentredArc (c.x, c.y, rad, rad, 0, mid ? (a0 + a1) / 2 : a0, a, true);
        g.setColour (line); g.strokePath (back, PathStrokeType (3.f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (s.isEnabled() ? orange : dim.withAlpha (0.4f)); g.strokePath (on, PathStrokeType (3.f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (panelHi.brighter (0.15f)); g.fillEllipse (Rectangle<float> (rad * 1.35f, rad * 1.35f).withCentre (c));
        ptr.addRoundedRectangle (-1.2f, -rad * 0.62f, 2.4f, rad * 0.42f, 1.f);
        g.setColour (s.isEnabled() ? text : dim); g.fillPath (ptr, AffineTransform::rotation (a).translated (c));
    }
    void drawLinearSlider (Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider::SliderStyle, Slider& s) override
    {
        auto r = Rectangle<int> (x, y, w, h).toFloat();
        if (s.isBar())
        {
            g.setColour (Colour (0xff101116)); g.fillRoundedRectangle (r, 3);
            g.setColour (line); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1);
            return;
        }
        auto t = r.withSizeKeepingCentre (r.getWidth(), 4);
        g.setColour (line); g.fillRoundedRectangle (t, 2);
        g.setColour (orange); g.fillRoundedRectangle (t.withRight (pos), 2);
        g.setColour (pale); g.fillEllipse (Rectangle<float> (12, 12).withCentre ({ pos, r.getCentreY() }));
    }
};

void drawMark (Graphics& g, Rectangle<float> r)
{
    const auto t = AffineTransform::scale (r.getWidth() / 100.f).translated (r.getPosition());
    Path tile, ring, bars;
    tile.addRoundedRectangle (0, 0, 100, 100, 20);
    ring.addCentredArc (54, 50, 34, 34, 0, degreesToRadians (54.f), degreesToRadians (-234.f), true);
    Path st; PathStrokeType (13, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath (st, ring);
    bars.addRoundedRectangle (42, 42, 8, 16, 3); bars.addRoundedRectangle (55, 34, 8, 32, 3); bars.addRoundedRectangle (68, 44, 8, 12, 3);
    g.setColour (orange); g.fillPath (tile, t);
    g.setColour (bg); g.fillPath (st, t); g.fillPath (bars, t);
}

}
