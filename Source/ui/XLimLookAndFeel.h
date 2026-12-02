// Alpha XLim - look & feel: vintage hardware, ivory chassis with burnt-orange panels.
#pragma once

#include "Theme.h"

namespace xlim::ui
{

/** Button component property "kind":
      "lamp"   - dark key with a round lamp and a label (toggle)
      "seg"    - segment of a selector (radio)
      "power"  - round bypass key
      "arrowL" / "arrowR" - preset step keys */
class XLimLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    XLimLookAndFeel();

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&,
                               bool highlighted, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool highlighted, bool down) override;

    juce::PopupMenu::Options getOptionsForComboBoxPopupMenu (juce::ComboBox&, juce::Label&) override;
    void drawPopupMenuBackground (juce::Graphics&, int width, int height) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>& area, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcutKeyText, const juce::Drawable* icon,
                            const juce::Colour* textColour) override;
    juce::Font getPopupMenuFont() override;

    void drawTooltip (juce::Graphics&, const juce::String& text, int width, int height) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override;

    // static drawing helpers (used inside cached layers)
    static void drawScrew (juce::Graphics&, juce::Point<float> centre, float radius, float angle);
    static void drawPanel (juce::Graphics&, juce::Rectangle<float> r, const juce::String& title);
    static void drawRecess (juce::Graphics&, juce::Rectangle<float> r, float corner);
    static void drawVent (juce::Graphics&, juce::Rectangle<float> r, int slots);
    static void drawText (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Font,
                          juce::Colour, juce::Justification = juce::Justification::centred);
    static void drawEngraved (juce::Graphics&, const juce::String&, juce::Rectangle<float>, juce::Font,
                              juce::Justification = juce::Justification::centred);
    static void drawLamp (juce::Graphics&, juce::Point<float> c, float r, bool on, juce::Colour colour);
};

} // namespace xlim::ui
