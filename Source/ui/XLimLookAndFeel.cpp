// Alpha XLim - look & feel implementation.
#include "XLimLookAndFeel.h"

#include "XLimAssets.h"

using namespace juce;

namespace xlim::ui
{

//==============================================================================
namespace
{
Typeface::Ptr makeTypeface (const char* data, int size)
{
    return Typeface::createSystemTypefaceFor (data, (size_t) size);
}

const Typeface::Ptr& titleFace()
{
    static Typeface::Ptr t = makeTypeface (XLimAssets::MichromaRegular_ttf, XLimAssets::MichromaRegular_ttfSize);
    return t;
}
const Typeface::Ptr& labelFace()
{
    static Typeface::Ptr t = makeTypeface (XLimAssets::BarlowCondensedBold_ttf, XLimAssets::BarlowCondensedBold_ttfSize);
    return t;
}
const Typeface::Ptr& labelSemiFace()
{
    static Typeface::Ptr t = makeTypeface (XLimAssets::BarlowCondensedSemiBold_ttf, XLimAssets::BarlowCondensedSemiBold_ttfSize);
    return t;
}
const Typeface::Ptr& monoFace()
{
    static Typeface::Ptr t = makeTypeface (XLimAssets::ShareTechMonoRegular_ttf, XLimAssets::ShareTechMonoRegular_ttfSize);
    return t;
}
} // namespace

Font Fonts::title (float h) { return Font (FontOptions (titleFace()).withHeight (h)); }
Font Fonts::label (float h) { return Font (FontOptions (labelFace()).withHeight (h)); }
Font Fonts::labelSemi (float h) { return Font (FontOptions (labelSemiFace()).withHeight (h)); }
Font Fonts::mono (float h) { return Font (FontOptions (monoFace()).withHeight (h)); }

//==============================================================================
XLimLookAndFeel::XLimLookAndFeel()
{
    setColour (PopupMenu::backgroundColourId, colours::recess);
    setColour (PopupMenu::textColourId, colours::amber);
    setColour (PopupMenu::highlightedBackgroundColourId, colours::orangeLo);
    setColour (PopupMenu::highlightedTextColourId, colours::cream);
    setColour (TooltipWindow::backgroundColourId, colours::ink);
    setColour (TooltipWindow::textColourId, colours::cream);
}

void XLimLookAndFeel::drawLamp (Graphics& g, Point<float> c, float r, bool on, Colour colour)
{
    if (on)
    {
        g.setGradientFill (ColourGradient (colour.withAlpha (0.45f), c.x, c.y, colour.withAlpha (0.0f), c.x + r * 2.6f, c.y, true));
        g.fillEllipse (Rectangle<float> (r * 5.2f, r * 5.2f).withCentre (c));
    }
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillEllipse (Rectangle<float> (r * 2.5f, r * 2.5f).withCentre (c));
    const auto body = Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c);
    if (on)
        g.setGradientFill (ColourGradient (colour.brighter (0.9f), c.x - r * 0.3f, c.y - r * 0.4f, colour, c.x + r, c.y + r, true));
    else
        g.setGradientFill (ColourGradient (colour.withMultipliedBrightness (0.35f), c.x - r * 0.3f, c.y - r * 0.4f,
                                           colour.withMultipliedBrightness (0.15f), c.x + r, c.y + r, true));
    g.fillEllipse (body);
    g.setColour (Colours::white.withAlpha (on ? 0.55f : 0.18f));
    g.fillEllipse (Rectangle<float> (r * 0.7f, r * 0.45f).withCentre ({ c.x - r * 0.25f, c.y - r * 0.45f }));
}

void XLimLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    const auto kind = b.getProperties()["kind"].toString();
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();

    if (kind == "power")
    {
        const float d = jmin (r.getWidth(), r.getHeight());
        auto c = r.withSizeKeepingCentre (d, d);
        const auto ctr = c.getCentre();
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillEllipse (c.translated (0, 2.0f));
        g.setGradientFill (ColourGradient (colours::metalHi, ctr.x, c.getY(), colours::metalLo, ctr.x, c.getBottom(), false));
        g.fillEllipse (c);
        auto inner = c.reduced (d * 0.12f);
        g.setGradientFill (ColourGradient (down ? colours::ink : Colour (0xff3a322b), ctr.x, inner.getY(),
                                           Colour (0xff17120e), ctr.x, inner.getBottom(), false));
        g.fillEllipse (inner);
        // power symbol
        const auto col = on ? colours::red : (highlighted ? colours::amberHot : colours::amber);
        const float ir = inner.getWidth() * 0.26f;
        Path p;
        p.addCentredArc (ctr.x, ctr.y, ir, ir, 0.0f, 0.6f, MathConstants<float>::twoPi - 0.6f, true);
        if (on)
        {
            g.setColour (col.withAlpha (0.35f));
            g.strokePath (p, PathStrokeType (ir * 0.6f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        g.setColour (col);
        g.strokePath (p, PathStrokeType (ir * 0.24f, PathStrokeType::curved, PathStrokeType::rounded));
        g.drawLine (ctr.x, ctr.y - ir * 1.25f, ctr.x, ctr.y - ir * 0.2f, ir * 0.24f);
        return;
    }

    if (kind == "arrowL" || kind == "arrowR")
    {
        g.setColour (Colours::black.withAlpha (0.3f));
        g.fillRoundedRectangle (r.translated (0, 1.5f), 4.0f);
        g.setGradientFill (ColourGradient (down ? Colour (0xff201914) : Colour (0xff3d342c), 0, r.getY(),
                                           Colour (0xff1a1410), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (Colours::white.withAlpha (0.12f));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        const auto c = r.getCentre();
        const float s = r.getHeight() * 0.2f;
        Path t;
        if (kind == "arrowL")
            t.addTriangle (c.x - s, c.y, c.x + s * 0.8f, c.y - s, c.x + s * 0.8f, c.y + s);
        else
            t.addTriangle (c.x + s, c.y, c.x - s * 0.8f, c.y - s, c.x - s * 0.8f, c.y + s);
        g.setColour (highlighted ? colours::amberHot : colours::cream);
        g.fillPath (t);
        return;
    }

    if (kind == "seg")
    {
        g.setColour (Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0, 1.5f), 3.0f);
        if (on)
        {
            g.setGradientFill (ColourGradient (colours::amberHot, 0, r.getY(), colours::amber, 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f);
            g.setColour (colours::amberHot.withAlpha (0.35f));
            g.drawRoundedRectangle (r.expanded (1.0f), 4.0f, 2.0f);
        }
        else
        {
            g.setGradientFill (ColourGradient (highlighted ? colours::ivoryHi : colours::ivory, 0, r.getY(),
                                               colours::ivoryLo, 0, r.getBottom(), false));
            g.fillRoundedRectangle (r, 3.0f);
        }
        g.setColour (colours::orangeDeep.withAlpha (0.8f));
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);
        return;
    }

    // "lamp" (default)
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0, 2.0f), 4.0f);
    g.setGradientFill (ColourGradient (down ? Colour (0xff1e1814) : (highlighted ? Colour (0xff463c33) : Colour (0xff3a3129)),
                                       0, r.getY(), Colour (0xff1b1511), 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 4.0f);
    g.setColour (Colours::white.withAlpha (0.14f));
    g.drawHorizontalLine (roundToInt (r.getY() + 1.0f), r.getX() + 4.0f, r.getRight() - 4.0f);
    g.setColour (Colours::black.withAlpha (0.7f));
    g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
    const float lr = jmin (r.getHeight() * 0.17f, 6.0f);
    drawLamp (g, { r.getX() + lr * 2.4f + 2.0f, r.getCentreY() }, lr, on, colours::amber);
}

void XLimLookAndFeel::drawButtonText (Graphics& g, TextButton& b, bool highlighted, bool)
{
    const auto kind = b.getProperties()["kind"].toString();
    if (kind == "power" || kind == "arrowL" || kind == "arrowR")
        return;
    auto r = b.getLocalBounds().toFloat();
    const bool on = b.getToggleState();
    const float fh = jmin (17.0f, r.getHeight() * 0.62f);

    if (kind == "seg")
    {
        g.setFont (Fonts::label (fh));
        g.setColour (on ? colours::ink : (highlighted ? colours::ink : colours::inkSoft));
        g.drawText (b.getButtonText(), r, Justification::centred, false);
        return;
    }

    const float lr = jmin (r.getHeight() * 0.17f, 6.0f);
    r.removeFromLeft (lr * 4.4f + 2.0f);
    g.setFont (Fonts::label (fh));
    g.setColour (on ? colours::cream : colours::cream.withAlpha (highlighted ? 0.85f : 0.65f));
    g.drawText (b.getButtonText(), r.reduced (2.0f, 0.0f), Justification::centredLeft, false);
}

//==============================================================================
PopupMenu::Options XLimLookAndFeel::getOptionsForComboBoxPopupMenu (ComboBox& box, Label& label)
{
    return LookAndFeel_V4::getOptionsForComboBoxPopupMenu (box, label);
}

void XLimLookAndFeel::drawPopupMenuBackground (Graphics& g, int width, int height)
{
    g.fillAll (colours::recess);
    g.setColour (colours::orangeLo);
    g.drawRect (0, 0, width, height, 1);
}

void XLimLookAndFeel::drawPopupMenuItem (Graphics& g, const Rectangle<int>& area, bool isSeparator, bool isActive,
                                         bool isHighlighted, bool isTicked, bool, const String& text,
                                         const String&, const Drawable*, const Colour*)
{
    if (isSeparator)
    {
        g.setColour (colours::amberDim.withAlpha (0.5f));
        g.fillRect (area.reduced (8, area.getHeight() / 2).withHeight (1));
        return;
    }
    auto r = area.reduced (2, 1);
    if (isHighlighted && isActive)
    {
        g.setColour (colours::orangeLo);
        g.fillRect (r);
    }
    g.setFont (Fonts::mono (jmin (18.0f, (float) area.getHeight() * 0.7f)));
    g.setColour (isHighlighted ? colours::cream : (isTicked ? colours::amberHot : colours::amber));
    g.drawText ((isTicked ? "> " : "  ") + text, r.reduced (8, 0), Justification::centredLeft, true);
}

Font XLimLookAndFeel::getPopupMenuFont() { return Fonts::mono (18.0f); }

void XLimLookAndFeel::drawTooltip (Graphics& g, const String& text, int width, int height)
{
    g.fillAll (colours::ink);
    g.setColour (colours::orange);
    g.drawRect (0, 0, width, height, 1);
    g.setColour (colours::cream);
    g.setFont (Fonts::labelSemi (16.0f));
    g.drawFittedText (text, Rectangle<int> (width, height).reduced (8, 4), Justification::centredLeft, 3);
}

Rectangle<int> XLimLookAndFeel::getTooltipBounds (const String& tipText, Point<int> screenPos, Rectangle<int> parentArea)
{
    const int w = jmin (360, 24 + (int) GlyphArrangement::getStringWidth (Fonts::labelSemi (16.0f), tipText));
    const int h = w >= 360 ? 48 : 28;
    return Rectangle<int> (screenPos.x > parentArea.getCentreX() ? screenPos.x - (w + 12) : screenPos.x + 24,
                           screenPos.y > parentArea.getCentreY() ? screenPos.y - (h + 6) : screenPos.y + 6, w, h)
        .constrainedWithin (parentArea);
}

//==============================================================================
void XLimLookAndFeel::drawScrew (Graphics& g, Point<float> c, float r, float angle)
{
    g.setColour (Colours::black.withAlpha (0.35f));
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c.translated (0, 0.8f)));
    g.setGradientFill (ColourGradient (colours::metalHi, c.x - r, c.y - r, colours::metalLo, c.x + r, c.y + r, false));
    g.fillEllipse (Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (c));
    g.setColour (Colours::black.withAlpha (0.55f));
    const auto d = Point<float> (std::cos (angle), std::sin (angle)) * (r * 0.75f);
    g.drawLine ({ c - d, c + d }, jmax (1.0f, r * 0.28f));
}

void XLimLookAndFeel::drawPanel (Graphics& g, Rectangle<float> r, const String& title)
{
    const float corner = 7.0f;
    g.setColour (Colours::black.withAlpha (0.18f));
    g.fillRoundedRectangle (r.translated (0, 3.0f).expanded (1.0f), corner);
    g.setColour (Colours::black.withAlpha (0.22f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), corner);

    g.setGradientFill (ColourGradient (colours::orangeHi, 0, r.getY(), colours::orange, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, corner);

    // header band
    auto head = r.withHeight (26.0f);
    {
        Path hp;
        hp.addRoundedRectangle (head.getX(), head.getY(), head.getWidth(), head.getHeight(), corner, corner, true, true, false, false);
        g.setGradientFill (ColourGradient (colours::header.brighter (0.12f), 0, head.getY(), colours::header, 0, head.getBottom(), false));
        g.fillPath (hp);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawHorizontalLine (roundToInt (head.getBottom()), head.getX(), head.getRight());
        g.setColour (colours::orangeHi.brighter (0.2f).withAlpha (0.6f));
        g.drawHorizontalLine (roundToInt (head.getBottom()) + 1, head.getX(), head.getRight());
    }
    if (title.isNotEmpty())
    {
        auto f = Fonts::label (18.0f).withExtraKerningFactor (0.12f);
        g.setFont (f);
        g.setColour (Colours::black.withAlpha (0.35f));
        g.drawText (title, head.translated (0, 1.0f), Justification::centred, false);
        g.setColour (colours::cream);
        g.drawText (title, head, Justification::centred, false);
    }

    // edges
    g.setColour (colours::orangeHi.brighter (0.35f).withAlpha (0.5f));
    g.drawRoundedRectangle (r.reduced (1.0f), corner - 1.0f, 1.0f);
    g.setColour (colours::orangeDeep);
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.2f);

    // fine grain
    Random rnd ((int64) (r.getX() * 31 + r.getY() * 17));
    g.setColour (Colours::black.withAlpha (0.035f));
    for (int i = 0; i < (int) (r.getWidth() * r.getHeight() / 90.0f); ++i)
        g.fillRect (r.getX() + rnd.nextFloat() * r.getWidth(), r.getY() + 27.0f + rnd.nextFloat() * (r.getHeight() - 28.0f), 1.0f, 1.0f);

    drawScrew (g, { r.getX() + 9.0f, r.getBottom() - 9.0f }, 3.6f, 0.7f);
    drawScrew (g, { r.getRight() - 9.0f, r.getBottom() - 9.0f }, 3.6f, 2.1f);
}

void XLimLookAndFeel::drawRecess (Graphics& g, Rectangle<float> r, float corner)
{
    g.setColour (colours::orangeHi.brighter (0.4f).withAlpha (0.45f));
    g.fillRoundedRectangle (r.translated (0, 1.0f).expanded (1.0f), corner + 1.0f);
    g.setColour (Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.expanded (1.0f), corner + 1.0f);
    g.setColour (colours::recess);
    g.fillRoundedRectangle (r, corner);
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.55f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 8.0f, false));
    g.fillRoundedRectangle (r, corner);
}

void XLimLookAndFeel::drawVent (Graphics& g, Rectangle<float> r, int slots)
{
    g.setColour (Colours::black.withAlpha (0.15f));
    g.fillRoundedRectangle (r.translated (0, 1.5f), 6.0f);
    g.setGradientFill (ColourGradient (colours::ivoryLo, 0, r.getY(), colours::ivory, 0, r.getBottom(), false));
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (colours::ivoryEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
    const float w = (r.getWidth() - 16.0f) / (float) slots;
    for (int i = 0; i < slots; ++i)
    {
        auto s = Rectangle<float> (r.getX() + 8.0f + (float) i * w + w * 0.25f, r.getY() + 8.0f, w * 0.5f, r.getHeight() - 16.0f);
        g.setColour (Colours::white.withAlpha (0.6f));
        g.fillRoundedRectangle (s.translated (0, 1.0f), s.getWidth() * 0.5f);
        g.setColour (colours::ink.withAlpha (0.85f));
        g.fillRoundedRectangle (s, s.getWidth() * 0.5f);
    }
}

void XLimLookAndFeel::drawText (Graphics& g, const String& t, Rectangle<float> r, Font f, Colour c, Justification j)
{
    g.setFont (f);
    g.setColour (Colours::black.withAlpha (0.28f));
    g.drawText (t, r.translated (0, 1.0f), j, false);
    g.setColour (c);
    g.drawText (t, r, j, false);
}

void XLimLookAndFeel::drawEngraved (Graphics& g, const String& t, Rectangle<float> r, Font f, Justification j)
{
    g.setFont (f);
    g.setColour (Colours::white.withAlpha (0.7f));
    g.drawText (t, r.translated (0, 1.0f), j, false);
    g.setColour (colours::ink);
    g.drawText (t, r, j, false);
}

} // namespace xlim::ui
