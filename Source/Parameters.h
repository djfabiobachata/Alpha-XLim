// Alpha XLim - parameter ids and layout.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

namespace xlim::params
{
inline constexpr const char* threshold = "threshold";
inline constexpr const char* ceiling = "ceiling";
inline constexpr const char* release = "release";
inline constexpr const char* autoRelease = "autorelease";
inline constexpr const char* truePeak = "truepeak";
inline constexpr const char* stereoLink = "link";
inline constexpr const char* dither = "dither";
inline constexpr const char* shaping = "shaping";
inline constexpr const char* bypass = "bypass";

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto dbText = [] (float v, int) { return String (v, 1) + " dB"; };
    auto dbValue = [] (const String& t) { return t.retainCharacters ("-0123456789.").getFloatValue(); };

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { threshold, 1 }, "Threshold", NormalisableRange<float> (-30.0f, 0.0f, 0.1f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText).withValueFromStringFunction (dbValue)));

    NormalisableRange<float> ceilRange (-30.0f, 0.0f, 0.1f);
    ceilRange.setSkewForCentre (-6.0f);   // fine resolution close to 0 dB
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ceiling, 1 }, "Out Ceiling", ceilRange, -1.0f,
        AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction (dbText).withValueFromStringFunction (dbValue)));

    NormalisableRange<float> relRange (1.0f, 1000.0f, 0.1f);
    relRange.setSkewForCentre (60.0f);
    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { release, 1 }, "Release", relRange, 60.0f,
        AudioParameterFloatAttributes().withLabel ("ms")
            .withStringFromValueFunction ([] (float v, int) { return v < 10.0f ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; })
            .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("0123456789.").getFloatValue(); })));

    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { autoRelease, 1 }, "Auto Release", true));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { truePeak, 1 }, "True Peak", true));

    p.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { stereoLink, 1 }, "Stereo Link", NormalisableRange<float> (0.0f, 100.0f, 1.0f), 100.0f,
        AudioParameterFloatAttributes().withLabel ("%")
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; })
            .withValueFromStringFunction ([] (const String& t) { return t.retainCharacters ("0123456789.").getFloatValue(); })));

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { dither, 1 }, "Dither",
                                                         StringArray { "Off", "24 bit", "20 bit", "16 bit" }, 0));
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { shaping, 1 }, "Noise Shaping",
                                                         StringArray { "Moderate", "Normal", "Ultra" }, 1));
    p.push_back (std::make_unique<AudioParameterBool> (ParameterID { bypass, 1 }, "Bypass", false));

    return { p.begin(), p.end() };
}

/** Dither choice index -> bit depth (0 = off). */
inline int ditherBits (int index) noexcept
{
    static const int bits[] = { 0, 24, 20, 16 };
    return bits[juce::jlimit (0, 3, index)];
}
} // namespace xlim::params
