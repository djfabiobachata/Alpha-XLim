// Alpha XLim - palette, fonts and the cached-layer helper used by every widget.
#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

#include <functional>

namespace xlim::ui
{

namespace colours
{
    // chassis: warm ivory
    const juce::Colour ivory      { 0xffece3cc };
    const juce::Colour ivoryHi    { 0xfff7f1e2 };
    const juce::Colour ivoryLo    { 0xffd5c9ab };
    const juce::Colour ivoryEdge  { 0xffa8997a };
    // panels: burnt orange
    const juce::Colour orange     { 0xffd9631f };
    const juce::Colour orangeHi   { 0xffeb7f35 };
    const juce::Colour orangeLo   { 0xffb24f17 };
    const juce::Colour orangeDeep { 0xff7e3510 };
    const juce::Colour header     { 0xff9a4114 };
    // ink
    const juce::Colour ink        { 0xff2a221c };
    const juce::Colour inkSoft    { 0xff5c4e42 };
    const juce::Colour cream      { 0xfffff4dc };   // text on orange
    // displays
    const juce::Colour recess     { 0xff17100b };
    const juce::Colour lcdBg      { 0xff1d1209 };
    const juce::Colour lcdGhost   { 0xff3a2210 };
    const juce::Colour amber      { 0xffffa040 };
    const juce::Colour amberHot   { 0xffffd28a };
    const juce::Colour amberDim   { 0xff8a4a17 };
    const juce::Colour red        { 0xffff4a26 };
    const juce::Colour metalHi    { 0xffe4ddd0 };
    const juce::Colour metalLo    { 0xff6c645a };
}

/** Fonts embedded in the binary (SIL OFL). Typefaces are created once and shared. */
struct Fonts
{
    static juce::Font title (float h);   // Michroma
    static juce::Font label (float h);   // Barlow Condensed Bold
    static juce::Font labelSemi (float h);
    static juce::Font mono (float h);    // Share Tech Mono
};

/** A pre-rendered layer: painted once per size / display scale / key, then blitted 1:1.
    All static graphics (gradients, textures, text, scales) live in these layers so that
    the meter refreshes only copy pixels. */
struct CachedLayer
{
    juce::Image image;
    float scale = 0.0f;
    juce::Rectangle<int> area;
    int key = -1;

    void invalidate() { image = {}; }

    template <typename PaintFn>
    void draw (juce::Graphics& g, juce::Rectangle<int> bounds, int k, PaintFn&& paintFn, bool opaque = false)
    {
        const float s = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (image.isNull() || std::abs (s - scale) > 0.001f || bounds != area || k != key)
        {
            scale = s;
            area = bounds;
            key = k;
            image = juce::Image (opaque ? juce::Image::RGB : juce::Image::ARGB, juce::jmax (1, juce::roundToInt ((float) bounds.getWidth() * s)),
                                 juce::jmax (1, juce::roundToInt ((float) bounds.getHeight() * s)), true);
            juce::Graphics gi (image);
            gi.addTransform (juce::AffineTransform::scale (s).translated (-(float) bounds.getX() * s, -(float) bounds.getY() * s));
            paintFn (gi);
        }
        g.drawImage (image, bounds.toFloat());
    }
};

/** Widgets that are drawn on top of the editor background get a copy of it in their own
    cached layer, so they can be opaque: a meter refresh then never repaints the parent. */
struct BackdropClient
{
    std::function<void (juce::Graphics&)> backdrop;
    void paintBackdrop (juce::Graphics& g) const { if (backdrop) backdrop (g); }
};

} // namespace xlim::ui
