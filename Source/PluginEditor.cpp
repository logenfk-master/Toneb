#include "PluginEditor.h"

TonebenchLookAndFeel::TonebenchLookAndFeel()
{
    setColour (juce::ResizableWindow::backgroundColourId, juce::Colour (0xff0d0f12));
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff191d24));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffe6e9ee));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff2e3540));
    setColour (juce::TextButton::buttonColourId, juce::Colour (0xff1a1f26));
    setColour (juce::TextButton::textColourOffId, juce::Colour (0xffdce1e8));
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xfff2b45a));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
}

void TonebenchLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                             float sliderPos, float startAngle, float endAngle, juce::Slider&)
{
    const auto radius = static_cast<float> (juce::jmin (width, height)) * 0.42f;
    const auto cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
    const auto cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
    const auto angle = startAngle + sliderPos * (endAngle - startAngle);

    juce::Path bgArc;
    bgArc.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff262c36));
    g.strokePath (bgArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path valArc;
    valArc.addCentredArc (cx, cy, radius, radius, 0.0f, startAngle, angle, true);
    g.setColour (juce::Colour (0xffe59a38));
    g.strokePath (valArc, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const auto bodyR = radius * 0.72f;
    g.setColour (juce::Colour (0xff1d2229));
    g.fillEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f);
    g.setColour (juce::Colour (0xff353c47));
    g.drawEllipse (cx - bodyR, cy - bodyR, bodyR * 2.0f, bodyR * 2.0f, 1.2f);

    juce::Path pointer;
    pointer.startNewSubPath (cx, cy);
    pointer.lineTo (cx + std::sin (angle) * bodyR * 0.85f, cy - std::cos (angle) * bodyR * 0.85f);
    g.setColour (juce::Colour (0xfff2b45a));
    g.strokePath (pointer, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

TonebenchAudioProcessorEditor::TonebenchAudioProcessorEditor (TonebenchAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);

    const auto& presetList = audioProcessor.getPresetList();
    for (size_t i = 0; i < presetList.size(); ++i)
        presetBox.addItem (presetList[i].name, static_cast<int> (i) + 1);

    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    struct Spec { const char* id; const char* name; const char* unit; float step; };
    const Spec specs[12] = {
        { "subCut",        "Sub Cut",      " Hz", 2.0f },
        { "lowGain",       "Low Shelf",    " dB", 0.5f },
        { "lowMidGain",    "Low-Mid Body", " dB", 0.5f },
        { "presenceGain",  "Presence",     " dB", 0.5f },
        { "airGain",       "Air Shelf",    " dB", 0.5f },
        { "warmth",        "Tape Warmth",  " %",  2.0f },
        { "compThreshold", "Threshold",    " dB", 0.5f },
        { "compRatio",     "Ratio",        ":1",  0.2f },
        { "compRelease",   "Release",      " ms", 10.0f },
        { "stereoWidth",   "Stereo Width", " %",  5.0f },
        { "driveGain",     "Output Drive", " dB", 0.5f },
        { "ceiling",       "Ceiling",      " dB", 0.1f },
    };

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& k = knobs[i];
        k.paramId = specs[i].id;
        k.labelText = specs[i].name;
        k.unitText = specs[i].unit;
        k.step = specs[i].step;

        k.nameLabel.setText (k.labelText, juce::dontSendNotification);
        k.nameLabel.setJustificationType (juce::Justification::centred);
        k.nameLabel.setColour (juce::Label::textColourId, juce::Colour (0xffd0d6df));
        k.nameLabel.setFont (juce::Font (13.0f, juce::Font::bold));
        addAndMakeVisible (k.nameLabel);

        k.slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 20);
        k.slider.setTextValueSuffix (k.unitText);
        addAndMakeVisible (k.slider);

        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, k.paramId, k.slider);

        const float stepVal = k.step;
        const char* pid = k.paramId;
        k.minusButton.onClick = [this, pid, stepVal]
        {
            if (auto* param = audioProcessor.apvts.getParameter (pid))
            {
                const float cur = param->convertFrom0to1 (param->getValue());
                param->setValueNotifyingHost (param->convertTo0to1 (cur - stepVal));
            }
        };
        k.plusButton.onClick = [this, pid, stepVal]
        {
            if (auto* param = audioProcessor.apvts.getParameter (pid))
            {
                const float cur = param->convertFrom0to1 (param->getValue());
                param->setValueNotifyingHost (param->convertTo0to1 (cur + stepVal));
            }
        };
        addAndMakeVisible (k.minusButton);
        addAndMakeVisible (k.plusButton);
    }

    setSize (780, 520);
}

TonebenchAudioProcessorEditor::~TonebenchAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void TonebenchAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0d0f12));

    // Top bar
    g.setColour (juce::Colour (0xff111419));
    g.fillRect (0, 0, getWidth(), 54);
    g.setColour (juce::Colour (0xff232830));
    g.drawHorizontalLine (54, 0.0f, static_cast<float> (getWidth()));

    g.setColour (juce::Colour (0xfff1f3f6));
    g.setFont (juce::Font (20.0f, juce::Font::bold));
    g.drawText ("Tonebench", 20, 0, 200, 54, juce::Justification::centredLeft);

    // Subtle module panels (2x2 grid of 3 knobs each)
    const int margin = 16;
    const int gap = 12;
    const int panelW = (getWidth() - margin * 2 - gap) / 2;
    const int panelH = (getHeight() - 70 - margin - gap) / 2;

    const char* titles[4] = { "Low & Sub EQ", "Tone & Tape", "Bus Compressor", "Width & Limiter" };
    for (int i = 0; i < 4; ++i)
    {
        const int col = i % 2;
        const int row = i / 2;
        const int px = margin + col * (panelW + gap);
        const int py = 68 + row * (panelH + gap);

        g.setColour (juce::Colour (0xff14171c));
        g.fillRoundedRectangle (static_cast<float> (px), static_cast<float> (py),
                                static_cast<float> (panelW), static_cast<float> (panelH), 5.0f);
        g.setColour (juce::Colour (0xff262b33));
        g.drawRoundedRectangle (static_cast<float> (px), static_cast<float> (py),
                                static_cast<float> (panelW), static_cast<float> (panelH), 5.0f, 1.0f);

        g.setColour (juce::Colour (0xff8f98a6));
        g.setFont (juce::Font (12.0f, juce::Font::bold));
        g.drawText (titles[i], px + 14, py + 8, panelW - 28, 20, juce::Justification::centredLeft);
    }
}

void TonebenchAudioProcessorEditor::resized()
{
    presetBox.setBounds (getWidth() - 270, 13, 250, 28);

    const int margin = 16;
    const int gap = 12;
    const int panelW = (getWidth() - margin * 2 - gap) / 2;
    const int panelH = (getHeight() - 70 - margin - gap) / 2;

    for (int mod = 0; mod < 4; ++mod)
    {
        const int col = mod % 2;
        const int row = mod / 2;
        const int px = margin + col * (panelW + gap);
        const int py = 68 + row * (panelH + gap);
        const int cellW = (panelW - 20) / 3;

        for (int j = 0; j < 3; ++j)
        {
            auto& k = knobs[static_cast<size_t> (mod * 3 + j)];
            const int cx = px + 10 + j * cellW;
            const int cy = py + 32;

            k.nameLabel.setBounds (cx, cy, cellW, 20);
            k.slider.setBounds (cx + 8, cy + 20, cellW - 16, 108);

            const int btnW = 34;
            const int totalBtnW = btnW * 2 + 6;
            const int bx = cx + (cellW - totalBtnW) / 2;
            const int by = cy + 132;
            k.minusButton.setBounds (bx, by, btnW, 24);
            k.plusButton.setBounds (bx + btnW + 6, by, btnW, 24);
        }
    }
}
