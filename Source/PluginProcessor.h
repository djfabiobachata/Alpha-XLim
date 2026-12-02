// Alpha XLim - audio processor.
#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "dsp/MaximizerEngine.h"

class AlphaXLimProcessor final : public juce::AudioProcessor
{
public:
    AlphaXLimProcessor();
    ~AlphaXLimProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    juce::AudioProcessorValueTreeState apvts;
    xlim::MaximizerEngine& getEngine() noexcept { return engine; }
    double getCurrentSampleRate() const noexcept { return currentRate.load(); }

    /** Editor scale (saved with the session). */
    std::atomic<float> uiScale { 1.0f };

private:
    xlim::Settings readSettings() const noexcept;

    xlim::MaximizerEngine engine;
    juce::AudioBuffer<float> doubleScratch;
    juce::AudioProcessorParameter* bypassParam = nullptr;
    std::atomic<double> currentRate { 48000.0 };
    int currentProgram = 0;

    std::atomic<float>* pThreshold = nullptr;
    std::atomic<float>* pCeiling = nullptr;
    std::atomic<float>* pRelease = nullptr;
    std::atomic<float>* pArc = nullptr;
    std::atomic<float>* pTruePeak = nullptr;
    std::atomic<float>* pLink = nullptr;
    std::atomic<float>* pDither = nullptr;
    std::atomic<float>* pShaping = nullptr;
    std::atomic<float>* pBypass = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AlphaXLimProcessor)
};
