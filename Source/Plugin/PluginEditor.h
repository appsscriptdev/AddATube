#pragma once

#include "PluginProcessor.h"
#include "../UI/AddATubeLookAndFeel.h"
#include "../UI/TubeRenderer.h"
#include "../UI/CircuitLabPanel.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace addatube
{

class AddATubeEditor : public juce::AudioProcessorEditor,
                       private juce::Timer
{
public:
    explicit AddATubeEditor(AddATubeProcessor& p);
    ~AddATubeEditor() override;

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Helpers for headless visual verification snapshots
    void setLabExpanded(bool expanded);
    TubeRenderer& getTubeRenderer() noexcept { return tubeRenderer; }

private:
    void timerCallback() override;
    void updateGainReadouts();

    static constexpr int kCompactWidth = 420;
    static constexpr int kExpandedWidth = 780;
    static constexpr int kHeight = 620;

    AddATubeProcessor& proc;
    AddATubeLookAndFeel lnf;

    juce::Label brandLabel;
    juce::ComboBox tubeSelector;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> tubeAttach;

    juce::TextButton labToggleButton { "LAB" };

    TubeRenderer tubeRenderer;

    juce::Slider inputKnob;
    juce::Label inputTitle;
    juce::Label inputValueLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> inputAttach;

    juce::Slider outputKnob;
    juce::Label outputTitle;
    juce::Label outputValueLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttach;

    CircuitLabPanel circuitLab;
    bool isLabExpanded = false;
    double lastTickTimeSec = 0.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddATubeEditor)
};

} // namespace addatube
