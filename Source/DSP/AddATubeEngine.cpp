#include "AddATubeEngine.h"
#include <algorithm>
#include <cmath>

namespace addatube
{

namespace
{
inline int clampOsIndex(int idx) noexcept
{
    return std::clamp(idx, 0, 2);
}

inline int osFactorForIndex(int idx) noexcept
{
    switch (clampOsIndex(idx))
    {
        case 0: return 2;
        case 1: return 4;
        case 2: return 8;
        default: return 4;
    }
}
} // namespace

void AddATubeEngine::prepare(double sampleRate, int maxBlockSize, int numChannels)
{
    baseSampleRate = std::max(8000.0, sampleRate);
    preparedChannels = std::clamp(numChannels, 1, kMaxChannels);

    for (int i = 0; i < 3; ++i)
    {
        const size_t order = static_cast<size_t>(i + 1); // 1->2x, 2->4x, 3->8x
        oversamplers[static_cast<size_t>(i)] = std::make_unique<juce::dsp::Oversampling<float>>(
            static_cast<size_t>(preparedChannels),
            order,
            juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR,
            false);
        oversamplers[static_cast<size_t>(i)]->initProcessing(static_cast<size_t>(std::max(64, maxBlockSize)));
    }

    const int osFactor = osFactorForIndex(lastOversamplingIndex);
    for (int ch = 0; ch < kMaxChannels; ++ch)
        circuits[static_cast<size_t>(ch)].prepare(baseSampleRate * osFactor);

    hasBuiltTables = false;
    smoothedInGain.reset(baseSampleRate, 0.012);
    smoothedOutGain.reset(baseSampleRate, 0.012);
    switchFadeGain.reset(baseSampleRate, 0.015);
    switchFadeGain.setCurrentAndTargetValue(1.0f);
    reset();
}

void AddATubeEngine::reset()
{
    for (auto& os : oversamplers)
        if (os != nullptr)
            os->reset();

    for (auto& c : circuits)
        c.reset();

    atomicSatGlow.store(0.0f, std::memory_order_relaxed);
    atomicPeakIn.store(0.0f, std::memory_order_relaxed);
    atomicBlueGlow.store(0.0f, std::memory_order_relaxed);
}

int AddATubeEngine::getLatencySamples(int oversamplingIndex) const noexcept
{
    const auto& os = oversamplers[static_cast<size_t>(clampOsIndex(oversamplingIndex))];
    if (os == nullptr)
        return 0;
    return static_cast<int>(std::round(os->getLatencyInSamples()));
}

void AddATubeEngine::process(juce::AudioBuffer<float>& buffer,
                             const CircuitParams& params,
                             float inputGainDb,
                             float outputGainDb,
                             int oversamplingIndex)
{
    const int numSamples = buffer.getNumSamples();
    const int numChannels = std::min(buffer.getNumChannels(), preparedChannels);
    if (numSamples <= 0 || numChannels <= 0)
        return;

    const int osIdx = clampOsIndex(oversamplingIndex);
    if (osIdx != lastOversamplingIndex)
    {
        lastOversamplingIndex = osIdx;
        const int osFactor = osFactorForIndex(osIdx);
        for (int ch = 0; ch < kMaxChannels; ++ch)
            circuits[static_cast<size_t>(ch)].prepare(baseSampleRate * osFactor);
        if (oversamplers[static_cast<size_t>(osIdx)] != nullptr)
            oversamplers[static_cast<size_t>(osIdx)]->reset();
    }

    if (params.tubeType != lastTubeType || params.topologyMode != lastTopologyMode)
    {
        lastTubeType = params.tubeType;
        lastTopologyMode = params.topologyMode;
        switchFadeGain.setCurrentAndTargetValue(0.0f);
        switchFadeGain.setTargetValue(1.0f);
    }

    if (!hasBuiltTables || params != lastTableParams)
    {
        TubeCircuit tableBuilder;
        tableBuilder.prepare(baseSampleRate * osFactorForIndex(osIdx));
        tableBuilder.buildTables(params, sharedTables);
        lastTableParams = params;
        hasBuiltTables = true;
    }

    for (int ch = 0; ch < numChannels; ++ch)
        circuits[static_cast<size_t>(ch)].setParams(params, &sharedTables);

    const float targetIn = juce::Decibels::decibelsToGain(inputGainDb);
    const float targetOut = juce::Decibels::decibelsToGain(outputGainDb);
    smoothedInGain.setTargetValue(targetIn);
    smoothedOutGain.setTargetValue(targetOut);

    float blockPeakIn = 0.0f;

    // Apply input gain and track input peak before oversampling
    if (smoothedInGain.isSmoothing())
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float gIn = smoothedInGain.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* ptr = buffer.getWritePointer(ch);
                const float v = ptr[i] * gIn;
                ptr[i] = v;
                blockPeakIn = std::max(blockPeakIn, std::abs(v));
            }
        }
    }
    else
    {
        const float gIn = smoothedInGain.getCurrentValue();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* ptr = buffer.getWritePointer(ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float v = ptr[i] * gIn;
                ptr[i] = v;
                blockPeakIn = std::max(blockPeakIn, std::abs(v));
            }
        }
    }

    auto& os = oversamplers[static_cast<size_t>(osIdx)];
    double maxSat = 0.0;
    double maxGridI = 0.0;
    double maxBlue = 0.0;

    if (os != nullptr)
    {
        juce::dsp::AudioBlock<float> block(buffer.getArrayOfWritePointers(),
                                           static_cast<size_t>(numChannels),
                                           static_cast<size_t>(numSamples));
        auto osBlock = os->processSamplesUp(block);
        const size_t osSamples = osBlock.getNumSamples();

        for (int ch = 0; ch < numChannels; ++ch)
        {
            float* chData = osBlock.getChannelPointer(static_cast<size_t>(ch));
            auto& circuit = circuits[static_cast<size_t>(ch)];
            circuit.processBlock(chData, osSamples);
            maxSat = std::max(maxSat, circuit.getLastSaturation());
            maxGridI = std::max(maxGridI, circuit.getLastGridCurrent());
            maxBlue = std::max(maxBlue, circuit.getLastBlueGlow());
        }

        os->processSamplesDown(block);
    }

    // Apply output gain and clickless switch fade
    if (smoothedOutGain.isSmoothing() || switchFadeGain.isSmoothing())
    {
        for (int i = 0; i < numSamples; ++i)
        {
            const float gOut = smoothedOutGain.getNextValue() * switchFadeGain.getNextValue();
            for (int ch = 0; ch < numChannels; ++ch)
                buffer.getWritePointer(ch)[i] *= gOut;
        }
    }
    else
    {
        const float gOut = smoothedOutGain.getCurrentValue() * switchFadeGain.getCurrentValue();
        if (std::abs(gOut - 1.0f) > 1.0e-6f)
        {
            for (int ch = 0; ch < numChannels; ++ch)
            {
                float* ptr = buffer.getWritePointer(ch);
                for (int i = 0; i < numSamples; ++i)
                    ptr[i] *= gOut;
            }
        }
    }

    // Publish lock-free telemetry from channel 0
    const auto& op = circuits[0].getOperatingPoint();
    atomicSatGlow.store(static_cast<float>(maxSat), std::memory_order_relaxed);
    atomicPeakIn.store(blockPeakIn, std::memory_order_relaxed);
    atomicVp.store(static_cast<float>(op.vp0), std::memory_order_relaxed);
    atomicIpMa.store(static_cast<float>(op.ip0 * 1000.0), std::memory_order_relaxed);
    atomicVg.store(static_cast<float>(op.vg0), std::memory_order_relaxed);
    atomicStageGainDb.store(static_cast<float>(juce::Decibels::gainToDecibels(std::max(0.05, op.smallSignalGain))),
                            std::memory_order_relaxed);
    atomicGridActive.store(maxGridI > 2.0e-5, std::memory_order_relaxed);
    atomicHeaterVis.store(static_cast<float>(std::clamp(params.heater, 0.30, 1.20)), std::memory_order_relaxed);
    atomicBlueGlow.store(static_cast<float>(maxBlue), std::memory_order_relaxed);
}

TelemetrySnapshot AddATubeEngine::getTelemetry() const noexcept
{
    TelemetrySnapshot snap;
    snap.saturationGlow = atomicSatGlow.load(std::memory_order_relaxed);
    snap.peakInput = atomicPeakIn.load(std::memory_order_relaxed);
    snap.operatingVp = atomicVp.load(std::memory_order_relaxed);
    snap.operatingIp_mA = atomicIpMa.load(std::memory_order_relaxed);
    snap.operatingVg = atomicVg.load(std::memory_order_relaxed);
    snap.stageGainDb = atomicStageGainDb.load(std::memory_order_relaxed);
    snap.gridCurrentActive = atomicGridActive.load(std::memory_order_relaxed);
    snap.heaterVisualLevel = atomicHeaterVis.load(std::memory_order_relaxed);
    snap.blueGlowLevel = atomicBlueGlow.load(std::memory_order_relaxed);
    return snap;
}

void AddATubeEngine::sampleTransferCurve(float* outNormalizedY, int numPoints) const noexcept
{
    circuits[0].sampleTransferCurve(outNormalizedY, numPoints);
}

} // namespace addatube
