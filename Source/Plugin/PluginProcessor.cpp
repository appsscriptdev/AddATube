#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "../DSP/TubeDatabase.h"

namespace addatube
{

AddATubeProcessor::AddATubeProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "AddATubeState", params::createLayout())
{
    pTubeType          = apvts.getRawParameterValue(params::tubeType);
    pInputGain         = apvts.getRawParameterValue(params::inputGain);
    pOutputGain        = apvts.getRawParameterValue(params::outputGain);
    pTopologyMode      = apvts.getRawParameterValue(params::topologyMode);
    pPlateVoltage      = apvts.getRawParameterValue(params::plateVoltage);
    pBiasTrim          = apvts.getRawParameterValue(params::biasTrim);
    pLoadScale         = apvts.getRawParameterValue(params::loadScale);
    pCathodeBypass     = apvts.getRawParameterValue(params::cathodeBypass);
    pSupplySag         = apvts.getRawParameterValue(params::supplySag);
    pHeater            = apvts.getRawParameterValue(params::heater);
    pTransformerDrive  = apvts.getRawParameterValue(params::transformerDrive);
    pTransformerBypass = apvts.getRawParameterValue(params::transformerBypass);
    pQuadBias          = apvts.getRawParameterValue(params::quadBias);
    pOversampling      = apvts.getRawParameterValue(params::oversampling);
    pAutoGain          = apvts.getRawParameterValue(params::autoGain);

    apvts.addParameterListener(params::tubeType, this);
    apvts.addParameterListener(params::oversampling, this);
}

AddATubeProcessor::~AddATubeProcessor()
{
    cancelPendingUpdate();
    apvts.removeParameterListener(params::tubeType, this);
    apvts.removeParameterListener(params::oversampling, this);
}

void AddATubeProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    const int numCh = std::max(1, getTotalNumOutputChannels());
    engine.prepare(sampleRate, samplesPerBlock, numCh);
    updateLatency();
}

void AddATubeProcessor::releaseResources()
{
    engine.reset();
}

bool AddATubeProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto& mainOut = layouts.getMainOutputChannelSet();
    const auto& mainIn  = layouts.getMainInputChannelSet();
    if (mainOut != juce::AudioChannelSet::mono() && mainOut != juce::AudioChannelSet::stereo())
        return false;
    return mainOut == mainIn;
}

TubeType AddATubeProcessor::getCurrentTubeType() const noexcept
{
    const int idx = static_cast<int>(std::lround(pTubeType->load(std::memory_order_relaxed)));
    return static_cast<TubeType>(std::clamp(idx, 0, kNumTubes - 1));
}

CircuitParams AddATubeProcessor::getCurrentCircuitParams() const noexcept
{
    CircuitParams cp;
    cp.tubeType          = getCurrentTubeType();
    cp.topologyMode      = static_cast<int>(std::lround(pTopologyMode->load(std::memory_order_relaxed)));
    cp.plateVoltage      = static_cast<double>(pPlateVoltage->load(std::memory_order_relaxed));
    cp.biasTrim          = static_cast<double>(pBiasTrim->load(std::memory_order_relaxed));
    cp.loadScale         = static_cast<double>(pLoadScale->load(std::memory_order_relaxed));
    cp.cathodeBypass     = static_cast<double>(pCathodeBypass->load(std::memory_order_relaxed));
    cp.supplySag         = static_cast<double>(pSupplySag->load(std::memory_order_relaxed));
    cp.heater            = static_cast<double>(pHeater->load(std::memory_order_relaxed));
    cp.transformerDrive  = static_cast<double>(pTransformerDrive->load(std::memory_order_relaxed));
    cp.transformerBypass = pTransformerBypass->load(std::memory_order_relaxed) > 0.5f;
    cp.quadBias          = static_cast<double>(pQuadBias->load(std::memory_order_relaxed));
    cp.autoGain          = pAutoGain->load(std::memory_order_relaxed) > 0.5f;
    return cp;
}

void AddATubeProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const CircuitParams cp = getCurrentCircuitParams();
    const float inGainDb  = pInputGain->load(std::memory_order_relaxed);
    const float outGainDb = pOutputGain->load(std::memory_order_relaxed);
    const int osIdx       = static_cast<int>(std::lround(pOversampling->load(std::memory_order_relaxed)));

    engine.process(buffer, cp, inGainDb, outGainDb, osIdx);
}

void AddATubeProcessor::parameterChanged(const juce::String& parameterID, float)
{
    if (parameterID == params::tubeType)
    {
        if (!isLoadingState.load(std::memory_order_relaxed) && !isResettingTube.load(std::memory_order_relaxed))
            triggerAsyncUpdate();
    }
    else if (parameterID == params::oversampling)
    {
        updateLatency();
    }
}

void AddATubeProcessor::handleAsyncUpdate()
{
    if (!isLoadingState.load(std::memory_order_relaxed))
        resetCurrentTubeToOptimal();
}

void AddATubeProcessor::setParamNormalized(const char* paramId, float plainValue)
{
    if (auto* param = apvts.getParameter(paramId))
        param->setValueNotifyingHost(param->convertTo0to1(plainValue));
}

void AddATubeProcessor::resetCurrentTubeToOptimal()
{
    isResettingTube.store(true, std::memory_order_relaxed);
    const auto& spec = TubeDatabase::getSpec(getCurrentTubeType());

    setParamNormalized(params::topologyMode, static_cast<float>(spec.defaultTopologyMode));
    setParamNormalized(params::plateVoltage, static_cast<float>(spec.defaultBPlusV));
    setParamNormalized(params::biasTrim, static_cast<float>(spec.defaultBiasTrim));
    setParamNormalized(params::loadScale, 1.0f);
    setParamNormalized(params::cathodeBypass, static_cast<float>(spec.defaultCathodeBypass));
    setParamNormalized(params::supplySag, static_cast<float>(spec.defaultSupplySag));
    setParamNormalized(params::heater, static_cast<float>(spec.defaultHeater));
    setParamNormalized(params::transformerDrive, static_cast<float>(spec.defaultTransformerDrive));
    setParamNormalized(params::transformerBypass, spec.defaultTransformerBypass ? 1.0f : 0.0f);
    setParamNormalized(params::quadBias, static_cast<float>(spec.defaultQuadBias));

    isResettingTube.store(false, std::memory_order_relaxed);
}

void AddATubeProcessor::updateLatency()
{
    const int osIdx = static_cast<int>(std::lround(pOversampling->load(std::memory_order_relaxed)));
    const int lat = engine.getLatencySamples(osIdx);
    if (lat != lastReportedLatency.load(std::memory_order_relaxed))
    {
        lastReportedLatency.store(lat, std::memory_order_relaxed);
        setLatencySamples(lat);
    }
}

void AddATubeProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void AddATubeProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        isLoadingState.store(true, std::memory_order_relaxed);
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
        isLoadingState.store(false, std::memory_order_relaxed);
        updateLatency();
    }
}

juce::AudioProcessorEditor* AddATubeProcessor::createEditor()
{
    return new AddATubeEditor(*this);
}

} // namespace addatube

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new addatube::AddATubeProcessor();
}
