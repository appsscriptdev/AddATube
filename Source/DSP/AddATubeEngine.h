#pragma once

#include "TubeCircuit.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include <atomic>
#include <memory>

namespace addatube
{

struct TelemetrySnapshot
{
    float saturationGlow = 0.0f;
    float peakInput = 0.0f;
    float operatingVp = 150.0f;
    float operatingIp_mA = 1.5f;
    float operatingVg = -1.5f;
    float stageGainDb = 0.0f;
    bool gridCurrentActive = false;
    float heaterVisualLevel = 1.0f;
    float blueGlowLevel = 0.0f;
};

class AddATubeEngine
{
public:
    AddATubeEngine() = default;

    void prepare(double sampleRate, int maxBlockSize, int numChannels);
    void reset();

    void process(juce::AudioBuffer<float>& buffer,
                 const CircuitParams& params,
                 float inputGainDb,
                 float outputGainDb,
                 int oversamplingIndex);

    int getLatencySamples(int oversamplingIndex) const noexcept;
    TelemetrySnapshot getTelemetry() const noexcept;
    void sampleTransferCurve(float* outNormalizedY, int numPoints) const noexcept;

private:
    static constexpr int kMaxChannels = 2;
    std::array<TubeCircuit, kMaxChannels> circuits;
    TubeCircuitTables sharedTables;
    CircuitParams lastTableParams;
    bool hasBuiltTables = false;

    // 0 = 2x (order 1), 1 = 4x (order 2), 2 = 8x (order 3)
    std::array<std::unique_ptr<juce::dsp::Oversampling<float>>, 3> oversamplers;

    double baseSampleRate = 48000.0;
    int preparedChannels = 2;
    int lastOversamplingIndex = 1;
    TubeType lastTubeType = TubeType::EF86;
    int lastTopologyMode = 0;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedInGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> smoothedOutGain;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> switchFadeGain;

    std::atomic<float> atomicSatGlow { 0.0f };
    std::atomic<float> atomicPeakIn { 0.0f };
    std::atomic<float> atomicVp { 150.0f };
    std::atomic<float> atomicIpMa { 1.5f };
    std::atomic<float> atomicVg { -1.5f };
    std::atomic<float> atomicStageGainDb { 0.0f };
    std::atomic<bool> atomicGridActive { false };
    std::atomic<float> atomicHeaterVis { 1.0f };
    std::atomic<float> atomicBlueGlow { 0.0f };
};

} // namespace addatube
