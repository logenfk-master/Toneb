#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

TonebenchAudioProcessor::TonebenchAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Parameters", createParameterLayout())
{
    presets = {
        { "Active: Pop Radio", "Custom", 34f, 1.5f, -1.5f, 2f, 2.5f, 18f, -15f, 2.6f, 140f, 120f, 3.5f, -0.5f },
        { "Flat Reference", "Flat", 24f, 0f, 0f, 0f, 0f, 0f, -6f, 1.4f, 160f, 100f, 0f, -0.3f },
        { "Pop Radio", "Pop", 34f, 1.5f, -1.5f, 2f, 2.5f, 18f, -15f, 2.6f, 140f, 120f, 3.5f, -0.5f },
        { "Hip-Hop & Trap", "Hip-Hop", 26f, 3.5f, -2f, 1.5f, 2f, 26f, -16.5f, 3.2f, 110f, 115f, 4.5f, -0.3f },
        { "Electronic Club", "EDM", 32f, 2.5f, -2.5f, 2f, 3f, 22f, -18f, 3.8f, 90f, 135f, 5.5f, -0.2f },
        { "Rock & Indie", "Rock", 38f, 1f, 1f, 2.5f, 1f, 38f, -16f, 3f, 160f, 110f, 3f, -0.6f },
        { "Acoustic & Folk", "Acoustic", 44f, -0.5f, -0.5f, 1f, 2f, 12f, -11f, 1.8f, 240f, 105f, 1.5f, -1f },
        { "Jazz & Classical", "Jazz", 28f, 0.5f, 0.5f, 0.5f, 1.5f, 8f, -9.5f, 1.4f, 320f, 115f, 0.5f, -1.2f },
        { "Lo-Fi & Chill", "Lo-Fi", 48f, 2f, 2.5f, -1.5f, -4f, 62f, -17.5f, 3.4f, 260f, 90f, 2f, -1f }
    };

    pSubCut        = apvts.getRawParameterValue ("subCut");
    pLowGain       = apvts.getRawParameterValue ("lowGain");
    pLowMidGain    = apvts.getRawParameterValue ("lowMidGain");
    pPresenceGain  = apvts.getRawParameterValue ("presenceGain");
    pAirGain       = apvts.getRawParameterValue ("airGain");
    pWarmth        = apvts.getRawParameterValue ("warmth");
    pCompThreshold = apvts.getRawParameterValue ("compThreshold");
    pCompRatio     = apvts.getRawParameterValue ("compRatio");
    pCompRelease   = apvts.getRawParameterValue ("compRelease");
    pStereoWidth   = apvts.getRawParameterValue ("stereoWidth");
    pDriveGain     = apvts.getRawParameterValue ("driveGain");
    pCeiling       = apvts.getRawParameterValue ("ceiling");
}

juce::AudioProcessorValueTreeState::ParameterLayout TonebenchAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "subCut", "Sub Cut",
        juce::NormalisableRange<float> (20f, 120f, 2f),
        34f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "lowGain", "Low Shelf",
        juce::NormalisableRange<float> (-9f, 9f, 0.5f),
        1.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "lowMidGain", "Low-Mid Body",
        juce::NormalisableRange<float> (-9f, 9f, 0.5f),
        -1.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "presenceGain", "Presence",
        juce::NormalisableRange<float> (-9f, 9f, 0.5f),
        2f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "airGain", "Air Shelf",
        juce::NormalisableRange<float> (-9f, 9f, 0.5f),
        2.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "warmth", "Tape Warmth",
        juce::NormalisableRange<float> (0f, 100f, 2f),
        18f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "compThreshold", "Threshold",
        juce::NormalisableRange<float> (-32f, 0f, 0.5f),
        -15f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "compRatio", "Ratio",
        juce::NormalisableRange<float> (1.2f, 8f, 0.2f),
        2.6f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "compRelease", "Release",
        juce::NormalisableRange<float> (40f, 600f, 10f),
        140f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "stereoWidth", "Stereo Width",
        juce::NormalisableRange<float> (0f, 200f, 5f),
        120f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "driveGain", "Output Drive",
        juce::NormalisableRange<float> (-6f, 12f, 0.5f),
        3.5f));

    params.push_back (std::make_unique<juce::AudioParameterFloat> (
        "ceiling", "Ceiling",
        juce::NormalisableRange<float> (-6f, 0f, 0.1f),
        -0.5f));

    return { params.begin(), params.end() };
}

void TonebenchAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32> (samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32> (juce::jmax (1, getTotalNumOutputChannels()));

    subFilter.prepare (spec);
    lowShelf.prepare (spec);
    lowMidBell.prepare (spec);
    presenceBell.prepare (spec);
    airShelf.prepare (spec);
    busCompressor.prepare (spec);
    peakLimiter.prepare (spec);

    busCompressor.setAttack (18.0f);

    lastSubCut = -1.0f;
    updateFilters (*pSubCut, *pLowGain, *pLowMidGain, *pPresenceGain, *pAirGain);
}

void TonebenchAudioProcessor::releaseResources()
{
    subFilter.reset();
    lowShelf.reset();
    lowMidBell.reset();
    presenceBell.reset();
    airShelf.reset();
    busCompressor.reset();
    peakLimiter.reset();
}

bool TonebenchAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == outSet;
}

void TonebenchAudioProcessor::updateFilters (float subCut, float lowGain, float lowMidGain, float presenceGain, float airGain)
{
    const double sr = currentSampleRate;

    if (std::abs (subCut - lastSubCut) > 0.05f)
    {
        *subFilter.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, subCut, 0.707f);
        lastSubCut = subCut;
    }
    if (std::abs (lowGain - lastLowGain) > 0.02f)
    {
        *lowShelf.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (sr, 85.0f, 0.707f, juce::Decibels::decibelsToGain (lowGain));
        lastLowGain = lowGain;
    }
    if (std::abs (lowMidGain - lastLowMidGain) > 0.02f)
    {
        *lowMidBell.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 320.0f, 0.9f, juce::Decibels::decibelsToGain (lowMidGain));
        lastLowMidGain = lowMidGain;
    }
    if (std::abs (presenceGain - lastPresenceGain) > 0.02f)
    {
        *presenceBell.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (sr, 2800.0f, 0.95f, juce::Decibels::decibelsToGain (presenceGain));
        lastPresenceGain = presenceGain;
    }
    if (std::abs (airGain - lastAirGain) > 0.02f)
    {
        *airShelf.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (sr, 11500.0f, 0.707f, juce::Decibels::decibelsToGain (airGain));
        lastAirGain = airGain;
    }
}

void TonebenchAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    // 1. Update 5-band mastering EQ filters
    updateFilters (*pSubCut, *pLowGain, *pLowMidGain, *pPresenceGain, *pAirGain);

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> context (block);

    subFilter.process (context);
    lowShelf.process (context);
    lowMidBell.process (context);
    presenceBell.process (context);
    airShelf.process (context);

    // 2. Tape warmth saturation (soft tanh with subtle even-harmonic bias)
    const float warm01 = juce::jlimit (0.0f, 1.0f, (*pWarmth) / 100.0f);
    if (warm01 > 0.001f)
    {
        const float drive = 1.0f + warm01 * 4.2f;
        const float norm = juce::jmax (0.2f, std::tanh (drive));
        const float bias = warm01 * 0.08f;
        const float wet = warm01 * 0.72f;
        const float dry = 1.0f - wet;
        const float postComp = 1.0f - warm01 * 0.08f;
        const float biasOffset = std::tanh (drive * bias);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* samples = buffer.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float x = juce::jlimit (-1.0f, 1.0f, samples[i]);
                const float shifted = x + bias * (1.0f - x * x);
                const float sat = (std::tanh (drive * shifted) - biasOffset) / norm;
                samples[i] = (x * dry + sat * wet) * postComp;
            }
        }
    }

    // 3. Bus glue compressor
    busCompressor.setThreshold (*pCompThreshold);
    busCompressor.setRatio (*pCompRatio);
    busCompressor.setRelease (*pCompRelease);
    busCompressor.process (context);

    // 4. Mid/Side stereo width matrix (exact unity at 100%)
    const float w = (*pStereoWidth) / 100.0f;
    if (numChannels >= 2 && std::abs (w - 1.0f) > 0.001f)
    {
        const float same = 0.5f * (1.0f + w);
        const float cross = 0.5f * (1.0f - w);
        float* left = buffer.getWritePointer (0);
        float* right = buffer.getWritePointer (1);

        for (int i = 0; i < numSamples; ++i)
        {
            const float l = left[i];
            const float r = right[i];
            left[i] = same * l + cross * r;
            right[i] = cross * l + same * r;
        }
    }

    // 5. Output drive & peak ceiling limiter
    const float driveLinear = juce::Decibels::decibelsToGain (*pDriveGain);
    buffer.applyGain (driveLinear);

    const float ceilDb = *pCeiling;
    peakLimiter.setThreshold (ceilDb);
    peakLimiter.setRelease (65.0f);
    peakLimiter.process (context);

    // Hard safety guard strictly pinned to chosen ceiling
    const float ceilLinear = juce::Decibels::decibelsToGain (ceilDb);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        float* samples = buffer.getWritePointer (ch);
        for (int i = 0; i < numSamples; ++i)
            samples[i] = juce::jlimit (-ceilLinear, ceilLinear, samples[i]);
    }
}

int TonebenchAudioProcessor::getNumPrograms()
{
    return static_cast<int> (presets.size());
}

void TonebenchAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= static_cast<int> (presets.size()))
        return;

    currentProgramIndex = index;
    const auto& p = presets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* id, float val)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (val));
    };

    setParam ("subCut",        p.subCut);
    setParam ("lowGain",       p.lowGain);
    setParam ("lowMidGain",    p.lowMidGain);
    setParam ("presenceGain",  p.presenceGain);
    setParam ("airGain",       p.airGain);
    setParam ("warmth",        p.warmth);
    setParam ("compThreshold", p.compThreshold);
    setParam ("compRatio",     p.compRatio);
    setParam ("compRelease",   p.compRelease);
    setParam ("stereoWidth",   p.stereoWidth);
    setParam ("driveGain",     p.driveGain);
    setParam ("ceiling",       p.ceiling);
}

const juce::String TonebenchAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (presets.size()))
        return presets[static_cast<size_t> (index)].name;
    return {};
}

void TonebenchAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TonebenchAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xmlState = getXmlFromBinary (data, sizeInBytes))
        if (xmlState->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessorEditor* TonebenchAudioProcessor::createEditor()
{
    return new TonebenchAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TonebenchAudioProcessor();
}
