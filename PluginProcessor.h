#pragma once

#include <JuceHeader.h>
#include "DSP/ProportionalQEQ.h"
#include "DSP/Api2520Stage.h"
#include "DSP/MonoMaker.h"
#include "Presets.h"
#include <atomic>

class APIBassEQAudioProcessor : public juce::AudioProcessor
{
public:
    APIBassEQAudioProcessor();
    ~APIBassEQAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    /** Thread-safe snapshot for the UI response curve component. */
    api55b::EQBandSettings getCurrentEQSettings() const noexcept;
    double getCurrentSampleRate() const noexcept { return currentSampleRate.load(); }

    /** Thread-safe metering values (0..1 linear / peak). */
    float getInputPeak() const noexcept      { return inputPeak.load(); }
    float getOutputPeak() const noexcept     { return outputPeak.load(); }
    float getSaturationLevel() const noexcept { return saturationLevel.load(); }
    bool  isClipped() const noexcept         { return clipFlag.load(); }
    void  clearClipFlag() noexcept           { clipFlag.store (false); }

    void applyPreset (int index);

    // Parameter ID constants
    static constexpr const char* ID_EQ_IN       = "eqIn";
    static constexpr const char* ID_PHASE_INV   = "phaseInv";
    static constexpr const char* ID_PROP_Q      = "propQ";
    static constexpr const char* ID_STEPPED     = "stepped";
    static constexpr const char* ID_OPAMP_2520  = "opamp2520";

    static constexpr const char* ID_HPF_FREQ    = "hpfFreq";

    static constexpr const char* ID_SUB_FREQ    = "subFreq";
    static constexpr const char* ID_SUB_GAIN    = "subGain";
    static constexpr const char* ID_SUB_SHELF   = "subShelf";

    static constexpr const char* ID_LOMID_FREQ  = "loMidFreq";
    static constexpr const char* ID_LOMID_GAIN  = "loMidGain";

    static constexpr const char* ID_MID_FREQ    = "midFreq";
    static constexpr const char* ID_MID_GAIN    = "midGain";

    static constexpr const char* ID_HI_FREQ     = "hiFreq";
    static constexpr const char* ID_HI_GAIN     = "hiGain";
    static constexpr const char* ID_HI_SHELF    = "hiShelf";

    static constexpr const char* ID_DRIVE       = "drive";
    static constexpr const char* ID_MONO_MAKER  = "monoMaker";
    static constexpr const char* ID_OUTPUT_GAIN = "outputGain";

private:
    juce::AudioProcessorValueTreeState apvts;

    api55b::ProportionalQEQ eq;
    api55b::Api2520Stage    api2520;
    api55b::MonoMaker       monoMaker;

    // Parameter pointers for zero-allocation audio-thread reads
    std::atomic<float>* pEqIn      = nullptr;
    std::atomic<float>* pPhaseInv  = nullptr;
    std::atomic<float>* pPropQ     = nullptr;
    std::atomic<float>* pStepped   = nullptr;
    std::atomic<float>* pOpamp2520 = nullptr;

    std::atomic<float>* pHpfFreq   = nullptr;

    std::atomic<float>* pSubFreq   = nullptr;
    std::atomic<float>* pSubGain   = nullptr;
    std::atomic<float>* pSubShelf  = nullptr;

    std::atomic<float>* pLoMidFreq = nullptr;
    std::atomic<float>* pLoMidGain = nullptr;

    std::atomic<float>* pMidFreq   = nullptr;
    std::atomic<float>* pMidGain   = nullptr;

    std::atomic<float>* pHiFreq    = nullptr;
    std::atomic<float>* pHiGain    = nullptr;
    std::atomic<float>* pHiShelf   = nullptr;

    std::atomic<float>* pDrive     = nullptr;
    std::atomic<float>* pMonoMaker = nullptr;
    std::atomic<float>* pOutGain   = nullptr;

    juce::SmoothedValue<float> subGainSmooth, loMidGainSmooth, midGainSmooth, hiGainSmooth;
    juce::SmoothedValue<float> outputGainSmooth;

    std::atomic<double> currentSampleRate { 44100.0 };
    std::atomic<float>  inputPeak         { 0.0f };
    std::atomic<float>  outputPeak        { 0.0f };
    std::atomic<float>  saturationLevel   { 0.0f };
    std::atomic<bool>   clipFlag          { false };

    int currentProgram = 0;

    static float quantizeIfStepped (float gainDb, bool stepped) noexcept
    {
        return stepped ? (std::round (gainDb / 2.0f) * 2.0f) : gainDb;
    }

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (APIBassEQAudioProcessor)
};
