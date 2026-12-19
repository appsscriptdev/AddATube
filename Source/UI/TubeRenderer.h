#pragma once

#include "TubeVisualSpec.h"
#include <juce_gui_basics/juce_gui_basics.h>

namespace addatube
{

class TubeRenderer : public juce::Component
{
public:
    TubeRenderer();

    void setTubeType(TubeType type);
    void updateTelemetry(float saturation01, float heaterLevel, float blueGlow01, float dtSeconds);

    void paint(juce::Graphics& g) override;
    void resized() override;

    // Exposed for Analyzer snapshot rendering
    void setInstantGlowForSnapshot(float sat01, float heater01, float blue01);

private:
    struct AnchorGeometry
    {
        juce::Rectangle<float> glassBounds;
        juce::Rectangle<float> baseBounds;
        juce::Path glassPath;
        juce::Point<float> topFilament;
        juce::Point<float> bottomFilament;
        juce::Point<float> centerCore;
        std::vector<juce::Point<float>> ventGlowPoints;
    };

    void rebuildStaticCache();
    AnchorGeometry computeGeometry(float width, float height) const;

    TubeType currentTube = TubeType::EF86;
    juce::Image staticCache;
    int cachedW = 0;
    int cachedH = 0;
    TubeType cachedTube = TubeType::Count;

    float smoothedSat = 0.0f;
    float smoothedHeater = 1.0f;
    float smoothedBlue = 0.0f;
};

} // namespace addatube
