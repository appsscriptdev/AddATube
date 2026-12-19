#include "PluginEditor.h"
#include "../DSP/TubeDatabase.h"

namespace addatube
{

AddATubeEditor::AddATubeEditor(AddATubeProcessor& p)
    : AudioProcessorEditor(&p),
      proc(p),
      circuitLab(p)
{
    setLookAndFeel(&lnf);

    brandLabel.setText("AddATube", juce::dontSendNotification);
    brandLabel.setFont(juce::Font(juce::FontOptions(14.5f).withStyle("Bold")));
    brandLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9c9890));
    addAndMakeVisible(brandLabel);

    int itemId = 1;
    for (const auto& spec : TubeDatabase::getAll())
        tubeSelector.addItem(juce::String(spec.name) + "  -  " + spec.subtitle, itemId++);

    tubeSelector.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(tubeSelector);
    tubeAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        proc.getAPVTS(), params::tubeType, tubeSelector);

    labToggleButton.setClickingTogglesState(true);
    labToggleButton.onClick = [this]()
    {
        setLabExpanded(labToggleButton.getToggleState());
    };
    addAndMakeVisible(labToggleButton);

    addAndMakeVisible(tubeRenderer);
    tubeRenderer.setTubeType(proc.getCurrentTubeType());

    auto setupKnob = [&](juce::Slider& knob, juce::Label& title, juce::Label& valLbl, const char* name)
    {
        knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        knob.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        knob.setDoubleClickReturnValue(true, 0.0);
        addAndMakeVisible(knob);

        title.setText(name, juce::dontSendNotification);
        title.setFont(juce::Font(juce::FontOptions(10.5f).withStyle("Bold")));
        title.setJustificationType(juce::Justification::centred);
        title.setColour(juce::Label::textColourId, juce::Colour(0xff8e8a82));
        addAndMakeVisible(title);

        valLbl.setFont(juce::Font(juce::FontOptions(11.5f)));
        valLbl.setJustificationType(juce::Justification::centred);
        valLbl.setColour(juce::Label::textColourId, juce::Colour(0xffe0dcd4));
        addAndMakeVisible(valLbl);
    };

    setupKnob(inputKnob, inputTitle, inputValueLabel, "INPUT");
    setupKnob(outputKnob, outputTitle, outputValueLabel, "OUTPUT");

    inputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc.getAPVTS(), params::inputGain, inputKnob);
    outputAttach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc.getAPVTS(), params::outputGain, outputKnob);

    inputKnob.onValueChange = [this]() { updateGainReadouts(); };
    outputKnob.onValueChange = [this]() { updateGainReadouts(); };
    updateGainReadouts();

    addChildComponent(circuitLab);

    setSize(kCompactWidth, kHeight);
    lastTickTimeSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    startTimerHz(60);
}

AddATubeEditor::~AddATubeEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void AddATubeEditor::setLabExpanded(bool expanded)
{
    isLabExpanded = expanded;
    labToggleButton.setToggleState(expanded, juce::dontSendNotification);
    circuitLab.setVisible(expanded);
    if (expanded)
    {
        circuitLab.updateForTube(proc.getCurrentTubeType());
        circuitLab.updateTelemetry(proc.getEngine().getTelemetry(), proc.getEngine());
    }
    setSize(expanded ? kExpandedWidth : kCompactWidth, kHeight);
}

void AddATubeEditor::updateGainReadouts()
{
    const double inDb = inputKnob.getValue();
    const double outDb = outputKnob.getValue();
    inputValueLabel.setText((inDb > 0.05 ? "+" : "") + juce::String(inDb, 1) + " dB", juce::dontSendNotification);
    outputValueLabel.setText((outDb > 0.05 ? "+" : "") + juce::String(outDb, 1) + " dB", juce::dontSendNotification);
}

void AddATubeEditor::timerCallback()
{
    const double nowSec = juce::Time::getMillisecondCounterHiRes() * 0.001;
    const float dt = static_cast<float>(nowSec - lastTickTimeSec);
    lastTickTimeSec = nowSec;

    const auto tubeNow = proc.getCurrentTubeType();
    tubeRenderer.setTubeType(tubeNow);

    const auto snap = proc.getEngine().getTelemetry();
    tubeRenderer.updateTelemetry(snap.saturationGlow, snap.heaterVisualLevel, snap.blueGlowLevel, dt);

    if (isLabExpanded)
        circuitLab.updateTelemetry(snap, proc.getEngine());
}

void AddATubeEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colours::black);
}

void AddATubeEditor::resized()
{
    auto mainCol = getLocalBounds().removeFromLeft(kCompactWidth);

    // Top bar
    auto topBar = mainCol.removeFromTop(52).reduced(14, 11);
    brandLabel.setBounds(topBar.removeFromLeft(78));
    labToggleButton.setBounds(topBar.removeFromRight(42));
    topBar.removeFromRight(8);
    tubeSelector.setBounds(topBar);

    // Bottom bar (2 knobs only)
    auto botBar = mainCol.removeFromBottom(124).reduced(34, 8);
    auto leftSlot = botBar.removeFromLeft(110);
    auto rightSlot = botBar.removeFromRight(110);

    inputTitle.setBounds(leftSlot.removeFromTop(14));
    inputValueLabel.setBounds(leftSlot.removeFromBottom(16));
    inputKnob.setBounds(leftSlot.reduced(6, 2));

    outputTitle.setBounds(rightSlot.removeFromTop(14));
    outputValueLabel.setBounds(rightSlot.removeFromBottom(16));
    outputKnob.setBounds(rightSlot.reduced(6, 2));

    // Center hero tube
    tubeRenderer.setBounds(mainCol.reduced(10, 4));

    if (isLabExpanded)
        circuitLab.setBounds(kCompactWidth, 0, kExpandedWidth - kCompactWidth, kHeight);
}

} // namespace addatube
