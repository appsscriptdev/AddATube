#include "CircuitLabPanel.h"
#include "../DSP/TubeDatabase.h"

namespace addatube
{

CircuitLabPanel::CircuitLabPanel(AddATubeProcessor& processor)
    : proc(processor)
{
    auto& apvts = proc.getAPVTS();

    headerTitle.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
    headerTitle.setColour(juce::Label::textColourId, juce::Colour(0xfff0ece4));
    addAndMakeVisible(headerTitle);

    headerBadge.setFont(juce::Font(juce::FontOptions(11.0f)));
    headerBadge.setColour(juce::Label::textColourId, juce::Colour(0xffff9a38));
    addAndMakeVisible(headerBadge);

    resetButton.onClick = [this]()
    {
        proc.resetCurrentTubeToOptimal();
    };
    addAndMakeVisible(resetButton);

    telemetryLabel.setFont(juce::Font(juce::FontOptions(11.0f)));
    telemetryLabel.setColour(juce::Label::textColourId, juce::Colour(0xff9ea4b0));
    addAndMakeVisible(telemetryLabel);

    addAndMakeVisible(transferView);

    topologyLabel.setText("Topology", juce::dontSendNotification);
    topologyLabel.setFont(juce::Font(juce::FontOptions(11.5f)));
    topologyLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb8b4ac));
    addAndMakeVisible(topologyLabel);

    topologyBox.addItem("Mode 1", 1);
    topologyBox.addItem("Mode 2", 2);
    topologyBox.addItem("Mode 3", 3);
    addAndMakeVisible(topologyBox);
    topologyAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, params::topologyMode, topologyBox);

    initSlider(plateVoltage, "Plate (B+)", params::plateVoltage,
               [](double v) { return juce::String(static_cast<int>(std::lround(v))) + " V"; });
    initSlider(biasTrim, "Bias Trim", params::biasTrim,
               [](double v) { return (v >= 0 ? "+" : "") + juce::String(v, 2); });
    initSlider(loadScale, "Load (RL)", params::loadScale,
               [](double v) { return juce::String(v, 2) + "x"; });
    initSlider(cathodeBypass, "Cathode Bypass", params::cathodeBypass,
               [](double v) { return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%"; });
    initSlider(supplySag, "PSU Sag", params::supplySag,
               [](double v) { return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%"; });
    initSlider(heater, "Heater", params::heater,
               [](double v) { return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%"; });
    initSlider(transformerDrive, "Iron Drive", params::transformerDrive,
               [](double v) { return juce::String(static_cast<int>(std::lround(v * 100.0))) + "%"; });
    initSlider(quadBias, "Quad Bias", params::quadBias,
               [](double v) { return (v >= 0 ? "+" : "") + juce::String(v, 2); });

    addAndMakeVisible(transformerBypassBtn);
    txBypassAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, params::transformerBypass, transformerBypassBtn);

    addAndMakeVisible(autoGainBtn);
    autoGainAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(
        apvts, params::autoGain, autoGainBtn);

    osLabel.setText("Oversample", juce::dontSendNotification);
    osLabel.setFont(juce::Font(juce::FontOptions(11.5f)));
    osLabel.setColour(juce::Label::textColourId, juce::Colour(0xffb8b4ac));
    addAndMakeVisible(osLabel);

    osBox.addItem("2x", 1);
    osBox.addItem("4x", 2);
    osBox.addItem("8x", 3);
    addAndMakeVisible(osBox);
    osAttach = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(
        apvts, params::oversampling, osBox);

    updateForTube(proc.getCurrentTubeType());
}

void CircuitLabPanel::initSlider(LabeledSlider& ls,
                                 const juce::String& title,
                                 const char* paramId,
                                 std::function<juce::String(double)> formatter)
{
    ls.label.setText(title, juce::dontSendNotification);
    ls.label.setFont(juce::Font(juce::FontOptions(11.5f)));
    ls.label.setColour(juce::Label::textColourId, juce::Colour(0xffb8b4ac));
    addAndMakeVisible(ls.label);

    ls.slider.setSliderStyle(juce::Slider::LinearHorizontal);
    ls.slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    addAndMakeVisible(ls.slider);

    ls.valueLabel.setFont(juce::Font(juce::FontOptions(11.0f)));
    ls.valueLabel.setJustificationType(juce::Justification::centredRight);
    ls.valueLabel.setColour(juce::Label::textColourId, juce::Colour(0xffe0dcd4));
    addAndMakeVisible(ls.valueLabel);

    ls.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
        proc.getAPVTS(), paramId, ls.slider);

    ls.slider.onValueChange = [&ls, formatter]()
    {
        ls.valueLabel.setText(formatter(ls.slider.getValue()), juce::dontSendNotification);
    };
    ls.valueLabel.setText(formatter(ls.slider.getValue()), juce::dontSendNotification);
}

void CircuitLabPanel::updateForTube(TubeType type)
{
    currentTube = type;
    const auto& spec = TubeDatabase::getSpec(type);

    headerTitle.setText(juce::String(spec.name) + " Circuit Lab", juce::dontSendNotification);
    headerBadge.setText(spec.subtitle, juce::dontSendNotification);

    if (spec.supportsPentodeTriodeSwitch())
    {
        topologyBox.setEnabled(true);
        topologyBox.changeItemText(1, "Pentode / Beam");
        topologyBox.changeItemText(2, "Ultralinear (40%)");
        topologyBox.changeItemText(3, "Triode-Strapped");
    }
    else if (spec.supportsDualSectionSwitch())
    {
        topologyBox.setEnabled(true);
        topologyBox.changeItemText(1, "Dual Cascade (A->B)");
        topologyBox.changeItemText(2, "Section A (12AX7)");
        topologyBox.changeItemText(3, "Section B (12AU7)");
    }
    else if (spec.supportsDiodeModeSwitch())
    {
        topologyBox.setEnabled(true);
        topologyBox.changeItemText(1, "Anti-Parallel Pair");
        topologyBox.changeItemText(2, "Half-Wave Rectifier");
        topologyBox.changeItemText(3, "Series Thermionic Sag");
    }
    else
    {
        topologyBox.setEnabled(false);
        topologyBox.changeItemText(1, "Standard Stage");
        topologyBox.changeItemText(2, "Standard Stage");
        topologyBox.changeItemText(3, "Standard Stage");
    }

    const bool isDiode = (spec.topology == TubeTopology::DualDiode);
    if (const int selIdx = topologyBox.getSelectedItemIndex(); selIdx >= 0)
        topologyBox.setText(topologyBox.getItemText(selIdx), juce::dontSendNotification);
    plateVoltage.slider.setEnabled(!isDiode);
    biasTrim.slider.setEnabled(!isDiode);
    cathodeBypass.slider.setEnabled(!isDiode);
    quadBias.slider.setEnabled(spec.supportsQuadBias());
    quadBias.label.setAlpha(spec.supportsQuadBias() ? 1.0f : 0.35f);
    quadBias.valueLabel.setAlpha(spec.supportsQuadBias() ? 1.0f : 0.35f);
}

void CircuitLabPanel::updateTelemetry(const TelemetrySnapshot& snap, const AddATubeEngine& engine)
{
    const auto tubeNow = proc.getCurrentTubeType();
    if (tubeNow != currentTube)
        updateForTube(tubeNow);

    juce::String tel;
    tel << "Vp " << juce::String(snap.operatingVp, 0) << "V   "
        << "Ip " << juce::String(snap.operatingIp_mA, 2) << "mA   "
        << "Vg " << juce::String(snap.operatingVg, 1) << "V   "
        << "Av " << (snap.stageGainDb >= 0.0f ? "+" : "") << juce::String(snap.stageGainDb, 1) << "dB";
    telemetryLabel.setText(tel, juce::dontSendNotification);

    std::array<float, TransferCurveView::kNumPoints> yVals{};
    engine.sampleTransferCurve(yVals.data(), TransferCurveView::kNumPoints);
    transferView.updateCurve(yVals.data(), snap.peakInput);
}

void CircuitLabPanel::paint(juce::Graphics& g)
{
    g.setColour(juce::Colour(0xff090a0c));
    g.fillRect(getLocalBounds());

    g.setColour(juce::Colour(0xff1e2026));
    g.drawLine(0.5f, 12.0f, 0.5f, static_cast<float>(getHeight()) - 12.0f, 1.0f);
}

void CircuitLabPanel::resized()
{
    auto area = getLocalBounds().reduced(16, 14);

    // Header
    auto topRow = area.removeFromTop(24);
    resetButton.setBounds(topRow.removeFromRight(104));
    headerTitle.setBounds(topRow);

    headerBadge.setBounds(area.removeFromTop(18));
    area.removeFromTop(4);
    telemetryLabel.setBounds(area.removeFromTop(18));
    area.removeFromTop(6);

    // Transfer curve
    transferView.setBounds(area.removeFromTop(96));
    area.removeFromTop(10);

    // Topology mode
    auto topoRow = area.removeFromTop(26);
    topologyLabel.setBounds(topoRow.removeFromLeft(94));
    topologyBox.setBounds(topoRow);
    area.removeFromTop(6);

    auto placeSlider = [&](LabeledSlider& ls)
    {
        auto row = area.removeFromTop(26);
        ls.label.setBounds(row.removeFromLeft(94));
        ls.valueLabel.setBounds(row.removeFromRight(52));
        ls.slider.setBounds(row);
        area.removeFromTop(4);
    };

    placeSlider(plateVoltage);
    placeSlider(biasTrim);
    placeSlider(loadScale);
    placeSlider(cathodeBypass);
    placeSlider(supplySag);
    placeSlider(heater);
    placeSlider(transformerDrive);
    placeSlider(quadBias);

    area.removeFromTop(4);
    auto toggleRow = area.removeFromTop(24);
    transformerBypassBtn.setBounds(toggleRow.removeFromLeft(155));
    autoGainBtn.setBounds(toggleRow);

    area.removeFromTop(6);
    auto osRow = area.removeFromTop(26);
    osLabel.setBounds(osRow.removeFromLeft(94));
    osBox.setBounds(osRow.removeFromLeft(90));
}

} // namespace addatube
