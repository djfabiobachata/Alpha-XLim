// Alpha XLim - editor.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "PluginProcessor.h"
#include "ui/Widgets.h"
#include "ui/XLimLookAndFeel.h"

class AlphaXLimEditor final : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    static constexpr int kBaseWidth = 1000;
    static constexpr int kBaseHeight = 600;

    explicit AlphaXLimEditor (AlphaXLimProcessor&);
    ~AlphaXLimEditor() override;

    void paint (juce::Graphics&) override {}
    void resized() override;

    /** for the developer snapshot / benchmark tool */
    void tickForTesting() { timerCallback(); }

private:
    /** Everything is laid out at 1000 x 600 inside this component, then scaled. */
    class Content final : public juce::Component
    {
    public:
        explicit Content (AlphaXLimProcessor&);
        void paint (juce::Graphics&) override;
        /** paints the part of the background that is behind a child (for opaque widgets) */
        void drawBackdrop (juce::Graphics&, juce::Rectangle<int> childBounds);

    private:
        void paintBackground (juce::Graphics&);
        void drawDialScale (juce::Graphics&, juce::Point<float> c, float radius, const char* paramId,
                            const std::vector<float>& values, bool negateLabels, float fontH);
        AlphaXLimProcessor& proc;
        juce::Image noise;
        xlim::ui::CachedLayer background;
    };

    void timerCallback() override;
    void layout();
    void showPresetMenu();
    void stepPreset (int delta);
    void refreshPresetName();
    void updateValueLcds();
    static juce::String formatDb (float db, int decimals = 1);

    AlphaXLimProcessor& proc;
    xlim::ui::XLimLookAndFeel lnf;
    Content content;

    // top bar
    xlim::ui::Lcd presetLcd { 20.0f, juce::Justification::centredLeft, {} };
    juce::TextButton prevBtn, nextBtn, bypassBtn;

    // maximizer
    xlim::ui::Knob thresholdKnob { xlim::ui::Knob::Style::big }, ceilingKnob { xlim::ui::Knob::Style::big };
    xlim::ui::Lcd thresholdLcd { 24.0f, juce::Justification::centred, "-88.8 dB" };
    xlim::ui::Lcd ceilingLcd { 24.0f, juce::Justification::centred, "-88.8 dB" };

    // attenuation
    xlim::ui::NeedleMeter needle;
    xlim::ui::Lcd attenLcd { 30.0f, juce::Justification::centred, "88.8" };
    xlim::ui::Lcd statusLcd { 14.0f, juce::Justification::centredLeft, {} };

    // history
    xlim::ui::Scope scope;

    // release / detection
    xlim::ui::Knob releaseKnob { xlim::ui::Knob::Style::small }, linkKnob { xlim::ui::Knob::Style::small };
    xlim::ui::Lcd releaseLcd { 19.0f, juce::Justification::centred, "8888 ms" };
    xlim::ui::Lcd linkLcd { 19.0f, juce::Justification::centred, "888 %" };
    juce::TextButton autoBtn { "AUTO" }, tpBtn { "TRUE PEAK" };

    // dither
    juce::TextButton ditherBtns[4], shapeBtns[3];

    // levels / loudness
    xlim::ui::LedMeters leds { 4 };
    xlim::ui::Lcd shortLcd { 20.0f, juce::Justification::centred, "-88.8" };
    xlim::ui::Lcd integLcd { 20.0f, juce::Justification::centred, "-88.8" };
    xlim::ui::Lcd tpLcd { 20.0f, juce::Justification::centred, "-88.8" };

    // parameter connections
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> ceilingAtt, releaseAtt, linkAtt;
    std::unique_ptr<ButtonAttachment> autoAtt, tpAtt, bypassAtt;
    std::unique_ptr<juce::ParameterAttachment> thresholdAtt, ditherAtt, shapingAtt;
    bool thresholdDragging = false;

    // meter state
    uint32_t historyRead = 0;
    int tick = 0;
    uint32_t frame = 0;
    float attenMax = 0.0f;
    int lastLatency = -1;
    double lastRate = 0.0;
    int lastProgram = -1;

    std::unique_ptr<juce::TooltipWindow> tooltips;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaXLimEditor)
};
