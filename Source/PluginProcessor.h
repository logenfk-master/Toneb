#pragma once

#include <JuceHeader.h>
#include <array>
#include <vector>

struct TonebenchPreset
{
    const char* name;
    const char* genre;
    float subCut;
    float lowGain;
    float lowMidGain;
    float presenceGain;
    float airGain;
    float warmth;
    float compThreshold;
    float compRatio;
    float compRelease;
    float stereoWidth;
    float driveGain;
    float ceiling;
};

class TonebenchAudioProcessor : public juce::AudioProcessor
{
public:
    TonebenchAudioProcessor();
    ~TonebenchAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgramIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    const std::vector<TonebenchPreset>& getPresetList() const { return presets; }

private:
    void updateFilters (float subCut, float lowGain, float lowMidGain, float presenceGain, float airGain);

    using IIRFilter = juce::dsp::IIR::Filter<float>;
    using StereoFilter = juce::dsp::ProcessorDuplicator<IIRFilter, juce::dsp::IIR::Coefficients<float>>;

    StereoFilter subFilter;
    StereoFilter lowShelf;
    StereoFilter lowMidBell;
    StereoFilter presenceBell;
    StereoFilter airShelf;

    juce::dsp::Compressor<float> busCompressor;
    juce::dsp::Limiter<float> peakLimiter;

    double currentSampleRate = 48000.0;
    int currentProgramIndex = 0;

    float lastSubCut = -1.0f;
    float lastLowGain = -999.0f;
    float lastLowMidGain = -999.0f;
    float lastPresenceGain = -999.0f;
    float lastAirGain = -999.0f;

    std::vector<TonebenchPreset> presets;

    std::atomic<float>* pSubCut = nullptr;
    std::atomic<float>* pLowGain = nullptr;
    std::atomic<float>* pLowMidGain = nullptr;
    std::atomic<float>* pPresenceGain = nullptr;
    std::atomic<float>* pAirGain = nullptr;
    std::atomic<float>* pWarmth = nullptr;
    std::atomic<float>* pCompThreshold = nullptr;
    std::atomic<float>* pCompRatio = nullptr;
    std::atomic<float>* pCompRelease = nullptr;
    std::atomic<float>* pStereoWidth = nullptr;
    std::atomic<float>* pDriveGain = nullptr;
    std::atomic<float>* pCeiling = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TonebenchAudioProcessor)
};
