#include "PluginEditor.h"

//==============================================================================
StratLookAndFeel::StratLookAndFeel()
{
    setColour (juce::Label::textColourId, juce::Colour (0xffd8d8de));
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffd8d8de));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff2a2a31));
    setColour (juce::ComboBox::textColourId, juce::Colour (0xffeeeeee));
    setColour (juce::ComboBox::outlineColourId, juce::Colour (0xff45454d));
    setColour (juce::ComboBox::arrowColourId, accent());
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff25252b));
    setColour (juce::PopupMenu::textColourId, juce::Colour (0xffeeeeee));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accent());
}

void StratLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                                         float pos, float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, endAngle, true);
    g.setColour (juce::Colour (0xff3a3a42));
    g.strokePath (track, juce::PathStrokeType (3.0f));

    juce::Path val;
    val.addCentredArc (c.x, c.y, radius, radius, 0.0f, startAngle, angle, true);
    g.setColour (accent());
    g.strokePath (val, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    const float kr = radius - 7.0f;
    g.setColour (juce::Colour (0xff202026));
    g.fillEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f);
    g.setColour (juce::Colour (0xff50505a));
    g.drawEllipse (c.x - kr, c.y - kr, kr * 2.0f, kr * 2.0f, 1.5f);

    juce::Path p;
    p.addRoundedRectangle (-1.5f, -kr + 1.0f, 3.0f, kr * 0.55f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (p, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
}

//==============================================================================
StratForgeEditor::StratForgeEditor (StratForgeProcessor& p)
    : AudioProcessorEditor (&p),
      proc (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&laf);

    // ---- rotary knobs for every float parameter
    knobs.resize ((size_t) kNumParams);
    for (int i = 0; i < kNumParams; ++i)
    {
        if (isChoiceParam (i)) continue;

        auto k = std::make_unique<Knob>();
        k->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 16);
        k->slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                                       juce::MathConstants<float>::pi * 2.75f, true);
        k->label.setText (kSpecs[i].name, juce::dontSendNotification);
        k->label.setJustificationType (juce::Justification::centred);
        k->label.setFont (juce::Font (juce::FontOptions (12.0f)));
        k->attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            proc.apvts, kParamIds[i], k->slider);

        addAndMakeVisible (k->slider);
        addAndMakeVisible (k->label);
        knobs[(size_t) i] = std::move (k);
    }

    // ---- combo boxes (distortion type, cabinet)
    auto setupCombo = [this] (juce::ComboBox& box, juce::Label& label, const juce::String& text, int paramIdx)
    {
        if (auto* cp = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (kParamIds[paramIdx])))
            box.addItemList (cp->choices, 1);
        label.setText (text, juce::dontSendNotification);
        label.setFont (juce::Font (juce::FontOptions (12.0f)));
        addAndMakeVisible (box);
        addAndMakeVisible (label);
    };
    setupCombo (distBox, distLabel, "Distortion Type", pDistType);
    setupCombo (cabBox, cabLabel, "Cabinet", pCab);
    distAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, kParamIds[pDistType], distBox);
    cabAttach  = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, kParamIds[pCab], cabBox);

    // ---- presets
    for (int i = 0; i < proc.getNumPrograms(); ++i)
        presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] { proc.setCurrentProgram (presetBox.getSelectedId() - 1); };
    presetLabel.setText ("Preset", juce::dontSendNotification);
    presetLabel.setJustificationType (juce::Justification::centredRight);
    addAndMakeVisible (presetBox);
    addAndMakeVisible (presetLabel);

    // ---- on-screen keyboard (handy for testing / standalone)
    keyboard.setAvailableRange (28, 88);
    keyboard.setKeyWidth (17.0f);
    keyboard.setLowestVisibleKey (40);
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    // ---- layout of sections
    addSection ("STRING / PICKUP", { pDecay, pBright, pPick, pPluckPos, pPickup, pMute, pRelease, pBend });
    addSection ("DISTORTION",      { pDrive, pBias, pTight, pTone, pLevel }, &distBox, &distLabel);
    addSection ("EQ / CABINET",    { pBass, pMid, pMidFreq, pTreble, pPresence }, &cabBox, &cabLabel);
    addSection ("CHORUS / DELAY",  { pChorusMix, pChorusRate, pChorusDepth, pDelayTime, pDelayFb, pDelayMix });
    addSection ("REVERB / OUTPUT", { pReverbSize, pReverbDamp, pReverbMix, pVolume });

    setSize (920, 760);
}

StratForgeEditor::~StratForgeEditor()
{
    setLookAndFeel (nullptr);
}

void StratForgeEditor::addSection (const juce::String& title, std::vector<int> k,
                                   juce::ComboBox* combo, juce::Label* comboLabel)
{
    Section s;
    s.title = title;
    s.knobs = std::move (k);
    s.combo = combo;
    s.comboLabel = comboLabel;
    sections.push_back (std::move (s));
}

//==============================================================================
void StratForgeEditor::paint (juce::Graphics& g)
{
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1a1a1f), 0.0f, 0.0f,
                                             juce::Colour (0xff0e0e12), 0.0f, (float) getHeight(), false));
    g.fillAll();

    g.setColour (StratLookAndFeel::accent());
    g.setFont (juce::Font (juce::FontOptions (28.0f, juce::Font::bold)));
    g.drawText ("STRATFORGE", 20, 10, 300, 36, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff8a8a94));
    g.setFont (juce::Font (juce::FontOptions (12.0f)));
    g.drawText ("Electric Guitar Synth + Amp", 22, 38, 300, 16, juce::Justification::centredLeft);

    for (const auto& s : sections)
    {
        g.setColour (juce::Colour (0xff1f1f26));
        g.fillRoundedRectangle (s.area.toFloat(), 8.0f);
        g.setColour (juce::Colour (0xff35353d));
        g.drawRoundedRectangle (s.area.toFloat().reduced (0.5f), 8.0f, 1.0f);

        g.setColour (StratLookAndFeel::accent());
        g.setFont (juce::Font (juce::FontOptions (12.0f, juce::Font::bold)));
        g.drawText (s.title, s.area.getX() + 12, s.area.getY() + 5, 300, 16, juce::Justification::centredLeft);
    }
}

void StratForgeEditor::resized()
{
    auto area = getLocalBounds().reduced (14);

    auto header = area.removeFromTop (52);
    presetBox.setBounds (header.removeFromRight (230).withTrimmedTop (12).withHeight (28));
    presetLabel.setBounds (header.removeFromRight (60).withTrimmedTop (12).withHeight (28));

    keyboard.setBounds (area.removeFromBottom (66));
    area.removeFromBottom (8);

    const int rowH = area.getHeight() / (int) sections.size();
    const int cellW = 88;

    for (auto& s : sections)
    {
        s.area = area.removeFromTop (rowH).reduced (0, 3);
        auto inner = s.area.reduced (10, 0);
        inner.removeFromTop (22);

        if (s.combo != nullptr)
        {
            auto left = inner.removeFromLeft (150);
            s.comboLabel->setBounds (left.removeFromTop (18));
            s.combo->setBounds (left.removeFromTop (28));
        }

        for (int idx : s.knobs)
        {
            auto cell = inner.removeFromLeft (cellW);
            knobs[(size_t) idx]->label.setBounds (cell.removeFromTop (16));
            knobs[(size_t) idx]->slider.setBounds (cell);
        }
    }
}
