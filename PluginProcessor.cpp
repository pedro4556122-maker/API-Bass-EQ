#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    juce::StringArray makeFreqLabels (const std::array<float, 7>& freqs, bool allowOff = false)
    {
        juce::StringArray arr;
        for (size_t i = 0; i < freqs.size(); ++i)
        {
            const float f = freqs[i];
            if (allowOff && i == 0 && f <= 0.0f)
                arr.add ("OFF");
            else if (f >= 1000.0f)
                arr.add (juce::String (f / 1000.0f, (std::fmod (f, 1000.0f) > 1.0f ? 1 : 0)) + "k");
            else
                arr.add (juce::String (static_cast<int> (f)));
        }
        return arr;
    }

    template <size_t N>
    float lookupFreq (const std::array<float, N>& table, float rawIndex) noexcept
    {
        const int idx = juce::jlimit (0, static_cast<int> (N) - 1, static_cast<int> (std::lround (rawIndex)));
        return table[static_cast<size_t> (idx)];
    }
}

APIBassEQAudioProcessor::APIBassEQAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pEqIn      = apvts.getRawParameterValue (ID_EQ_IN);
    pPhaseInv  = apvts.getRawParameterValue (ID_PHASE_INV);
    pPropQ     = apvts.getRawParameterValue (ID_PROP_Q);
    pStepped   = apvts.getRawParameterValue (ID_STEPPED);
    pOpamp2520 = apvts.getRawParameterValue (ID_OPAMP_2520);

    pHpfFreq   = apvts.getRawParameterValue (ID_HPF_FREQ);

    pSubFreq   = apvts.getRawParameterValue (ID_SUB_FREQ);
    pSubGain   = apvts.getRawParameterValue (ID_SUB_GAIN);
    pSubShelf  = apvts.getRawParameterValue (ID_SUB_SHELF);

    pLoMidFreq = apvts.getRawParameterValue (ID_LOMID_FREQ);
    pLoMidGain = apvts.getRawParameterValue (ID_LOMID_GAIN);

    pMidFreq   = apvts.getRawParameterValue (ID_MID_FREQ);
    pMidGain   = apvts.getRawParameterValue (ID_MID_GAIN);

    pHiFreq    = apvts.getRawParameterValue (ID_HI_FREQ);
    pHiGain    = apvts.getRawParameterValue (ID_HI_GAIN);
    pHiShelf   = apvts.getRawParameterValue (ID_HI_SHELF);

    pDrive     = apvts.getRawParameterValue (ID_DRIVE);
    pMonoMaker = apvts.getRawParameterValue (ID_MONO_MAKER);
    pOutGain   = apvts.getRawParameterValue (ID_OUTPUT_GAIN);
}

APIBassEQAudioProcessor::~APIBassEQAudioProcessor() = default;

juce::AudioProcessorValueTreeState::ParameterLayout APIBassEQAudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    auto gainRange = NormalisableRange<float> (-12.0f, 12.0f, 0.1f);
    auto dbAttrs = AudioParameterFloatAttributes().withLabel ("dB");

    params.push_back (std::make_unique<AudioParameterBool>  (ParameterID { ID_EQ_IN, 1 },      "EQ In",           true));
    params.push_back (std::make_unique<AudioParameterBool>  (ParameterID { ID_PHASE_INV, 1 },  "Phase Invert",    false));
    params.push_back (std::make_unique<AudioParameterBool>  (ParameterID { ID_PROP_Q, 1 },     "Proportional Q",  true));
    params.push_back (std::make_unique<AudioParameterBool>  (ParameterID { ID_STEPPED, 1 },    "2 dB Stepped",    true));
    params.push_back (std::make_unique<AudioParameterBool>  (ParameterID { ID_OPAMP_2520, 1 }, "2520 Stage",      true));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ID_HPF_FREQ, 1 }, "HPF Freq", makeFreqLabels (api55b::FreqTables::hpf, true), 0));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ID_SUB_FREQ, 1 }, "Sub Freq", makeFreqLabels (api55b::FreqTables::sub), 3)); // 60 Hz
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_SUB_GAIN, 1 }, "Sub Gain", gainRange, 0.0f, dbAttrs));
    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ID_SUB_SHELF, 1 }, "Sub Shelf", false));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ID_LOMID_FREQ, 1 }, "Lo-Mid Freq", makeFreqLabels (api55b::FreqTables::loMid), 2)); // 200 Hz
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_LOMID_GAIN, 1 }, "Lo-Mid Gain", gainRange, 0.0f, dbAttrs));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ID_MID_FREQ, 1 }, "Mid Freq", makeFreqLabels (api55b::FreqTables::mid), 2)); // 800 Hz
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_MID_GAIN, 1 }, "Mid Gain", gainRange, 0.0f, dbAttrs));

    params.push_back (std::make_unique<AudioParameterChoice> (
        ParameterID { ID_HI_FREQ, 1 }, "Hi Freq", makeFreqLabels (api55b::FreqTables::hi), 2)); // 3.2 kHz
    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_HI_GAIN, 1 }, "Hi Gain", gainRange, 0.0f, dbAttrs));
    params.push_back (std::make_unique<AudioParameterBool> (
        ParameterID { ID_HI_SHELF, 1 }, "Hi Shelf", false));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_DRIVE, 1 }, "2520 Drive",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f,
        AudioParameterFloatAttributes().withLabel ("%")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_MONO_MAKER, 1 }, "Mono Maker",
        NormalisableRange<float> (0.0f, 200.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<AudioParameterFloat> (
        ParameterID { ID_OUTPUT_GAIN, 1 }, "Output Gain",
        NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, dbAttrs));

    return { params.begin(), params.end() };
}

const juce::String APIBassEQAudioProcessor::getName() const
{
    return JucePlugin_Name;
}

bool APIBassEQAudioProcessor::acceptsMidi() const   { return false; }
bool APIBassEQAudioProcessor::producesMidi() const  { return false; }
bool APIBassEQAudioProcessor::isMidiEffect() const  { return false; }
double APIBassEQAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int APIBassEQAudioProcessor::getNumPrograms()
{
    return static_cast<int> (api55b::kFactoryPresets.size());
}

int APIBassEQAudioProcessor::getCurrentProgram()
{
    return currentProgram;
}

void APIBassEQAudioProcessor::setCurrentProgram (int index)
{
    applyPreset (index);
}

const juce::String APIBassEQAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < static_cast<int> (api55b::kFactoryPresets.size()))
        return api55b::kFactoryPresets[static_cast<size_t> (index)].name;
    return {};
}

void APIBassEQAudioProcessor::changeProgramName (int, const juce::String&) {}

void APIBassEQAudioProcessor::applyPreset (int index)
{
    if (index < 0 || index >= static_cast<int> (api55b::kFactoryPresets.size()))
        return;

    currentProgram = index;
    const auto& p = api55b::kFactoryPresets[static_cast<size_t> (index)];

    auto setParam = [this] (const char* id, float plainValue)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (plainValue));
    };

    setParam (ID_HPF_FREQ,    static_cast<float> (p.hpfIdx));
    setParam (ID_SUB_FREQ,    static_cast<float> (p.subFreqIdx));
    setParam (ID_SUB_GAIN,    p.subGainDb);
    setParam (ID_SUB_SHELF,   p.subShelf ? 1.0f : 0.0f);
    setParam (ID_LOMID_FREQ,  static_cast<float> (p.loMidFreqIdx));
    setParam (ID_LOMID_GAIN,  p.loMidGainDb);
    setParam (ID_MID_FREQ,    static_cast<float> (p.midFreqIdx));
    setParam (ID_MID_GAIN,    p.midGainDb);
    setParam (ID_HI_FREQ,     static_cast<float> (p.hiFreqIdx));
    setParam (ID_HI_GAIN,     p.hiGainDb);
    setParam (ID_HI_SHELF,    p.hiShelf ? 1.0f : 0.0f);
    setParam (ID_DRIVE,       p.drivePct);
    setParam (ID_MONO_MAKER,  p.monoMakerHz);
    setParam (ID_OUTPUT_GAIN, p.outputDb);
    setParam (ID_PROP_Q,      p.propQ ? 1.0f : 0.0f);
    setParam (ID_EQ_IN,       1.0f);
}

void APIBassEQAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate.store (sampleRate);
    const int numCh = juce::jmax (1, getTotalNumInputChannels());

    eq.prepare (sampleRate, numCh);
    api2520.prepare (sampleRate, samplesPerBlock, numCh);
    monoMaker.prepare (sampleRate);

    constexpr double smoothSec = 0.02;
    subGainSmooth.reset (sampleRate, smoothSec);
    loMidGainSmooth.reset (sampleRate, smoothSec);
    midGainSmooth.reset (sampleRate, smoothSec);
    hiGainSmooth.reset (sampleRate, smoothSec);
    outputGainSmooth.reset (sampleRate, smoothSec);

    const bool stepped = pStepped->load() > 0.5f;
    subGainSmooth.setCurrentAndTargetValue (quantizeIfStepped (pSubGain->load(), stepped));
    loMidGainSmooth.setCurrentAndTargetValue (quantizeIfStepped (pLoMidGain->load(), stepped));
    midGainSmooth.setCurrentAndTargetValue (quantizeIfStepped (pMidGain->load(), stepped));
    hiGainSmooth.setCurrentAndTargetValue (quantizeIfStepped (pHiGain->load(), stepped));
    outputGainSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutGain->load()));

    eq.updateCoefficients (getCurrentEQSettings());
    setLatencySamples (0);
}

void APIBassEQAudioProcessor::releaseResources()
{
    eq.reset();
    api2520.reset();
    monoMaker.reset();
}

bool APIBassEQAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

api55b::EQBandSettings APIBassEQAudioProcessor::getCurrentEQSettings() const noexcept
{
    api55b::EQBandSettings s;
    const bool stepped = pStepped->load() > 0.5f;

    s.hpfFreqHz    = lookupFreq (api55b::FreqTables::hpf,   pHpfFreq->load());
    s.subFreqHz    = lookupFreq (api55b::FreqTables::sub,   pSubFreq->load());
    s.subGainDb    = quantizeIfStepped (pSubGain->load(), stepped);
    s.subShelf     = pSubShelf->load() > 0.5f;

    s.loMidFreqHz  = lookupFreq (api55b::FreqTables::loMid, pLoMidFreq->load());
    s.loMidGainDb  = quantizeIfStepped (pLoMidGain->load(), stepped);

    s.midFreqHz    = lookupFreq (api55b::FreqTables::mid,   pMidFreq->load());
    s.midGainDb    = quantizeIfStepped (pMidGain->load(), stepped);

    s.hiFreqHz     = lookupFreq (api55b::FreqTables::hi,    pHiFreq->load());
    s.hiGainDb     = quantizeIfStepped (pHiGain->load(), stepped);
    s.hiShelf      = pHiShelf->load() > 0.5f;

    s.propQEnabled = pPropQ->load() > 0.5f;
    return s;
}

void APIBassEQAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn  = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    const int numSamples = buffer.getNumSamples();

    for (int i = totalIn; i < totalOut; ++i)
        buffer.clear (i, 0, numSamples);

    if (numSamples <= 0)
        return;

    // Input peak meter
    float inPk = 0.0f;
    for (int ch = 0; ch < totalIn; ++ch)
        inPk = juce::jmax (inPk, buffer.getMagnitude (ch, 0, numSamples));
    inputPeak.store (juce::jmax (inPk, inputPeak.load() * 0.85f));

    // Hard EQ bypass
    const bool eqIn = pEqIn->load() > 0.5f;
    if (!eqIn)
    {
        outputPeak.store (inputPeak.load());
        saturationLevel.store (saturationLevel.load() * 0.8f);
        return;
    }

    const bool stepped   = pStepped->load() > 0.5f;
    const bool phaseInv  = pPhaseInv->load() > 0.5f;
    const bool opampOn   = pOpamp2520->load() > 0.5f;
    const float drive01  = pDrive->load() * 0.01f;
    const float monoHz   = pMonoMaker->load();
    const float outLin   = juce::Decibels::decibelsToGain (pOutGain->load());

    // Smooth gain changes (20 ms ramp)
    subGainSmooth.setTargetValue   (quantizeIfStepped (pSubGain->load(), stepped));
    loMidGainSmooth.setTargetValue (quantizeIfStepped (pLoMidGain->load(), stepped));
    midGainSmooth.setTargetValue   (quantizeIfStepped (pMidGain->load(), stepped));
    hiGainSmooth.setTargetValue    (quantizeIfStepped (pHiGain->load(), stepped));
    outputGainSmooth.setTargetValue (outLin);

    api55b::EQBandSettings s = getCurrentEQSettings();
    s.subGainDb   = subGainSmooth.skip (numSamples);
    s.loMidGainDb = loMidGainSmooth.skip (numSamples);
    s.midGainDb   = midGainSmooth.skip (numSamples);
    s.hiGainDb    = hiGainSmooth.skip (numSamples);

    eq.updateCoefficients (s);

    // 1. Optional phase invert + Proportional-Q EQ bank
    for (int ch = 0; ch < totalIn; ++ch)
    {
        float* data = buffer.getWritePointer (ch);
        if (phaseInv)
        {
            for (int i = 0; i < numSamples; ++i)
                data[i] = eq.processSample (ch, -data[i]);
        }
        else
        {
            for (int i = 0; i < numSamples; ++i)
                data[i] = eq.processSample (ch, data[i]);
        }
    }

    // 2. API 2520 Discrete Op-Amp + Output Transformer Stage (2x Oversampled)
    api2520.setDriveNormalized (drive01);
    api2520.process (buffer, opampOn);
    saturationLevel.store (api2520.getSaturationMeter());

    // 3. Stereo Low-End Mono Maker (if stereo)
    if (totalIn >= 2 && monoHz >= 15.0f)
    {
        monoMaker.setCutoffHz (monoHz);
        monoMaker.processStereo (buffer.getWritePointer (0),
                                 buffer.getWritePointer (1),
                                 numSamples);
    }

    // 4. Output trim gain (per-sample smoothed) & peak / clip metering
    float outPk = 0.0f;
    for (int i = 0; i < numSamples; ++i)
    {
        const float g = outputGainSmooth.getNextValue();
        for (int ch = 0; ch < totalIn; ++ch)
        {
            float sample = buffer.getSample (ch, i) * g;
            buffer.setSample (ch, i, sample);
            const float a = std::abs (sample);
            if (a > outPk)
                outPk = a;
        }
    }

    outputPeak.store (juce::jmax (outPk, outputPeak.load() * 0.85f));
    if (outPk >= 1.0f)
        clipFlag.store (true);
}

bool APIBassEQAudioProcessor::hasEditor() const { return true; }

juce::AudioProcessorEditor* APIBassEQAudioProcessor::createEditor()
{
    return new APIBassEQAudioProcessorEditor (*this);
}

void APIBassEQAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void APIBassEQAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new APIBassEQAudioProcessor();
}
