#include "AddATubeLookAndFeel.h"

namespace addatube
{

AddATubeLookAndFeel::AddATubeLookAndFeel()
{
    setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff0f1013));
    setColour(juce::ComboBox::textColourId, juce::Colour(0xffe8e4dc));
    setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff282b32));
    setColour(juce::ComboBox::arrowColourId, juce::Colour(0xffff9a38));

    setColour(juce::PopupMenu::backgroundColourId, juce::Colour(0xff0d0e11));
    setColour(juce::PopupMenu::textColourId, juce::Colour(0xffdcd8d0));
    setColour(juce::PopupMenu::highlightedBackgroundColourId, juce::Colour(0xff2a1c10));
    setColour(juce::PopupMenu::highlightedTextColourId, juce::Colour(0xffffb648));

    setColour(juce::TextButton::buttonColourId, juce::Colour(0xff141519));
    setColour(juce::TextButton::textColourOffId, juce::Colour(0xffc9c5bc));
    setColour(juce::TextButton::textColourOnId, juce::Colour(0xffffb648));
}

void AddATubeLookAndFeel::drawRotarySlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float rotaryStartAngle,
                                           float rotaryEndAngle,
                                           juce::Slider& slider)
{
    const float radius = static_cast<float>(juce::jmin(width, height)) * 0.42f;
    const float cx = static_cast<float>(x) + static_cast<float>(width) * 0.5f;
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    // Outer track arc
    const float arcR = radius + 5.0f;
    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
    g.setColour(juce::Colour(0xff202228));
    g.strokePath(bgArc, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Active amber arc
    if (slider.isEnabled())
    {
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, angle, true);
        g.setColour(juce::Colour(0xffff922b));
        g.strokePath(valArc, juce::PathStrokeType(2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Brushed dark metal knob body
    juce::ColourGradient knobGrad(juce::Colour(0xff2a2c32), cx - radius * 0.5f, cy - radius * 0.5f,
                                  juce::Colour(0xff0c0d10), cx + radius * 0.8f, cy + radius * 0.8f, true);
    g.setGradientFill(knobGrad);
    g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

    g.setColour(juce::Colour(0x30ffffff));
    g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 1.0f);

    // Inner chamfer
    const float innerR = radius * 0.80f;
    g.setColour(juce::Colour(0xff141519));
    g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);

    // Pointer indicator line
    juce::Path ptr;
    ptr.addRoundedRectangle(-1.3f, -radius * 0.86f, 2.6f, radius * 0.42f, 1.2f);
    ptr.applyTransform(juce::AffineTransform::rotation(angle).translated(cx, cy));
    g.setColour(slider.isEnabled() ? juce::Colour(0xffffb648) : juce::Colour(0xff555860));
    g.fillPath(ptr);
}

void AddATubeLookAndFeel::drawLinearSlider(juce::Graphics& g,
                                           int x, int y, int width, int height,
                                           float sliderPos,
                                           float minSliderPos,
                                           float maxSliderPos,
                                           const juce::Slider::SliderStyle style,
                                           juce::Slider& slider)
{
    juce::ignoreUnused(minSliderPos, maxSliderPos, style);
    const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
    const float left = static_cast<float>(x) + 4.0f;
    const float right = static_cast<float>(x + width) - 4.0f;
    const float pos = std::clamp(sliderPos, left, right);

    const float alpha = slider.isEnabled() ? 1.0f : 0.35f;

    g.setColour(juce::Colour(0xff23252c).withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(left, cy - 2.0f, right - left, 4.0f, 2.0f);

    g.setColour(juce::Colour(0xffff922b).withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(left, cy - 2.0f, pos - left, 4.0f, 2.0f);

    g.setColour(juce::Colour(0xfff0ece4).withMultipliedAlpha(alpha));
    g.fillEllipse(pos - 5.5f, cy - 5.5f, 11.0f, 11.0f);
    g.setColour(juce::Colour(0xff0b0c0e));
    g.drawEllipse(pos - 5.5f, cy - 5.5f, 11.0f, 11.0f, 1.0f);
}

void AddATubeLookAndFeel::drawComboBox(juce::Graphics& g,
                                       int width, int height,
                                       bool isButtonDown,
                                       int buttonX, int buttonY, int buttonW, int buttonH,
                                       juce::ComboBox& box)
{
    juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH);
    const auto bounds = juce::Rectangle<float>(0.5f, 0.5f, static_cast<float>(width) - 1.0f, static_cast<float>(height) - 1.0f);

    g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
    g.fillRoundedRectangle(bounds, 6.0f);
    g.setColour(box.findColour(juce::ComboBox::outlineColourId));
    g.drawRoundedRectangle(bounds, 6.0f, 1.0f);

    // Subtle chevron arrow
    const float ax = static_cast<float>(width) - 16.0f;
    const float ay = static_cast<float>(height) * 0.5f;
    juce::Path arrow;
    arrow.startNewSubPath(ax - 4.0f, ay - 2.0f);
    arrow.lineTo(ax, ay + 2.5f);
    arrow.lineTo(ax + 4.0f, ay - 2.0f);
    g.setColour(box.findColour(juce::ComboBox::arrowColourId));
    g.strokePath(arrow, juce::PathStrokeType(1.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

void AddATubeLookAndFeel::drawPopupMenuBackground(juce::Graphics& g, int width, int height)
{
    g.fillAll(juce::Colour(0xff0d0e11));
    g.setColour(juce::Colour(0xff2a2d34));
    g.drawRect(0, 0, width, height, 1);
}

void AddATubeLookAndFeel::drawToggleButton(juce::Graphics& g,
                                           juce::ToggleButton& button,
                                           bool shouldDrawButtonAsHighlighted,
                                           bool shouldDrawButtonAsDown)
{
    juce::ignoreUnused(shouldDrawButtonAsHighlighted, shouldDrawButtonAsDown);
    const bool on = button.getToggleState();
    const float alpha = button.isEnabled() ? 1.0f : 0.35f;
    const float boxS = 14.0f;
    const float by = (static_cast<float>(button.getHeight()) - boxS) * 0.5f;

    juce::Rectangle<float> box(2.0f, by, boxS, boxS);
    g.setColour(on ? juce::Colour(0xffff922b).withMultipliedAlpha(alpha)
                   : juce::Colour(0xff1b1d22).withMultipliedAlpha(alpha));
    g.fillRoundedRectangle(box, 3.5f);
    g.setColour(juce::Colour(0xff383c45).withMultipliedAlpha(alpha));
    g.drawRoundedRectangle(box, 3.5f, 1.0f);

    if (on)
    {
        juce::Path chk;
        chk.startNewSubPath(box.getX() + 3.2f, box.getCentreY());
        chk.lineTo(box.getX() + 5.8f, box.getBottom() - 3.5f);
        chk.lineTo(box.getRight() - 3.0f, box.getY() + 3.5f);
        g.setColour(juce::Colour(0xff0b0b0c));
        g.strokePath(chk, juce::PathStrokeType(1.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    g.setColour(juce::Colour(0xffd2cec5).withMultipliedAlpha(alpha));
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText(button.getButtonText(),
               22, 0, button.getWidth() - 24, button.getHeight(),
               juce::Justification::centredLeft, true);
}

} // namespace addatube
