#include "PluginEditor.h"
#include "Presets.h"
#include <cmath>

APIBassEQAudioProcessorEditor::APIBassEQAudioProcessorEditor (APIBassEQAudioProcessor& p)
    : AudioProcessorEditor (&p),
      audioProcessor (p),
      responseCurve (p)
{
    setLookAndFeel (&apiLAF);
    addAndMakeVisible (responseCurve);

    // Preset selector
    for (size_t i = 0; i < api55b::kFactoryPresets.size(); ++i)
        presetBox.addItem (api55b::kFactoryPresets[i].name, static_cast<int> (i) + 1);
    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.applyPreset (idx);
    };
    addAndMakeVisible (presetBox);

    // Header buttons
    configureButton (propQBtn,   "PROP Q",   api55b::palette::apiBlueLite);
    configureButton (steppedBtn, "STEP 2dB", api55b::palette::apiAmber);
    configureButton (phaseBtn,   juce::String::fromUTF8 ("\xC3\x98"), api55b::palette::apiAmber);
    configureButton (eqInBtn,    "IN",       api55b::palette::apiGreen);

    // Band buttons
    configureButton (subShelfBtn, "LOW SHELF", api55b::palette::apiBlueLite);
    configureButton (hiShelfBtn,  "HI SHELF",  api55b::palette::apiBlueLite);
    configureButton (opamp2520Btn,"2520 ON",   api55b::palette::apiAmber);

    // Knobs
    configureFreqKnob (hpfFreqSlider,   api55b::FreqTables::hpf, true);
    configureGainKnob (subGainSlider);
    configureFreqKnob (subFreqSlider,   api55b::FreqTables::sub);

    configureGainKnob (loMidGainSlider);
    configureFreqKnob (loMidFreqSlider, api55b::FreqTables::loMid);

    configureGainKnob (midGainSlider);
    configureFreqKnob (midFreqSlider,   api55b::FreqTables::mid);

    configureGainKnob (hiGainSlider);
    configureFreqKnob (hiFreqSlider,    api55b::FreqTables::hi);

    configureKnob (driveSlider, ApiLookAndFeel::DriveKnob);
    driveSlider.textFromValueFunction = [] (double v) { return juce::String (static_cast<int> (std::lround (v))) + "%"; };

    configureKnob (monoMakerSlider, ApiLookAndFeel::FreqKnob);
    monoMakerSlider.textFromValueFunction = [] (double v)
    {
        return (v < 15.0) ? juce::String ("OFF") : (juce::String (static_cast<int> (std::lround (v))) + " Hz");
    };

    configureKnob (outputGainSlider, ApiLookAndFeel::GainKnob);
    outputGainSlider.textFromValueFunction = [] (double v)
    {
        return (v > 0.05 ? "+" : "") + juce::String (v, 1) + " dB";
    };

    // Labels
    configureLabel (hpfLabel,        "HPF");
    configureLabel (subGainLabel,    "SUB GAIN");
    configureLabel (subFreqLabel,    "SUB FREQ");
    configureLabel (loMidGainLabel,  "PUNCH GAIN");
    configureLabel (loMidFreqLabel,  "LO-MID FREQ");
    configureLabel (midGainLabel,    "GROWL GAIN");
    configureLabel (midFreqLabel,    "MID FREQ");
    configureLabel (hiGainLabel,     "CLACK GAIN");
    configureLabel (hiFreqLabel,     "HI FREQ");
    configureLabel (driveLabel,      "2520 DRIVE");
    configureLabel (monoMakerLabel,  "MONO SUB");
    configureLabel (outputGainLabel, "OUTPUT");

    // Meters & LEDs
    clipLed.onClick = [this] { audioProcessor.clearClipFlag(); };
    addAndMakeVisible (satLed);
    addAndMakeVisible (clipLed);
    addAndMakeVisible (inMeter);
    addAndMakeVisible (outMeter);

    // Attachments
    auto& apvts = audioProcessor.getAPVTS();
    eqInAttach      = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_EQ_IN,       eqInBtn);
    phaseAttach     = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_PHASE_INV,   phaseBtn);
    propQAttach     = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_PROP_Q,      propQBtn);
    steppedAttach   = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_STEPPED,     steppedBtn);
    opampAttach     = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_OPAMP_2520,  opamp2520Btn);
    subShelfAttach  = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_SUB_SHELF,   subShelfBtn);
    hiShelfAttach   = std::make_unique<ButtonAttach> (apvts, APIBassEQAudioProcessor::ID_HI_SHELF,    hiShelfBtn);

    hpfFreqAttach   = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_HPF_FREQ,    hpfFreqSlider);
    subGainAttach   = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_SUB_GAIN,    subGainSlider);
    subFreqAttach   = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_SUB_FREQ,    subFreqSlider);
    loMidGainAttach = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_LOMID_GAIN,  loMidGainSlider);
    loMidFreqAttach = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_LOMID_FREQ,  loMidFreqSlider);
    midGainAttach   = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_MID_GAIN,    midGainSlider);
    midFreqAttach   = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_MID_FREQ,    midFreqSlider);
    hiGainAttach    = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_HI_GAIN,     hiGainSlider);
    hiFreqAttach    = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_HI_FREQ,     hiFreqSlider);
    driveAttach     = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_DRIVE,       driveSlider);
    monoMakerAttach = std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_MONO_MAKER,  monoMakerSlider);
    outputGainAttach= std::make_unique<SliderAttach> (apvts, APIBassEQAudioProcessor::ID_OUTPUT_GAIN, outputGainSlider);

    setSize (960, 560);
    startTimerHz (30);
}

APIBassEQAudioProcessorEditor::~APIBassEQAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void APIBassEQAudioProcessorEditor::configureKnob (juce::Slider& s, ApiLookAndFeel::KnobStyle style)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    s.setDoubleClickReturnValue (true, 0.0);
    ApiLookAndFeel::setKnobStyle (s, style);
    addAndMakeVisible (s);
}

void APIBassEQAudioProcessorEditor::configureGainKnob (juce::Slider& s)
{
    configureKnob (s, ApiLookAndFeel::GainKnob);
    s.textFromValueFunction = [this] (double v)
    {
        const bool stepped = audioProcessor.getAPVTS().getRawParameterValue (APIBassEQAudioProcessor::ID_STEPPED)->load() > 0.5f;
        const double display = stepped ? (std::round (v / 2.0) * 2.0) : v;
        if (std::abs (display) < 0.05)
            return juce::String ("0 dB");
        return (display > 0.0 ? "+" : "") + juce::String (display, stepped ? 0 : 1) + " dB";
    };
}

void APIBassEQAudioProcessorEditor::configureFreqKnob (juce::Slider& s, const std::array<float, 7>& table, bool allowOff)
{
    configureKnob (s, ApiLookAndFeel::FreqKnob);
    s.textFromValueFunction = [table, allowOff] (double v)
    {
        const int idx = juce::jlimit (0, 6, static_cast<int> (std::lround (v)));
        const float f = table[static_cast<size_t> (idx)];
        if (allowOff && idx == 0 && f <= 0.0f)
            return juce::String ("OFF");
        if (f >= 1000.0f)
            return juce::String (f / 1000.0f, std::fmod (f, 1000.0f) > 1.0f ? 1 : 0) + " kHz";
        return juce::String (static_cast<int> (f)) + " Hz";
    };
}

void APIBassEQAudioProcessorEditor::configureButton (juce::ToggleButton& b, const juce::String& text, juce::Colour accent)
{
    b.setButtonText (text);
    ApiLookAndFeel::setButtonAccent (b, accent);
    addAndMakeVisible (b);
}

void APIBassEQAudioProcessorEditor::configureLabel (juce::Label& l, const juce::String& text, float fontSize, bool bold)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (juce::FontOptions (fontSize).withStyle (bold ? "Bold" : "Plain"));
    l.setColour (juce::Label::textColourId, api55b::palette::mutedText);
    l.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (l);
}

void APIBassEQAudioProcessorEditor::timerCallback()
{
    inMeter.setLevel (audioProcessor.getInputPeak());
    outMeter.setLevel (audioProcessor.getOutputPeak());
    satLed.setIntensity (audioProcessor.getSaturationLevel());
    clipLed.setIntensity (audioProcessor.isClipped() ? 1.0f : 0.0f);
}

void APIBassEQAudioProcessorEditor::paint (juce::Graphics& g)
{
    // Main chassis gradient (anodized gunmetal faceplate)
    juce::ColourGradient bg (api55b::palette::panelTop, 0.0f, 0.0f,
                             api55b::palette::bgDark,   0.0f, static_cast<float> (getHeight()), false);
    g.setGradientFill (bg);
    g.fillAll();

    // Header strip
    g.setColour (juce::Colour (0xFF14181E));
    g.fillRect (0, 0, getWidth(), 56);
    g.setColour (api55b::palette::apiBlue);
    g.fillRect (0, 54, getWidth(), 2);

    // Classic API-inspired "55B" badge
    const juce::Rectangle<float> badge (18.0f, 12.0f, 56.0f, 32.0f);
    g.setColour (api55b::palette::apiBlue);
    g.fillRoundedRectangle (badge, 4.0f);
    g.setColour (api55b::palette::apiRed);
    g.fillRect (badge.getX(), badge.getBottom() - 5.0f, badge.getWidth(), 5.0f);

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (20.0f).withStyle ("Bold"));
    g.drawText ("55B", badge.withTrimmedBottom (4.0f), juce::Justification::centred, false);

    // Product title
    g.setColour (api55b::palette::silkscreen);
    g.setFont (juce::FontOptions (18.0f).withStyle ("Bold"));
    g.drawText ("BASS EQUALIZER", 86, 12, 210, 20, juce::Justification::centredLeft, false);

    g.setColour (api55b::palette::mutedText);
    g.setFont (juce::FontOptions (9.5f).withStyle ("Bold"));
    g.drawText ("PROPORTIONAL-Q  \xE2\x80\xA2  2520 DISCRETE STAGE", 86, 31, 240, 14, juce::Justification::centredLeft, false);

    // Lower rack faceplate
    const juce::Rectangle<float> rack (16.0f, 244.0f, 928.0f, 300.0f);
    juce::ColourGradient rackGrad (api55b::palette::panelTop, rack.getX(), rack.getY(),
                                   api55b::palette::panelBot, rack.getX(), rack.getBottom(), false);
    g.setGradientFill (rackGrad);
    g.fillRoundedRectangle (rack, 6.0f);
    g.setColour (api55b::palette::divider);
    g.drawRoundedRectangle (rack.reduced (0.5f), 6.0f, 1.2f);

    // Module header bars & vertical dividers
    struct ModHeader { float x, w; const char* title; juce::Colour accent; };
    const std::array<ModHeader, 5> mods = {{
        { 16.0f,  212.0f, "SUB  /  HPF",      juce::Colour (0xFF3FA9F5) },
        { 228.0f, 152.0f, "LO-MID  /  PUNCH", juce::Colour (0xFF39D98A) },
        { 380.0f, 152.0f, "MID  /  GROWL",    juce::Colour (0xFFF2A922) },
        { 532.0f, 162.0f, "HI  /  CLACK",     juce::Colour (0xFFE06C75) },
        { 694.0f, 250.0f, "2520  &  OUTPUT",  api55b::palette::apiAmber }
    }};

    for (size_t i = 0; i < mods.size(); ++i)
    {
        const auto& m = mods[i];
        // Colored top accent bar
        g.setColour (m.accent.withAlpha (0.85f));
        g.fillRect (m.x + 12.0f, rack.getY() + 10.0f, m.w - 24.0f, 2.5f);

        g.setColour (api55b::palette::silkscreen);
        g.setFont (juce::FontOptions (11.0f).withStyle ("Bold"));
        g.drawText (m.title, static_cast<int> (m.x), static_cast<int> (rack.getY() + 15.0f),
                    static_cast<int> (m.w), 16, juce::Justification::centred, false);

        if (i > 0)
        {
            g.setColour (api55b::palette::divider.withAlpha (0.85f));
            g.drawVerticalLine (static_cast<int> (m.x), rack.getY() + 12.0f, rack.getBottom() - 12.0f);
        }
    }

    // Corner rack screws for authentic hardware feel
    const auto drawScrew = [&g] (float cx, float cy)
    {
        g.setColour (juce::Colour (0xFF0A0C0F));
        g.fillEllipse (cx - 5.0f, cy - 5.0f, 10.0f, 10.0f);
        g.setColour (juce::Colour (0xFF3A424E));
        g.fillEllipse (cx - 3.6f, cy - 3.6f, 7.2f, 7.2f);
        g.setColour (juce::Colour (0xFF1A1F26));
        g.drawLine (cx - 2.6f, cy - 1.4f, cx + 2.6f, cy + 1.4f, 1.2f);
    };
    drawScrew (26.0f, rack.getY() + 10.0f);
    drawScrew (rack.getRight() - 10.0f, rack.getY() + 10.0f);
    drawScrew (26.0f, rack.getBottom() - 10.0f);
    drawScrew (rack.getRight() - 10.0f, rack.getBottom() - 10.0f);
}

void APIBassEQAudioProcessorEditor::resized()
{
    // Header controls
    presetBox.setBounds  (340, 14, 210, 28);
    propQBtn.setBounds   (684, 14, 70, 28);
    steppedBtn.setBounds (762, 14, 76, 28);
    phaseBtn.setBounds   (846, 14, 38, 28);
    eqInBtn.setBounds    (892, 14, 52, 28);

    // Response curve analyzer
    responseCurve.setBounds (16, 64, 928, 168);

    const int topY = 282;

    // --- Module 1: SUB / HPF (x=16, w=212) ---
    hpfLabel.setBounds      (26, topY + 26, 74, 14);
    hpfFreqSlider.setBounds (24, topY + 42, 78, 92);

    subGainLabel.setBounds  (114, topY, 102, 14);
    subGainSlider.setBounds (114, topY + 14, 102, 106);

    subFreqLabel.setBounds  (114, topY + 128, 102, 14);
    subFreqSlider.setBounds (124, topY + 142, 82, 88);

    subShelfBtn.setBounds   (28, topY + 190, 82, 24);

    // --- Module 2: LO-MID (x=228, w=152) ---
    loMidGainLabel.setBounds  (234, topY, 140, 14);
    loMidGainSlider.setBounds (253, topY + 14, 102, 106);
    loMidFreqLabel.setBounds  (234, topY + 128, 140, 14);
    loMidFreqSlider.setBounds (263, topY + 142, 82, 88);

    // --- Module 3: MID (x=380, w=152) ---
    midGainLabel.setBounds  (386, topY, 140, 14);
    midGainSlider.setBounds (405, topY + 14, 102, 106);
    midFreqLabel.setBounds  (386, topY + 128, 140, 14);
    midFreqSlider.setBounds (415, topY + 142, 82, 88);

    // --- Module 4: HI (x=532, w=162) ---
    hiGainLabel.setBounds  (538, topY, 150, 14);
    hiGainSlider.setBounds (562, topY + 14, 102, 106);
    hiFreqLabel.setBounds  (538, topY + 128, 150, 14);
    hiFreqSlider.setBounds (572, topY + 142, 82, 84);
    hiShelfBtn.setBounds   (572, topY + 230, 82, 22);

    // --- Module 5: 2520 & OUTPUT (x=694, w=250) ---
    driveLabel.setBounds     (704, topY, 92, 14);
    driveSlider.setBounds    (706, topY + 14, 88, 96);
    opamp2520Btn.setBounds   (710, topY + 114, 80, 22);

    monoMakerLabel.setBounds (704, topY + 144, 92, 14);
    monoMakerSlider.setBounds(711, topY + 158, 78, 88);

    outputGainLabel.setBounds (798, topY, 82, 14);
    outputGainSlider.setBounds(794, topY + 14, 90, 98);

    satLed.setBounds  (802, topY + 122, 34, 28);
    clipLed.setBounds (840, topY + 122, 34, 28);

    inMeter.setBounds  (890, topY + 8, 20, 228);
    outMeter.setBounds (914, topY + 8, 20, 228);
}
