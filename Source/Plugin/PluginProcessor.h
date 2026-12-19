#pragma once

#include "../DSP/AddATubeEngine.h"
#include "Parameters.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>

namespace addatube
{

class AddATubeProcessor : public juce::AudioProcessor,
                          public juce::AudioProcessorValueTreeState::Listener,
                          private juce::AsyncUpdater
{
public:
    AddATubeProcessor();
    ~AddATubeProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "AddATube"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.05; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void parameterChanged(const juce::String& parameterID, float newValue) override;
    void resetCurrentTubeToOptimal();

    juce::AudioProcessorValueTreeState& getAPVTS() noexcept { return apvts; }
    const AddATubeEngine& getEngine() const noexcept { return engine; }
    TubeType getCurrentTubeType() const noexcept;
    CircuitParams getCurrentCircuitParams() const noexcept;

private:
    void handleAsyncUpdate() override;
    void updateLatency();
    void setParamNormalized(const char* paramId, float plainValue);

    juce::AudioProcessorValueTreeState apvts;
    AddATubeEngine engine;

    std::atomic<float>* pTubeType = nullptr;
    std::atomic<float>* pInputGain = nullptr;
    std::atomic<float>* pOutputGain = nullptr;
    std::atomic<float>* pTopologyMode = nullptr;
    std::atomic<float>* pPlateVoltage = nullptr;
    std::atomic<float>* pBiasTrim = nullptr;
    std::atomic<float>* pLoadScale = nullptr;
    std::atomic<float>* pCathodeBypass = nullptr;
    std::atomic<float>* pSupplySag = nullptr;
    std::atomic<float>* pHeater = nullptr;
    std::atomic<float>* pTransformerDrive = nullptr;
    std::atomic<float>* pTransformerBypass = nullptr;
    std::atomic<float>* pQuadBias = nullptr;
    std::atomic<float>* pOversampling = nullptr;
    std::atomic<float>* pAutoGain = nullptr;

    std::atomic<bool> isLoadingState { false };
    std::atomic<bool> isResettingTube { false };
    std::atomic<int> lastReportedLatency { -1 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AddATubeProcessor)
};

} // namespace addatube
