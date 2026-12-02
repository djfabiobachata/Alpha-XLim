// Alpha XLim - audio processor implementation.
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Parameters.h"
#include "Presets.h"

using namespace juce;

AlphaXLimProcessor::AlphaXLimProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", AudioChannelSet::stereo(), true)
                          .withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ALPHAXLIM", xlim::params::createLayout())
{
    using namespace xlim::params;
    pThreshold = apvts.getRawParameterValue (threshold);
    pCeiling = apvts.getRawParameterValue (ceiling);
    pRelease = apvts.getRawParameterValue (release);
    pArc = apvts.getRawParameterValue (autoRelease);
    pTruePeak = apvts.getRawParameterValue (truePeak);
    pLink = apvts.getRawParameterValue (stereoLink);
    pDither = apvts.getRawParameterValue (dither);
    pShaping = apvts.getRawParameterValue (shaping);
    pBypass = apvts.getRawParameterValue (bypass);
    bypassParam = apvts.getParameter (bypass);

    engine.setSettings (readSettings());
    engine.prepare (48000.0, 2);
}

bool AlphaXLimProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (in.isDisabled() || out.isDisabled() || in != out)
        return false;
    const int n = out.size();
    return n >= 1 && n <= xlim::MaximizerEngine::maxChannels;
}

xlim::Settings AlphaXLimProcessor::readSettings() const noexcept
{
    xlim::Settings s;
    s.thresholdDb = pThreshold->load();
    s.ceilingDb = pCeiling->load();
    s.releaseMs = pRelease->load();
    s.autoRelease = pArc->load() > 0.5f;
    s.truePeak = pTruePeak->load() > 0.5f;
    s.link = pLink->load() * 0.01f;
    s.ditherBits = xlim::params::ditherBits (roundToInt (pDither->load()));
    s.shaping = roundToInt (pShaping->load());
    s.bypass = pBypass->load() > 0.5f;
    return s;
}

void AlphaXLimProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentRate.store (sampleRate);
    const int channels = jmax (1, getTotalNumOutputChannels());
    engine.setSettings (readSettings());
    engine.prepare (sampleRate, channels);
    setLatencySamples (engine.getLatencySamples());
    doubleScratch.setSize (channels, jmax (1, samplesPerBlock));
}

double AlphaXLimProcessor::getTailLengthSeconds() const
{
    const double fs = currentRate.load();
    return fs > 0.0 ? (double) getLatencySamples() / fs : 0.0;
}

void AlphaXLimProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer&)
{
    ScopedNoDenormals noDenormals;
    const int inCh = getTotalNumInputChannels();
    const int outCh = getTotalNumOutputChannels();
    for (int c = inCh; c < outCh; ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    engine.setSettings (readSettings());
    engine.process (buffer.getArrayOfWritePointers(), jmin (outCh, buffer.getNumChannels()), buffer.getNumSamples());
}

void AlphaXLimProcessor::processBlock (AudioBuffer<double>& buffer, MidiBuffer& midi)
{
    // double precision hosts: process in float, in chunks that fit the scratch buffer
    const int nCh = jmin (buffer.getNumChannels(), getTotalNumOutputChannels());
    const int n = buffer.getNumSamples();
    if (nCh <= 0) return;
    if (doubleScratch.getNumChannels() < nCh || doubleScratch.getNumSamples() < 1)
        return; // not prepared (should never happen)

    const int chunk = doubleScratch.getNumSamples();
    for (int pos = 0; pos < n; pos += chunk)
    {
        const int len = jmin (chunk, n - pos);
        AudioBuffer<float> view (doubleScratch.getArrayOfWritePointers(), nCh, len);
        for (int c = 0; c < nCh; ++c)
        {
            const double* src = buffer.getReadPointer (c, pos);
            float* dst = view.getWritePointer (c);
            for (int i = 0; i < len; ++i) dst[i] = (float) src[i];
        }
        processBlock (view, midi);
        for (int c = 0; c < nCh; ++c)
        {
            const float* src = view.getReadPointer (c);
            double* dst = buffer.getWritePointer (c, pos);
            for (int i = 0; i < len; ++i) dst[i] = (double) src[i];
        }
    }
}

//==============================================================================
int AlphaXLimProcessor::getNumPrograms() { return xlim::numPresets; }

const String AlphaXLimProcessor::getProgramName (int index)
{
    return isPositiveAndBelow (index, xlim::numPresets) ? String (xlim::presets[index].name) : String();
}

void AlphaXLimProcessor::setCurrentProgram (int index)
{
    if (! isPositiveAndBelow (index, xlim::numPresets))
        return;
    currentProgram = index;
    const auto& p = xlim::presets[index];
    using namespace xlim::params;
    auto set = [this] (const char* id, float plain) {
        if (auto* prm = apvts.getParameter (id))
            prm->setValueNotifyingHost (prm->convertTo0to1 (plain));
    };
    set (threshold, p.threshold);
    set (ceiling, p.ceiling);
    set (release, p.release);
    set (autoRelease, p.autoRelease ? 1.0f : 0.0f);
    set (truePeak, p.truePeak ? 1.0f : 0.0f);
    set (stereoLink, p.link);
    set (dither, (float) p.dither);
    set (shaping, (float) p.shaping);
}

//==============================================================================
void AlphaXLimProcessor::getStateInformation (MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("uiScale", (double) uiScale.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, dest);
}

void AlphaXLimProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto state = ValueTree::fromXml (*xml);
            currentProgram = jlimit (0, xlim::numPresets - 1, (int) state.getProperty ("program", 0));
            uiScale.store (jlimit (0.6f, 2.0f, (float) (double) state.getProperty ("uiScale", 1.0)));
            apvts.replaceState (state);
        }
}

AudioProcessorEditor* AlphaXLimProcessor::createEditor()
{
    return new AlphaXLimEditor (*this);
}

AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AlphaXLimProcessor();
}
