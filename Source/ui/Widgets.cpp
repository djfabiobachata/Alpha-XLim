// Alpha XLim - widgets implementation.
#include "Widgets.h"

using namespace juce;

namespace xlim::ui
{

static float gainToDb (float g, float floorDb) { return g > 0.0f ? jmax (floorDb, 20.0f * std::log10 (g)) : floorDb; }

//==============================================================================
Knob::Knob (Style s) : style (s)
{
    setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    setMouseDragSensitivity (style == Style::big ? 320 : 220);
    setVelocityBasedMode (false);
    setVelocityModeParameters (0.4, 1, 0.09, true, ModifierKeys::shiftModifier);   // shift = fine
    setMouseCursor (MouseCursor::PointingHandCursor);
    setOpaque (true);
}

void Knob::paintBody (Graphics& g, Rectangle<float> area)
{
    const auto c = area.getCentre();
    const float R = area.getWidth() * 0.5f;
    const auto rp = getRotaryParameters();

    // value track
    {
        const float ra = R * 0.92f;
        Path track;
        track.addCentredArc (c.x, c.y, ra, ra, 0.0f, rp.startAngleRadians, rp.endAngleRadians, true);
        g.setColour (Colours::black.withAlpha (0.45f));
        g.strokePath (track, PathStrokeType (style == Style::big ? 6.0f : 4.0f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // shadow
    const float rs = R * 0.80f;
    g.setGradientFill (ColourGradient (Colours::black.withAlpha (0.55f), c.x, c.y + R * 0.1f, Colours::transparentBlack,
                                       c.x, c.y + rs * 1.25f, true));
    g.fillEllipse (Rectangle<float> (rs * 2.4f, rs * 2.4f).withCentre (c.translated (0, R * 0.08f)));

    // knurled skirt
    auto skirt = Rectangle<float> (rs * 2.0f, rs * 2.0f).withCentre (c);
    g.setGradientFill (ColourGradient (Colour (0xff4a423a), c.x, skirt.getY(), Colour (0xff15110e), c.x, skirt.getBottom(), false));
    g.fillEllipse (skirt);
    const int ridges = style == Style::big ? 48 : 30;
    for (int i = 0; i < ridges; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / (float) ridges;
        const auto p1 = c.getPointOnCircumference (rs * 0.80f, a);
        const auto p2 = c.getPointOnCircumference (rs * 0.985f, a);
        const float light = 0.5f + 0.5f * std::cos (a);   // lit from the top
        g.setColour (Colours::white.withAlpha (0.05f + 0.12f * light));
        g.drawLine ({ p1, p2 }, 1.2f);
        g.setColour (Colours::black.withAlpha (0.4f));
        g.drawLine ({ p1.translated (1.0f, 0), p2.translated (1.0f, 0) }, 0.8f);
    }
    g.setColour (Colours::black.withAlpha (0.8f));
    g.drawEllipse (skirt, 1.2f);

    // ivory cap
    const float rc = R * 0.58f;
    auto cap = Rectangle<float> (rc * 2.0f, rc * 2.0f).withCentre (c);
    g.setColour (Colours::black.withAlpha (0.4f));
    g.fillEllipse (cap.translated (0, 2.0f));
    g.setGradientFill (ColourGradient (colours::ivoryHi, c.x - rc * 0.4f, c.y - rc * 0.7f, colours::ivoryLo, c.x + rc * 0.5f, c.y + rc, true));
    g.fillEllipse (cap);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.0f), c.x, c.y, Colours::black.withAlpha (0.10f), c.x + rc, c.y, true));
    g.fillEllipse (cap);
    g.setColour (colours::ivoryEdge);
    g.drawEllipse (cap.reduced (0.5f), 1.0f);
    // concentric machining rings
    for (float k : { 0.78f, 0.55f })
    {
        g.setColour (Colours::black.withAlpha (0.06f));
        g.drawEllipse (cap.reduced (rc * (1.0f - k)), 1.0f);
    }
}

void Knob::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const float size = jmin (b.getWidth(), b.getHeight());
    const auto area = b.withSizeKeepingCentre (size, size);
    body.draw (g, getLocalBounds(), 0, [this, area] (Graphics& gb) { paintBackdrop (gb); paintBody (gb, area); }, true);

    const auto c = area.getCentre();
    const float R = size * 0.5f;
    const auto rp = getRotaryParameters();
    const float pos = (float) valueToProportionOfLength (getValue());
    const float angle = rp.startAngleRadians + pos * (rp.endAngleRadians - rp.startAngleRadians);

    // value arc
    if (pos > 0.002f)
    {
        const float ra = R * 0.92f;
        Path arc;
        arc.addCentredArc (c.x, c.y, ra, ra, 0.0f, rp.startAngleRadians, angle, true);
        const float w = style == Style::big ? 6.0f : 4.0f;
        g.setColour (colours::amberHot.withAlpha (isEnabled() ? 0.28f : 0.1f));
        g.strokePath (arc, PathStrokeType (w * 2.0f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (isEnabled() ? colours::amberHot : colours::amberDim);
        g.strokePath (arc, PathStrokeType (w * 0.7f, PathStrokeType::curved, PathStrokeType::rounded));
    }

    // pointer on the cap and marker on the skirt
    const float rc = R * 0.58f;
    g.setColour (colours::orangeDeep);
    g.drawLine ({ c.getPointOnCircumference (rc * 0.22f, angle), c.getPointOnCircumference (rc * 0.88f, angle) },
                style == Style::big ? 4.0f : 3.0f);
    const auto dot = c.getPointOnCircumference (R * 0.70f, angle);
    const float dr = style == Style::big ? 3.4f : 2.4f;
    g.setColour (colours::amberHot);
    g.fillEllipse (Rectangle<float> (dr * 2.0f, dr * 2.0f).withCentre (dot));
}

//==============================================================================
Lcd::Lcd (float h, Justification j, String g) : ghost (std::move (g)), fontH (h), just (j)
{
    setOpaque (true);
}

void Lcd::setText (const String& t)
{
    if (t != text)
    {
        text = t;
        repaint();
    }
}

void Lcd::setTextColour (Colour c)
{
    if (c != colour)
    {
        colour = c;
        repaint();
    }
}

void Lcd::paint (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    auto textArea = b.reduced (8.0f, 0.0f);
    back.draw (g, getLocalBounds(), 0, [&] (Graphics& gb) {
        paintBackdrop (gb);
        XLimLookAndFeel::drawRecess (gb, b.reduced (1.0f), 4.0f);
        gb.setGradientFill (ColourGradient (colours::lcdBg.brighter (0.15f), b.getCentreX(), b.getCentreY(),
                                            colours::lcdBg, b.getX(), b.getY(), true));
        gb.fillRoundedRectangle (b.reduced (3.0f), 3.0f);
        gb.setFont (Fonts::mono (fontH));
        gb.setColour (colours::lcdGhost);
        gb.drawText (ghost, textArea, just, false);
    }, true);

    if (text.isEmpty())
        return;
    g.setFont (Fonts::mono (fontH));
    g.setColour (colour.withAlpha (0.22f));
    g.drawText (text, textArea.translated (-1.0f, 0.0f), just, false);
    g.drawText (text, textArea.translated (1.0f, 0.0f), just, false);
    g.drawText (text, textArea.translated (0.0f, 1.0f), just, false);
    g.setColour (colour);
    g.drawText (text, textArea, just, false);
}

//==============================================================================
NeedleMeter::NeedleMeter() { setOpaque (true); }

float NeedleMeter::dbToAngle (float db) const
{
    const float t = std::sqrt (jlimit (0.0f, 20.0f, db) / 20.0f);
    return degreesToRadians (-41.0f + 82.0f * t);
}

void NeedleMeter::paintFace (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    paintBackdrop (g);
    // bezel
    g.setColour (colours::orangeDeep);
    g.fillRoundedRectangle (b, 6.0f);
    g.setGradientFill (ColourGradient (Colour (0xff3b322a), 0, b.getY(), Colour (0xff120e0b), 0, b.getBottom(), false));
    g.fillRoundedRectangle (b.reduced (2.0f), 5.0f);
    auto f = b.reduced (8.0f);
    g.setGradientFill (ColourGradient (Colour (0xfffbf3df), f.getCentreX(), f.getY() + f.getHeight() * 0.3f,
                                       Colour (0xffdccfae), f.getX(), f.getBottom(), true));
    g.fillRoundedRectangle (f, 3.0f);

    const Point<float> pivot (f.getCentreX(), f.getBottom() + f.getHeight() * 0.32f);
    const float radius = f.getHeight() * 1.02f;

    // scale arc
    Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius * 0.86f, radius * 0.86f, 0.0f, dbToAngle (0), dbToAngle (20), true);
    g.setColour (colours::ink);
    g.strokePath (arc, PathStrokeType (1.4f));
    Path red;
    red.addCentredArc (pivot.x, pivot.y, radius * 0.885f, radius * 0.885f, 0.0f, dbToAngle (10), dbToAngle (20), true);
    g.setColour (Colour (0xffd2381c));
    g.strokePath (red, PathStrokeType (5.0f));

    const float marks[] = { 0, 0.5f, 1, 1.5f, 2, 3, 4, 5, 6, 8, 10, 12, 15, 20 };
    const float labelled[] = { 0, 1, 2, 3, 4, 6, 8, 10, 15, 20 };
    for (float m : marks)
    {
        bool lab = false;
        for (float l : labelled) lab |= std::abs (l - m) < 0.01f;
        const float a = dbToAngle (m);
        g.setColour (colours::ink);
        g.drawLine ({ pivot.getPointOnCircumference (radius * 0.86f, a), pivot.getPointOnCircumference (radius * (lab ? 0.95f : 0.91f), a) },
                    lab ? 1.6f : 1.0f);
        if (lab)
        {
            const auto p = pivot.getPointOnCircumference (radius * 1.03f, a);
            g.setFont (Fonts::label (14.0f));
            g.setColour (m >= 10 ? Colour (0xffc02e14) : colours::ink);
            g.drawText (String ((int) m), Rectangle<float> (26, 14).withCentre (p), Justification::centred, false);
        }
    }
    g.setFont (Fonts::label (14.0f).withExtraKerningFactor (0.1f));
    g.setColour (colours::inkSoft);
    g.drawText ("ATTENUATION  dB", Rectangle<float> (f.getX(), f.getBottom() - 34.0f, f.getWidth(), 16.0f), Justification::centred, false);
    g.setFont (Fonts::title (9.0f));
    g.drawText ("ALPHA", Rectangle<float> (f.getX(), f.getBottom() - 18.0f, f.getWidth(), 12.0f), Justification::centred, false);

    // glass reflection
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.22f), f.getX(), f.getY(), Colours::white.withAlpha (0.0f),
                                       f.getX() + f.getWidth() * 0.4f, f.getY() + f.getHeight() * 0.5f, false));
    g.fillRoundedRectangle (f, 3.0f);
    g.setColour (Colours::black.withAlpha (0.25f));
    g.drawRoundedRectangle (f, 3.0f, 2.0f);
}

void NeedleMeter::setReduction (float db, float dt)
{
    db = jlimit (0.0f, 24.0f, db);
    if (db > needleDb)
        needleDb += (db - needleDb) * jmin (1.0f, dt / 0.012f);
    else
        needleDb += (db - needleDb) * jmin (1.0f, dt / 0.30f);

    if (db >= peakDb) { peakDb = db; peakTimer = 1.5f; }
    else if ((peakTimer -= dt) <= 0.0f) peakDb = jmax (db, peakDb - dt * 8.0f);

    if (std::abs (needleDb - drawnDb) > 0.02f || std::abs (peakDb - drawnPeak) > 0.05f)
        repaint();
}

void NeedleMeter::paint (Graphics& g)
{
    face.draw (g, getLocalBounds(), 0, [this] (Graphics& gb) { paintFace (gb); }, true);
    drawnDb = needleDb;
    drawnPeak = peakDb;

    auto f = getLocalBounds().toFloat().reduced (8.0f);
    const Point<float> pivot (f.getCentreX(), f.getBottom() + f.getHeight() * 0.32f);
    const float radius = f.getHeight() * 1.02f;
    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (f.toNearestInt());
        // peak hold marker
        if (peakDb > 0.1f)
        {
            const float a = dbToAngle (peakDb);
            const auto p = pivot.getPointOnCircumference (radius * 0.80f, a);
            g.setColour (colours::orange);
            g.fillEllipse (Rectangle<float> (6.0f, 6.0f).withCentre (p));
        }
        const float a = dbToAngle (needleDb);
        const auto tip = pivot.getPointOnCircumference (radius * 0.93f, a);
        const auto base = pivot.getPointOnCircumference (radius * 0.30f, a);
        g.setColour (Colours::black.withAlpha (0.18f));
        g.drawLine ({ base.translated (2.5f, 3.0f), tip.translated (2.5f, 3.0f) }, 2.0f);
        g.setColour (Colour (0xffc23a12));
        g.drawLine ({ base, tip }, 1.8f);
    }
    // pivot cover
    g.setColour (Colour (0xff1c1612));
    g.fillRect (Rectangle<float> (f.getX(), f.getBottom() - 6.0f, f.getWidth(), 6.0f));
}

//==============================================================================
Scope::Scope() { setOpaque (true); }

Rectangle<float> Scope::screen() const { return getLocalBounds().toFloat().reduced (10.0f); }

void Scope::push (float grDb, float outLinear)
{
    gr[(size_t) write] = grDb;
    out[(size_t) write] = outLinear;
    write = (write + 1) % points;
    // silence (e.g. transport stopped): once the whole display shows silence, stop repainting
    quietPoints = (grDb < 0.01f && outLinear < 1.0e-5f) ? quietPoints + 1 : 0;
    if (quietPoints <= points)
        dirty = true;
}

void Scope::commit()
{
    if (dirty)
        repaint (screen().toNearestInt());
}

void Scope::paintBack (Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    paintBackdrop (g);
    g.setColour (colours::orangeDeep);
    g.fillRoundedRectangle (b, 10.0f);
    g.setGradientFill (ColourGradient (Colour (0xffcfc6b5), 0, b.getY(), Colour (0xff7e766b), 0, b.getBottom(), false));
    g.fillRoundedRectangle (b.reduced (2.0f), 9.0f);
    g.setColour (Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (b.reduced (7.0f), 14.0f);

    const auto s = screen();
    g.setGradientFill (ColourGradient (Colour (0xff2a1608), s.getCentreX(), s.getCentreY(), Colour (0xff0c0603), s.getX(), s.getY(), true));
    g.fillRoundedRectangle (s, 12.0f);

    // grid: output level scale 0..-36 dBFS, 6 dB steps
    g.setFont (Fonts::mono (11.0f));
    for (int db = 0; db <= 36; db += 6)
    {
        const float y = s.getY() + 6.0f + (s.getHeight() - 12.0f) * (float) db / 36.0f;
        g.setColour (colours::amber.withAlpha (db == 0 ? 0.30f : 0.12f));
        g.drawHorizontalLine (roundToInt (y), s.getX() + 6.0f, s.getRight() - 6.0f);
        if (db > 0 && db < 36)
        {
            g.setColour (colours::amber.withAlpha (0.35f));
            g.drawText ("-" + String (db), Rectangle<float> (s.getRight() - 34.0f, y - 12.0f, 28.0f, 11.0f), Justification::centredRight, false);
        }
    }
    for (int i = 1; i < 6; ++i)
    {
        const float x = s.getX() + s.getWidth() * (float) i / 6.0f;
        g.setColour (colours::amber.withAlpha (0.07f));
        g.drawVerticalLine (roundToInt (x), s.getY() + 6.0f, s.getBottom() - 6.0f);
    }
    g.setColour (colours::amber.withAlpha (0.45f));
    g.drawText ("GR", Rectangle<float> (s.getX() + 10.0f, s.getY() + 8.0f, 30.0f, 12.0f), Justification::centredLeft, false);
    g.setColour (colours::cream.withAlpha (0.35f));
    g.drawText ("OUT", Rectangle<float> (s.getX() + 10.0f, s.getBottom() - 20.0f, 30.0f, 12.0f), Justification::centredLeft, false);

    Graphics::ScopedSaveState ss (g);
    Path clip;
    clip.addRoundedRectangle (s, 12.0f);
    g.reduceClipRegion (clip);
    for (float y = s.getY(); y < s.getBottom(); y += 3.0f)
    {
        g.setColour (Colours::black.withAlpha (0.16f));
        g.fillRect (s.getX(), y, s.getWidth(), 1.0f);
    }
    g.setGradientFill (ColourGradient (Colours::transparentBlack, s.getCentreX(), s.getCentreY(), Colours::black.withAlpha (0.5f),
                                       s.getX(), s.getY(), true));
    g.fillRect (s);
    g.setGradientFill (ColourGradient (Colours::white.withAlpha (0.08f), s.getX(), s.getY(), Colours::transparentWhite,
                                       s.getX() + s.getWidth() * 0.35f, s.getY() + s.getHeight() * 0.45f, false));
    g.fillRect (s);
}

void Scope::paint (Graphics& g)
{
    back.draw (g, getLocalBounds(), 0, [this] (Graphics& gb) { paintBack (gb); }, true);
    dirty = false;

    const auto s = screen();
    const float top = s.getY() + 6.0f, h = s.getHeight() - 12.0f;
    const float x0 = s.getX() + 4.0f, w = s.getWidth() - 8.0f;
    const float dx = w / (float) (points - 1);

    {
        Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (s.toNearestInt());

        // three history points per drawn vertex (max of them): fewer path edges, same look
        constexpr int step = 3;
        const int n = points / step;
        const float dxs = w / (float) (n - 1);
        Path outLine, grFill, grLine;
        outLine.preallocateSpace (3 * n + 6);
        grFill.preallocateSpace (3 * n + 12);
        grLine.preallocateSpace (3 * n + 6);
        grFill.startNewSubPath (x0, top);
        for (int i = 0; i < n; ++i)
        {
            float o = 0.0f, r = 0.0f;
            for (int k = 0; k < step; ++k)
            {
                const int idx = (write + i * step + k) % points;
                o = jmax (o, out[(size_t) idx]);
                r = jmax (r, gr[(size_t) idx]);
            }
            const float x = x0 + dxs * (float) i;
            const float yo = top + h * (-gainToDb (o, -36.0f) / 36.0f);
            if (i == 0) outLine.startNewSubPath (x, yo); else outLine.lineTo (x, yo);
            const float yg = top + h * jlimit (0.0f, 1.0f, r / 36.0f);
            grFill.lineTo (x, yg);
            if (i == 0) grLine.startNewSubPath (x, yg); else grLine.lineTo (x, yg);
        }
        grFill.lineTo (x0 + w, top);
        grFill.closeSubPath();

        // output level: a thin line (a filled area would blend most of the screen every frame)
        g.setColour (colours::cream.withAlpha (0.6f));
        g.strokePath (outLine, PathStrokeType (1.2f, PathStrokeType::mitered, PathStrokeType::butt));
        g.setColour (colours::amber.withAlpha (0.42f));
        g.fillPath (grFill);
        g.setColour (colours::amberHot);
        g.strokePath (grLine, PathStrokeType (1.8f, PathStrokeType::mitered, PathStrokeType::butt));
    }
}

//==============================================================================
LedMeters::LedMeters (int n)
    : numBars (n), levelDb ((size_t) n, -100.0f), holdDb ((size_t) n, -100.0f), holdTimer ((size_t) n, 0.0f),
      drawnLit ((size_t) n, -1), drawnHold ((size_t) n, -1)
{
    setOpaque (true);
}

Rectangle<float> LedMeters::barArea (int bar) const
{
    const auto b = getLocalBounds().toFloat().reduced (4.0f);
    const float gap = 6.0f;
    const float w = (b.getWidth() - gap * (float) (numBars - 1)) / (float) numBars;
    return { b.getX() + (float) bar * (w + gap), b.getY(), w, b.getHeight() };
}

Rectangle<float> LedMeters::segArea (int bar, int seg) const
{
    const auto a = barArea (bar).reduced (3.0f);
    const float sh = a.getHeight() / (float) segments;
    return { a.getX(), a.getBottom() - sh * (float) (seg + 1) + 1.0f, a.getWidth(), sh - 2.0f };
}

Colour LedMeters::segColour (int seg) const
{
    if (seg >= segments - 1) return colours::red;
    if (seg >= segments - 6) return colours::amberHot;
    return colours::amber;
}

int LedMeters::litSegments (float db) const
{
    if (db <= minDb) return 0;
    return jlimit (0, segments, (int) std::ceil ((db - minDb) / (-minDb) * (float) segments - 0.001f));
}

void LedMeters::setLevels (const float* linear, float dt)
{
    bool changed = false;
    for (int i = 0; i < numBars; ++i)
    {
        const float db = gainToDb (linear[i], -100.0f);
        auto& l = levelDb[(size_t) i];
        l = db >= l ? db : jmax (db, l - 26.0f * dt);
        auto& h = holdDb[(size_t) i];
        auto& t = holdTimer[(size_t) i];
        if (db >= h) { h = db; t = 1.2f; }
        else if ((t -= dt) <= 0.0f) h = jmax (l, h - 20.0f * dt);
        changed |= litSegments (l) != drawnLit[(size_t) i] || litSegments (h) != drawnHold[(size_t) i];
    }
    if (changed)
        repaint();
}

void LedMeters::paint (Graphics& g)
{
    back.draw (g, getLocalBounds(), 0, [this] (Graphics& gb) {
        paintBackdrop (gb);
        for (int b = 0; b < numBars; ++b)
        {
            XLimLookAndFeel::drawRecess (gb, barArea (b), 3.0f);
            for (int s = 0; s < segments; ++s)
            {
                gb.setColour (segColour (s).withMultipliedBrightness (0.22f).withAlpha (0.9f));
                gb.fillRect (segArea (b, s));
            }
        }
    }, true);

    for (int b = 0; b < numBars; ++b)
    {
        const int lit = litSegments (levelDb[(size_t) b]);
        const int hold = litSegments (holdDb[(size_t) b]);
        drawnLit[(size_t) b] = lit;
        drawnHold[(size_t) b] = hold;
        for (int s = 0; s < lit; ++s)
        {
            g.setColour (segColour (s));
            g.fillRect (segArea (b, s));
        }
        if (hold > lit && hold > 0)
        {
            g.setColour (segColour (hold - 1));
            g.fillRect (segArea (b, hold - 1));
        }
    }
}

} // namespace xlim::ui
