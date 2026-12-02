// Alpha XLim - widgets: knobs, LCDs, attenuation needle meter, CRT scope, LED meters.
//
// Performance rules followed by every widget:
//  - all static graphics are rendered once into a CachedLayer (at the real display scale)
//  - the dynamic part is drawn on top, and only when the value visibly changed
//  - widgets are opaque (their cached layer starts with a copy of the editor background),
//    so a refresh never makes the editor repaint what is behind them
#pragma once

#include "XLimLookAndFeel.h"

#include <array>
#include <vector>

namespace xlim::ui
{

/** Rotary knob with a cached body; only the pointer and the value arc are redrawn. */
class Knob final : public juce::Slider, public BackdropClient
{
public:
    enum class Style { big, small };
    explicit Knob (Style s);
    void paint (juce::Graphics&) override;
    void resized() override { body.invalidate(); }

private:
    void paintBody (juce::Graphics&, juce::Rectangle<float> area);
    Style style;
    CachedLayer body;
};

/** Amber segment-style LCD read-out. */
class Lcd final : public juce::Component, public juce::SettableTooltipClient, public BackdropClient
{
public:
    explicit Lcd (float fontHeight = 22.0f, juce::Justification j = juce::Justification::centred, juce::String ghost = "888.8");
    void setText (const juce::String& t);
    void setTextColour (juce::Colour c);
    void paint (juce::Graphics&) override;
    void resized() override { back.invalidate(); }
    std::function<void()> onClick;
    void mouseUp (const juce::MouseEvent& e) override { if (onClick && e.mouseWasClicked()) onClick(); }

private:
    juce::String text, ghost;
    float fontH;
    juce::Justification just;
    juce::Colour colour = colours::amber;
    CachedLayer back;
};

/** Analog attenuation meter (needle) with an ivory face. */
class NeedleMeter final : public juce::Component, public BackdropClient
{
public:
    NeedleMeter();
    /** gain reduction in dB (positive). Call from the UI timer. */
    void setReduction (float db, float dtSeconds);
    void paint (juce::Graphics&) override;
    void resized() override { face.invalidate(); }

private:
    float dbToAngle (float db) const;
    void paintFace (juce::Graphics&);
    CachedLayer face;
    float needleDb = 0.0f, drawnDb = -1.0f;
    float peakDb = 0.0f, peakTimer = 0.0f, drawnPeak = -1.0f;
};

/** CRT history display: output level (ivory) and gain reduction (amber), scrolling. */
class Scope final : public juce::Component, public juce::SettableTooltipClient, public BackdropClient
{
public:
    Scope();
    void push (float grDb, float outLinear);
    void commit();   // repaint if something was pushed
    void paint (juce::Graphics&) override;
    void resized() override { back.invalidate(); }
    static constexpr int points = 300;

private:
    void paintBack (juce::Graphics&);
    juce::Rectangle<float> screen() const;
    std::array<float, points> gr {}, out {};
    int write = 0, quietPoints = 0;
    bool dirty = true;
    CachedLayer back;
};

/** Vertical segmented LED meters (several bars side by side). */
class LedMeters final : public juce::Component, public BackdropClient
{
public:
    explicit LedMeters (int numBars);
    void setLevels (const float* linear, float dtSeconds);
    void paint (juce::Graphics&) override;
    void resized() override { back.invalidate(); }
    static constexpr int segments = 26;
    static constexpr float minDb = -39.0f;

private:
    int litSegments (float db) const;
    juce::Rectangle<float> barArea (int bar) const;
    juce::Rectangle<float> segArea (int bar, int seg) const;
    juce::Colour segColour (int seg) const;
    int numBars;
    std::vector<float> levelDb, holdDb, holdTimer;
    std::vector<int> drawnLit, drawnHold;
    CachedLayer back;
};

} // namespace xlim::ui
