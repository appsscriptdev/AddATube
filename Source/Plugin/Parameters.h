#pragma once

#include "../DSP/TubeDatabase.h"
#include <juce_audio_processors/juce_audio_processors.h>

namespace addatube::params
{

inline constexpr const char* tubeType         = "tubeType";
inline constexpr const char* inputGain        = "inputGain";
inline constexpr const char* outputGain       = "outputGain";

inline constexpr const char* topologyMode     = "topologyMode";
inline constexpr const char* plateVoltage     = "plateVoltage";
inline constexpr const char* biasTrim         = "biasTrim";
inline constexpr const char* loadScale        = "loadScale";
inline constexpr const char* cathodeBypass    = "cathodeBypass";
inline constexpr const char* supplySag        = "supplySag";
inline constexpr const char* heater           = "heater";
inline constexpr const char* transformerDrive = "transformerDrive";
inline constexpr const char* transformerBypass= "transformerBypass";
inline constexpr const char* quadBias         = "quadBias";
inline constexpr const char* oversampling     = "oversampling";
inline constexpr const char* autoGain         = "autoGain";

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    juce::StringArray tubeNames;
    for (const auto& spec : TubeDatabase::getAll())
        tubeNames.add(juce::String(spec.name) + "  (" + spec.subtitle + ")");

    const auto& ef86 = TubeDatabase::getSpec(TubeType::EF86);

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { tubeType, 1 }, "Tube", tubeNames, 0));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { inputGain, 1 }, "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 36.0f, 0.05f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { outputGain, 1 }, "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.05f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { topologyMode, 1 }, "Topology Mode",
        juce::StringArray { "Mode 1 (Optimal)", "Mode 2 (Alt)", "Mode 3 (Alt)" },
        ef86.defaultTopologyMode));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { plateVoltage, 1 }, "Plate Voltage (B+)",
        juce::NormalisableRange<float>(24.0f, 450.0f, 1.0f), static_cast<float>(ef86.defaultBPlusV),
        juce::AudioParameterFloatAttributes().withLabel("V")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { biasTrim, 1 }, "Bias Trim",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), static_cast<float>(ef86.defaultBiasTrim)));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { loadScale, 1 }, "Plate Load Scale",
        juce::NormalisableRange<float>(0.25f, 4.0f, 0.01f, 0.5f), 1.0f,
        juce::AudioParameterFloatAttributes().withLabel("x")));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { cathodeBypass, 1 }, "Cathode Bypass",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), static_cast<float>(ef86.defaultCathodeBypass)));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { supplySag, 1 }, "Supply Sag",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), static_cast<float>(ef86.defaultSupplySag)));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { heater, 1 }, "Heater",
        juce::NormalisableRange<float>(0.30f, 1.20f, 0.01f), static_cast<float>(ef86.defaultHeater)));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { transformerDrive, 1 }, "Transformer Iron",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), static_cast<float>(ef86.defaultTransformerDrive)));

    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { transformerBypass, 1 }, "Transformer Bypass", ef86.defaultTransformerBypass));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID { quadBias, 1 }, "Quad Grid Bias",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.01f), static_cast<float>(ef86.defaultQuadBias)));

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID { oversampling, 1 }, "Oversampling",
        juce::StringArray { "2x", "4x", "8x" }, 1)); // Default 4x

    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID { autoGain, 1 }, "Auto-Gain", true));

    return { p.begin(), p.end() };
}

} // namespace addatube::params
