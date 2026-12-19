#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include <array>
#include <algorithm>
#include <cmath>

namespace addatube
{

class TransferCurveView : public juce::Component
{
public:
    static constexpr int kNumPoints = 81;

    TransferCurveView()
    {
        for (int i = 0; i < kNumPoints; ++i)
        {
            const float x = -2.2f + 4.4f * (static_cast<float>(i) / static_cast<float>(kNumPoints - 1));
            curveY[static_cast<size_t>(i)] = x;
        }
    }

    void updateCurve(const float* yValues, float peakInputNorm)
    {
        if (yValues != nullptr)
        {
            for (int i = 0; i < kNumPoints; ++i)
                curveY[static_cast<size_t>(i)] = yValues[i];
        }
        liveExcursion = std::clamp(peakInputNorm, 0.0f, 2.2f);
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto b = getLocalBounds().toFloat().reduced(1.0f);
        g.setColour(juce::Colour(0xff08090b));
        g.fillRoundedRectangle(b, 6.0f);
        g.setColour(juce::Colour(0xff22242b));
        g.drawRoundedRectangle(b, 6.0f, 1.0f);

        const float cx = b.getCentreX();
        const float cy = b.getCentreY();
        const float halfW = b.getWidth() * 0.45f;
        const float halfH = b.getHeight() * 0.42f;

        // Axes & linear unity reference
        g.setColour(juce::Colour(0x22ffffff));
        g.drawLine(b.getX() + 6.0f, cy, b.getRight() - 6.0f, cy, 0.8f);
        g.drawLine(cx, b.getY() + 6.0f, cx, b.getBottom() - 6.0f, 0.8f);

        g.setColour(juce::Colour(0x24ffffff));
        const float diagX0 = cx - halfW * (1.8f / 2.2f);
        const float diagY0 = cy + halfH * (1.8f / 2.2f);
        const float diagX1 = cx + halfW * (1.8f / 2.2f);
        const float diagY1 = cy - halfH * (1.8f / 2.2f);
        g.drawLine(diagX0, diagY0, diagX1, diagY1, 0.8f);

        // Actual circuit transfer curve
        juce::Path p;
        for (int i = 0; i < kNumPoints; ++i)
        {
            const float xNorm = -2.2f + 4.4f * (static_cast<float>(i) / static_cast<float>(kNumPoints - 1));
            const float yNorm = std::clamp(curveY[static_cast<size_t>(i)], -2.2f, 2.2f);
            const float px = cx + (xNorm / 2.2f) * halfW;
            const float py = cy - (yNorm / 2.2f) * halfH;
            if (i == 0)
                p.startNewSubPath(px, py);
            else
                p.lineTo(px, py);
        }

        g.setColour(juce::Colour(0xffff9a38));
        g.strokePath(p, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Live excursion dot
        if (liveExcursion > 0.01f)
        {
            const float idxF = ((liveExcursion + 2.2f) / 4.4f) * static_cast<float>(kNumPoints - 1);
            const int idx = std::clamp(static_cast<int>(std::lround(idxF)), 0, kNumPoints - 1);
            const float yNorm = std::clamp(curveY[static_cast<size_t>(idx)], -2.2f, 2.2f);
            const float px = cx + (liveExcursion / 2.2f) * halfW;
            const float py = cy - (yNorm / 2.2f) * halfH;
            g.setColour(juce::Colour(0xffffd27a));
            g.fillEllipse(px - 3.5f, py - 3.5f, 7.0f, 7.0f);
        }

        g.setColour(juce::Colour(0x66ffffff));
        g.setFont(juce::Font(juce::FontOptions(9.5f)));
        g.drawText("TRANSFER CURVE", b.reduced(6.0f, 3.0f), juce::Justification::topLeft, false);
    }

private:
    std::array<float, kNumPoints> curveY {};
    float liveExcursion = 0.0f;
};

} // namespace addatube
