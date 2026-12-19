#pragma once

#include "../Plugin/PluginProcessor.h"
#include "TransferCurveView.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace addatube
{

class CircuitLabPanel : public juce::Component
{
public:
    explicit CircuitLabPanel(AddATubeProcessor& processor);

    void updateForTube(TubeType type);
    void updateTelemetry(const TelemetrySnapshot& snap, const AddATubeEngine& engine);

    void paint(juce::Graphics& g) override;
    void resized() override;

private:
    struct LabeledSlider
    {
        juce::Label label;
        juce::Slider slider;
        juce::Label valueLabel;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void initSlider(LabeledSlider& ls, const juce::String& title, const char* paramId,
                    std::function<juce::String(double)> formatter);

    AddATubeProcessor& proc;
    TubeType currentTube = TubeType::EF86;

    juce::Label headerTitle;
    juce::Label headerBadge;
    juce::TextButton resetButton { "Reset Optimal" };
    juce::Label telemetryLabel;

    TransferCurveView transferView;

    juce::Label topologyLabel;
    juce::ComboBox topologyBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> topologyAttach;

    LabeledSlider plateVoltage;
    LabeledSlider biasTrim;
    LabeledSlider loadScale;
    LabeledSlider cathodeBypass;
    LabeledSlider supplySag;
    LabeledSlider heater;
    LabeledSlider transformerDrive;
    LabeledSlider quadBias;

    juce::ToggleButton transformerBypassBtn { "Bypass Iron" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> txBypassAttach;

    juce::ToggleButton autoGainBtn { "Auto-Gain" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> autoGainAttach;

    juce::Label osLabel;
    juce::ComboBox osBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osAttach;
};

} // namespace addatube
