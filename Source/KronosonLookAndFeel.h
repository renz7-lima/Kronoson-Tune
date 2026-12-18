#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

class KronosonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    static inline juce::Colour bgObsidian()  { return juce::Colour::fromRGB(18, 19, 22); }
    static inline juce::Colour panelDark()   { return juce::Colour::fromRGB(27, 29, 34); }
    static inline juce::Colour borderSubtle(){ return juce::Colour::fromRGB(45, 49, 58); }
    static inline juce::Colour amber()       { return juce::Colour::fromRGB(245, 158, 11); }
    static inline juce::Colour amberGlow()   { return juce::Colour::fromRGB(251, 191, 36); }
    static inline juce::Colour cyanSib()     { return juce::Colour::fromRGB(56, 189, 248); }
    static inline juce::Colour textMain()    { return juce::Colour::fromRGB(243, 244, 246); }
    static inline juce::Colour textMuted()   { return juce::Colour::fromRGB(156, 163, 175); }

    KronosonLookAndFeel()
    {
        setColour(juce::Slider::textBoxTextColourId, textMain());
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour::fromRGB(20, 22, 27));
        setColour(juce::ComboBox::backgroundColourId, panelDark());
        setColour(juce::ComboBox::outlineColourId, borderSubtle());
        setColour(juce::ComboBox::textColourId, textMain());
        setColour(juce::ComboBox::arrowColourId, amber());
        setColour(juce::PopupMenu::backgroundColourId, panelDark());
        setColour(juce::PopupMenu::highlightedBackgroundColourId, amber().withAlpha(0.25f));
        setColour(juce::PopupMenu::highlightedTextColourId, amberGlow());
        setColour(juce::PopupMenu::textColourId, textMain());
    }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        juce::ignoreUnused(slider);

        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(6.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float lineW = 3.5f;
        const float arcRadius = radius - lineW;
        const float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Background track arc
        juce::Path track;
        track.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(borderSubtle().brighter(0.2f));
        g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active amber arc
        if (sliderPos > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, toAngle, true);
            g.setColour(amber().withAlpha(0.22f));
            g.strokePath(valArc, juce::PathStrokeType(lineW + 3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(amber());
            g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Knob cap
        const float capR = arcRadius * 0.72f;
        g.setColour(juce::Colour::fromRGB(32, 35, 42));
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(borderSubtle());
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.0f);

        // Pointer tick
        juce::Path p;
        const float pointerLen = capR * 0.62f;
        p.addRoundedRectangle(-1.4f, -capR + 3.0f, 2.8f, pointerLen, 1.2f);
        p.applyTransform(juce::AffineTransform::rotation(toAngle).translated(cx, cy));
        g.setColour(amberGlow());
        g.fillPath(p);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        if (style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float trackH = 4.0f;
        const float startX = static_cast<float>(x) + 6.0f;
        const float endX = static_cast<float>(x + width) - 6.0f;
        const float clampedPos = juce::jlimit(startX, endX, sliderPos);

        g.setColour(borderSubtle().brighter(0.2f));
        g.fillRoundedRectangle(startX, cy - trackH * 0.5f, endX - startX, trackH, 2.0f);

        g.setColour(amber());
        g.fillRoundedRectangle(startX, cy - trackH * 0.5f, clampedPos - startX, trackH, 2.0f);

        g.setColour(amberGlow());
        g.fillEllipse(clampedPos - 6.0f, cy - 6.0f, 12.0f, 12.0f);
        g.setColour(bgObsidian());
        g.fillEllipse(clampedPos - 2.5f, cy - 2.5f, 5.0f, 5.0f);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isHovered, bool isDown) override
    {
        juce::ignoreUnused(isDown);
        const auto area = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool on = button.getToggleState();

        g.setColour(on ? amber().withAlpha(0.20f) : (isHovered ? panelDark().brighter(0.15f) : panelDark()));
        g.fillRoundedRectangle(area, 6.0f);
        g.setColour(on ? amber() : borderSubtle());
        g.drawRoundedRectangle(area, 6.0f, 1.2f);

        g.setColour(on ? amberGlow() : textMuted());
        g.setFont(12.5f);
        g.drawFittedText(button.getButtonText(), button.getLocalBounds(), juce::Justification::centred, 1);
    }
};
