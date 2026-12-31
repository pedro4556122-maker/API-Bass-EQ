#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "UI/ApiLookAndFeel.h"
#include "UI/ResponseCurveComponent.h"
#include "UI/MeterComponents.h"

class APIBassEQAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit APIBassEQAudioProcessorEditor (APIBassEQAudioProcessor&);
    ~APIBassEQAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void configureKnob (juce::Slider& s, ApiLookAndFeel::KnobStyle style);
    void configureFreqKnob (juce::Slider& s, const std::array<float, 7>& table, bool allowOff = false);
    void configureGainKnob (juce::Slider& s);
    void configureButton (juce::ToggleButton& b, const juce::String& text, juce::Colour accent);
    void configureLabel (juce::Label& l, const juce::String& text, float fontSize = 10.0f, bool bold = true);

    APIBassEQAudioProcessor& audioProcessor;
    ApiLookAndFeel apiLAF;
    ResponseCurveComponent responseCurve;

    // Header controls
    juce::ComboBox presetBox;
    juce::ToggleButton eqInBtn, phaseBtn, propQBtn, steppedBtn;

    // Module 1: HPF & SUB
    juce::Slider hpfFreqSlider, subGainSlider, subFreqSlider;
    juce::ToggleButton subShelfBtn;
    juce::Label hpfLabel, subGainLabel, subFreqLabel;

    // Module 2: LO-MID
    juce::Slider loMidGainSlider, loMidFreqSlider;
    juce::Label loMidGainLabel, loMidFreqLabel;

    // Module 3: MID
    juce::Slider midGainSlider, midFreqSlider;
    juce::Label midGainLabel, midFreqLabel;

    // Module 4: HI
    juce::Slider hiGainSlider, hiFreqSlider;
    juce::ToggleButton hiShelfBtn;
    juce::Label hiGainLabel, hiFreqLabel;

    // Module 5: 2520 Analog Stage, Mono Maker, Output & Meters
    juce::ToggleButton opamp2520Btn;
    juce::Slider driveSlider, monoMakerSlider, outputGainSlider;
    juce::Label driveLabel, monoMakerLabel, outputGainLabel;
    StatusLed satLed  { "SAT", api55b::palette::apiAmber };
    StatusLed clipLed { "CLIP", api55b::palette::apiRed };
    LedLevelMeter inMeter  { "IN" };
    LedLevelMeter outMeter { "OUT" };

    // APVTS Attachments
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ButtonAttach> eqInAttach, phaseAttach, propQAttach, steppedAttach, opampAttach;
    std::unique_ptr<ButtonAttach> subShelfAttach, hiShelfAttach;

    std::unique_ptr<SliderAttach> hpfFreqAttach;
    std::unique_ptr<SliderAttach> subGainAttach, subFreqAttach;
    std::unique_ptr<SliderAttach> loMidGainAttach, loMidFreqAttach;
    std::unique_ptr<SliderAttach> midGainAttach, midFreqAttach;
    std::unique_ptr<SliderAttach> hiGainAttach, hiFreqAttach;
    std::unique_ptr<SliderAttach> driveAttach, monoMakerAttach, outputGainAttach;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (APIBassEQAudioProcessorEditor)
};
