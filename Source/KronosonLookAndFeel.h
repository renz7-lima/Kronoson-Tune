#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <algorithm>
#include <cmath>
#include <functional>

struct KronosonPalette
{
    juce::Colour bg;
    juce::Colour card;
    juce::Colour cardAlt;
    juce::Colour border;
    juce::Colour accent;
    juce::Colour accentGlow;
    juce::Colour knobFace;
    juce::Colour track;
    juce::Colour text;
    juce::Colour textMuted;
    juce::Colour gridLine;
    juce::Colour rawCurve;
    juce::Colour sibColor;
    juce::Colour clipColor;
    juce::Colour thumb;

    static KronosonPalette dark()
    {
        return {
            juce::Colour::fromRGB(19, 21, 21),     // bg
            juce::Colour::fromRGB(26, 29, 29),     // card
            juce::Colour::fromRGB(33, 37, 37),     // cardAlt
            juce::Colour::fromRGB(46, 52, 51),     // border
            juce::Colour::fromRGB(90, 212, 180),   // accent (mint)
            juce::Colour::fromRGB(122, 228, 200),  // accentGlow
            juce::Colour::fromRGB(29, 33, 33),     // knobFace
            juce::Colour::fromRGB(46, 53, 52),     // track
            juce::Colour::fromRGB(240, 243, 242),  // text
            juce::Colour::fromRGB(142, 150, 148),  // textMuted
            juce::Colour::fromRGB(38, 44, 43),     // gridLine
            juce::Colour::fromRGB(108, 118, 116),  // rawCurve
            juce::Colour::fromRGB(56, 189, 248),   // sibColor
            juce::Colour::fromRGB(248, 113, 113),  // clipColor
            juce::Colour::fromRGB(242, 245, 244)   // thumb
        };
    }

    static KronosonPalette light()
    {
        return {
            juce::Colour::fromRGB(239, 239, 233),  // bg (warm stone)
            juce::Colour::fromRGB(248, 248, 244),  // card (paper white)
            juce::Colour::fromRGB(255, 255, 255),  // cardAlt
            juce::Colour::fromRGB(218, 218, 210),  // border
            juce::Colour::fromRGB(14, 138, 114),   // accent (emerald)
            juce::Colour::fromRGB(20, 160, 132),   // accentGlow
            juce::Colour::fromRGB(255, 255, 255),  // knobFace
            juce::Colour::fromRGB(218, 218, 210),  // track
            juce::Colour::fromRGB(26, 30, 29),     // text
            juce::Colour::fromRGB(108, 114, 110),  // textMuted
            juce::Colour::fromRGB(226, 226, 218),  // gridLine
            juce::Colour::fromRGB(130, 138, 134),  // rawCurve
            juce::Colour::fromRGB(2, 132, 199),    // sibColor
            juce::Colour::fromRGB(220, 38, 38),    // clipColor
            juce::Colour::fromRGB(26, 30, 29)      // thumb
        };
    }
};

class KronosonLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KronosonLookAndFeel()
    {
        fontName = pickCleanFont();
        setDarkMode(true);
    }

    void setDarkMode(bool isDark)
    {
        darkMode = isDark;
        pal = isDark ? KronosonPalette::dark() : KronosonPalette::light();

        setColour(juce::PopupMenu::backgroundColourId, pal.cardAlt);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, pal.accent.withAlpha(0.18f));
        setColour(juce::PopupMenu::highlightedTextColourId, pal.accent);
        setColour(juce::PopupMenu::textColourId, pal.text);

        setColour(juce::ComboBox::backgroundColourId, pal.cardAlt);
        setColour(juce::ComboBox::outlineColourId, pal.border);
        setColour(juce::ComboBox::textColourId, pal.text);
        setColour(juce::ComboBox::arrowColourId, pal.textMuted);

        setColour(juce::Label::textColourId, pal.text);
        setColour(juce::Label::textWhenEditingColourId, pal.text);
        setColour(juce::Label::backgroundWhenEditingColourId, pal.cardAlt);
        setColour(juce::Label::outlineWhenEditingColourId, pal.accent);
        setColour(juce::TextEditor::textColourId, pal.text);
        setColour(juce::TextEditor::backgroundColourId, pal.cardAlt);
        setColour(juce::TextEditor::outlineColourId, pal.accent);
        setColour(juce::TextEditor::highlightColourId, pal.accent.withAlpha(0.28f));
    }

    bool isDarkMode() const noexcept { return darkMode; }
    const KronosonPalette& palette() const noexcept { return pal; }

    juce::Font makeFont(float size, bool bold = false) const
    {
        return juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain).withName(fontName));
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override { return makeFont(12.0f, true); }
    juce::Font getPopupMenuFont() override { return makeFont(12.0f, false); }
    juce::Font getTextButtonFont(juce::TextButton&, int) override { return makeFont(12.0f, true); }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        juce::ignoreUnused(slider);

        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(8.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float lineW = 4.5f;
        const float arcR = radius - lineW * 0.5f;
        const float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

        // Background track arc
        juce::Path track;
        track.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(pal.track);
        g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active mint/emerald arc
        if (sliderPos > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, toAngle, true);
            g.setColour(pal.accent.withAlpha(darkMode ? 0.22f : 0.14f));
            g.strokePath(valArc, juce::PathStrokeType(lineW + 4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(pal.accent);
            g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Minimal inner cap
        const float capR = arcR * 0.78f;
        g.setColour(pal.knobFace);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(pal.border);
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.15f);

        // Sleek pointer line
        juce::Path p;
        p.addRoundedRectangle(-1.45f, -capR + 7.0f, 2.9f, capR * 0.44f, 1.4f);
        p.applyTransform(juce::AffineTransform::rotation(toAngle).translated(cx, cy));
        g.setColour(pal.text);
        g.fillPath(p);
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int width, int height,
                          float sliderPos, float minSliderPos, float maxSliderPos,
                          juce::Slider::SliderStyle style, juce::Slider& slider) override
    {
        juce::ignoreUnused(minSliderPos, maxSliderPos);

        if (style != juce::Slider::LinearHorizontal)
        {
            LookAndFeel_V4::drawLinearSlider(g, x, y, width, height, sliderPos, minSliderPos, maxSliderPos, style, slider);
            return;
        }

        const float cy = static_cast<float>(y) + static_cast<float>(height) * 0.5f;
        const float trackH = 3.2f;
        const float startX = static_cast<float>(x) + 6.0f;
        const float endX = static_cast<float>(x + width) - 6.0f;
        const float clampedPos = juce::jlimit(startX, endX, sliderPos);

        g.setColour(pal.track);
        g.fillRoundedRectangle(startX, cy - trackH * 0.5f, endX - startX, trackH, 1.6f);

        if (slider.getMinimum() < 0.0 && slider.getMaximum() > 0.0)
        {
            const double zeroProp = slider.valueToProportionOfLength(0.0);
            const float zeroX = startX + static_cast<float>(zeroProp) * (endX - startX);
            const float leftX = std::min(zeroX, clampedPos);
            const float rightX = std::max(zeroX, clampedPos);
            g.setColour(pal.accent);
            g.fillRoundedRectangle(leftX, cy - trackH * 0.5f, rightX - leftX, trackH, 1.6f);
        }
        else
        {
            g.setColour(pal.accent);
            g.fillRoundedRectangle(startX, cy - trackH * 0.5f, clampedPos - startX, trackH, 1.6f);
        }

        const float thumbR = slider.isMouseOverOrDragging() ? 5.6f : 4.8f;
        g.setColour(pal.thumb);
        g.fillEllipse(clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f);
        if (!darkMode)
        {
            g.setColour(pal.border);
            g.drawEllipse(clampedPos - thumbR, cy - thumbR, thumbR * 2.0f, thumbR * 2.0f, 0.8f);
        }
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int buttonX, int buttonY, int buttonW, int buttonH,
                      juce::ComboBox& box) override
    {
        juce::ignoreUnused(isButtonDown, buttonX, buttonY, buttonW, buttonH);

        const auto area = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.6f);
        g.setColour(box.isMouseOver() ? pal.cardAlt.brighter(darkMode ? 0.06f : -0.02f) : pal.cardAlt);
        g.fillRoundedRectangle(area, 7.0f);
        g.setColour(pal.border);
        g.drawRoundedRectangle(area, 7.0f, 1.0f);

        const auto prefix = box.getProperties().getWithDefault("prefix", juce::String()).toString();
        const int prefixW = static_cast<int>(box.getProperties().getWithDefault("prefixWidth", 0));
        if (prefix.isNotEmpty() && prefixW > 0)
        {
            g.setColour(pal.textMuted);
            g.setFont(makeFont(11.5f, false));
            g.drawText(prefix, 10, 0, prefixW, height, juce::Justification::centredLeft, false);
        }

        // Minimal chevron arrow
        const float ax = static_cast<float>(width) - 14.0f;
        const float ay = static_cast<float>(height) * 0.5f;
        juce::Path arrow;
        arrow.startNewSubPath(ax - 3.5f, ay - 1.5f);
        arrow.lineTo(ax, ay + 2.0f);
        arrow.lineTo(ax + 3.5f, ay - 1.5f);
        g.setColour(pal.textMuted);
        g.strokePath(arrow, juce::PathStrokeType(1.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        const int prefixW = static_cast<int>(box.getProperties().getWithDefault("prefixWidth", 0));
        const int leftPad = 10 + prefixW;
        const int rightPad = 22;
        label.setBounds(leftPad, 1, juce::jmax(10, box.getWidth() - leftPad - rightPad), box.getHeight() - 2);
        label.setFont(makeFont(12.0f, true));
        label.setJustificationType(juce::Justification::centredLeft);
        label.setColour(juce::Label::textColourId, pal.text);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool isHovered, bool isDown) override
    {
        juce::ignoreUnused(isDown);

        const auto area = button.getLocalBounds().toFloat().reduced(0.6f);
        const bool on = button.getToggleState();
        const auto kind = button.getProperties().getWithDefault("kind", juce::String()).toString();

        if (kind == "studio")
        {
            g.setColour(on ? pal.accent.withAlpha(darkMode ? 0.14f : 0.10f)
                           : (isHovered ? pal.cardAlt.brighter(0.05f) : pal.cardAlt));
            g.fillRoundedRectangle(area, 7.0f);
            g.setColour(on ? pal.accent.withAlpha(0.70f) : pal.border);
            g.drawRoundedRectangle(area, 7.0f, 1.0f);

            g.setColour(on ? pal.accent : pal.textMuted);
            g.setFont(makeFont(11.8f, true));
            g.drawText(on ? "Studio mode" : "Live mode", button.getLocalBounds(), juce::Justification::centred, false);
            return;
        }

        if (kind == "bypass")
        {
            g.setColour(on ? pal.clipColor.withAlpha(darkMode ? 0.22f : 0.14f)
                           : (isHovered ? pal.cardAlt.brighter(0.05f) : pal.cardAlt));
            g.fillRoundedRectangle(area, 7.0f);
            g.setColour(on ? pal.clipColor.withAlpha(0.85f) : pal.border);
            g.drawRoundedRectangle(area, 7.0f, 1.0f);

            g.setColour(on ? pal.clipColor : pal.text);
            g.setFont(makeFont(11.8f, true));
            g.drawText("Bypass", button.getLocalBounds(), juce::Justification::centred, false);
            return;
        }

        LookAndFeel_V4::drawToggleButton(g, button, isHovered, isDown);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& button,
                              const juce::Colour&, bool isHovered, bool isDown) override
    {
        juce::ignoreUnused(isDown);
        const auto area = button.getLocalBounds().toFloat().reduced(0.6f);
        const auto kind = button.getProperties().getWithDefault("kind", juce::String()).toString();

        g.setColour(isHovered ? pal.cardAlt.brighter(darkMode ? 0.08f : -0.02f) : pal.cardAlt);
        g.fillRoundedRectangle(area, 7.0f);
        g.setColour(pal.border);
        g.drawRoundedRectangle(area, 7.0f, 1.0f);

        if (kind == "theme")
        {
            const float cx = area.getCentreX();
            const float cy = area.getCentreY();
            g.setColour(darkMode ? pal.textMuted : pal.text);

            if (darkMode)
            {
                // Sun icon (click to switch to Light)
                g.drawEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.35f);
                for (int i = 0; i < 8; ++i)
                {
                    const float a = static_cast<float>(i) * 0.785398f;
                    g.drawLine(cx + std::cos(a) * 6.0f, cy + std::sin(a) * 6.0f,
                               cx + std::cos(a) * 7.8f, cy + std::sin(a) * 7.8f, 1.25f);
                }
            }
            else
            {
                // Crescent moon icon (click to switch to Dark)
                juce::Path moon;
                moon.addCentredArc(cx + 0.5f, cy, 6.0f, 6.0f, 0.0f, 0.55f, 5.73f, true);
                moon.addCentredArc(cx + 3.0f, cy - 1.2f, 4.9f, 4.9f, 0.0f, 5.65f, 0.75f, false);
                moon.closeSubPath();
                g.fillPath(moon);
            }
        }
        else if (kind == "advanced")
        {
            const bool open = static_cast<bool>(button.getProperties().getWithDefault("open", false));
            const float ax = 17.0f;
            const float ay = area.getCentreY();
            juce::Path chev;
            if (open)
            {
                chev.startNewSubPath(ax - 3.6f, ay + 1.8f);
                chev.lineTo(ax, ay - 2.0f);
                chev.lineTo(ax + 3.6f, ay + 1.8f);
            }
            else
            {
                chev.startNewSubPath(ax - 3.6f, ay - 1.8f);
                chev.lineTo(ax, ay + 2.0f);
                chev.lineTo(ax + 3.6f, ay - 1.8f);
            }
            g.setColour(open ? pal.accent : pal.textMuted);
            g.strokePath(chev, juce::PathStrokeType(1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            g.setColour(pal.text);
            g.setFont(makeFont(12.0f, true));
            g.drawText("Advanced", 28, 0, button.getWidth() - 34, button.getHeight(), juce::Justification::centredLeft, false);
        }
    }

    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override
    {
        // Custom vector drawing handled in drawButtonBackground for clean typography & icons
    }

private:
    static juce::String pickCleanFont()
    {
        const auto names = juce::Font::findAllTypefaceNames();
        for (const char* candidate : { "Inter", "Segoe UI", "Helvetica Neue", "Arial" })
        {
            if (names.contains(candidate))
                return candidate;
        }
        return juce::Font::getDefaultSansSerifFontName();
    }

    bool darkMode = true;
    KronosonPalette pal;
    juce::String fontName;
};

class ModernSliderRow : public juce::Component
{
public:
    ModernSliderRow(KronosonLookAndFeel& look, const juce::String& title,
                    const juce::String& valueSuffix, int numDecimals, double defaultVal)
        : lnf(look), suffix(valueSuffix), decimals(numDecimals), defaultValue(defaultVal)
    {
        nameLabel.setText(title, juce::dontSendNotification);
        nameLabel.setJustificationType(juce::Justification::centredLeft);
        addAndMakeVisible(nameLabel);

        valueLabel.setJustificationType(juce::Justification::centredRight);
        valueLabel.setEditable(false, true, false);
        valueLabel.onTextChange = [this]
        {
            auto raw = valueLabel.getText().retainCharacters("0123456789.-+");
            if (raw.isNotEmpty())
            {
                const double v = juce::jlimit(slider.getMinimum(), slider.getMaximum(), raw.getDoubleValue());
                slider.setValue(v, juce::sendNotificationSync);
            }
            refreshText();
        };
        addAndMakeVisible(valueLabel);

        slider.setSliderStyle(juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, defaultValue);
        slider.onValueChange = [this] { refreshText(); };
        addAndMakeVisible(slider);

        refreshTheme();
        refreshText();
    }

    void refreshTheme()
    {
        const auto& p = lnf.palette();
        nameLabel.setFont(lnf.makeFont(11.5f, false));
        nameLabel.setColour(juce::Label::textColourId, p.textMuted);

        valueLabel.setFont(lnf.makeFont(11.5f, true));
        valueLabel.setColour(juce::Label::textColourId, p.text);
        valueLabel.setColour(juce::Label::backgroundWhenEditingColourId, p.cardAlt);
        valueLabel.setColour(juce::Label::textWhenEditingColourId, p.text);
        valueLabel.setColour(juce::Label::outlineWhenEditingColourId, p.accent);
        repaint();
    }

    void refreshText()
    {
        double v = slider.getValue();
        if (std::abs(v) < 0.05 && decimals > 0)
            v = 0.0;
        juce::String s = (decimals == 0) ? juce::String(static_cast<int>(std::lround(v)))
                                         : juce::String(v, decimals);
        if (slider.getMinimum() < 0.0 && v > 0.0 && decimals > 0)
            s = "+" + s;
        valueLabel.setText(s + suffix, juce::dontSendNotification);
    }

    void resized() override
    {
        nameLabel.setBounds(0, 0, getWidth() - 62, 15);
        valueLabel.setBounds(getWidth() - 64, 0, 64, 15);
        slider.setBounds(0, 15, getWidth(), getHeight() - 15);
    }

    juce::Slider slider;

private:
    KronosonLookAndFeel& lnf;
    juce::Label nameLabel, valueLabel;
    juce::String suffix;
    int decimals = 0;
    double defaultValue = 0.0;
};

class LevelMeterFader : public juce::Component
{
public:
    std::function<void()> onClearClip;

    LevelMeterFader(KronosonLookAndFeel& look, const juce::String& labelText, bool putRailOnRight)
        : lnf(look), railOnRight(putRailOnRight)
    {
        nameLabel.setText(labelText, juce::dontSendNotification);
        nameLabel.setJustificationType(juce::Justification::centred);
        addAndMakeVisible(nameLabel);

        valueLabel.setJustificationType(juce::Justification::centred);
        valueLabel.setEditable(false, true, false);
        valueLabel.onTextChange = [this]
        {
            auto raw = valueLabel.getText().retainCharacters("0123456789.-+");
            if (raw.isNotEmpty())
            {
                const double v = juce::jlimit(slider.getMinimum(), slider.getMaximum(), raw.getDoubleValue());
                slider.setValue(v, juce::sendNotificationSync);
            }
            refreshValueText();
        };
        addAndMakeVisible(valueLabel);

        slider.setSliderStyle(juce::Slider::LinearVertical);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setSliderSnapsToMousePosition(false);
        slider.setScrollWheelEnabled(true);
        slider.setDoubleClickReturnValue(true, 0.0);
        slider.setMouseCursor(juce::MouseCursor::UpDownResizeCursor);
        slider.onValueChange = [this]
        {
            refreshValueText();
            repaint();
        };
        addAndMakeVisible(slider);

        refreshTheme();
        refreshValueText();
    }

    void refreshTheme()
    {
        const auto& p = lnf.palette();
        nameLabel.setFont(lnf.makeFont(10.5f, false));
        nameLabel.setColour(juce::Label::textColourId, p.textMuted);

        valueLabel.setFont(lnf.makeFont(11.0f, true));
        valueLabel.setColour(juce::Label::textColourId, p.text);
        valueLabel.setColour(juce::Label::backgroundWhenEditingColourId, p.cardAlt);
        valueLabel.setColour(juce::Label::textWhenEditingColourId, p.text);
        valueLabel.setColour(juce::Label::outlineWhenEditingColourId, p.accent);
        repaint();
    }

    void refreshValueText()
    {
        double v = slider.getValue();
        if (std::abs(v) < 0.05)
            v = 0.0;
        juce::String s = juce::String(v, 1);
        if (v > 0.0)
            s = "+" + s;
        valueLabel.setText(s, juce::dontSendNotification);
    }

    void setLevel(float linearPeak, bool isClipped)
    {
        const float db = (linearPeak > 0.0001f) ? (20.0f * std::log10(linearPeak)) : -60.0f;
        const float clamped = juce::jlimit(-60.0f, 3.0f, db);

        if (clamped >= peakDb)
            peakDb = clamped;
        else
            peakDb = std::max(clamped, peakDb - 1.9f);

        if (clamped >= holdDb)
        {
            holdDb = clamped;
            holdFrames = 24;
        }
        else if (holdFrames > 0)
        {
            --holdFrames;
        }
        else
        {
            holdDb = std::max(clamped, holdDb - 1.1f);
        }

        clipped = isClipped;
        repaint();
    }

    static float gainYForNormalized(float norm, float topY, float trackH) noexcept
    {
        return topY + trackH * (1.0f - juce::jlimit(0.0f, 1.0f, norm));
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.y <= 12 && onClearClip)
            onClearClip();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& p = lnf.palette();

        const float meterX = railOnRight ? 3.0f : 25.0f;
        const float meterW = 16.0f;
        const float barTop = 12.0f;
        const float barH = 172.0f;

        const float railCenterX = railOnRight ? 34.0f : 10.0f;

        // Top Clip LED indicator (click to clear)
        g.setColour(clipped ? p.clipColor : p.track);
        g.fillRoundedRectangle(meterX, 2.0f, meterW, 6.0f, 2.5f);

        // Live Audio Meter track (-60..0 dBFS)
        const juce::Rectangle<float> meterRect(meterX, barTop, meterW, barH);
        g.setColour(p.track);
        g.fillRoundedRectangle(meterRect, 4.0f);

        const float fillNorm = juce::jlimit(0.0f, 1.0f, (peakDb + 60.0f) / 60.0f);
        if (fillNorm > 0.005f)
        {
            const float fh = barH * fillNorm;
            const juce::Rectangle<float> fillRect(meterX, barTop + barH - fh, meterW, fh);
            g.setColour(peakDb > -0.2f ? p.clipColor : p.accent);
            g.fillRoundedRectangle(fillRect, 4.0f);
        }

        // Peak-hold hairline
        const float holdNorm = juce::jlimit(0.0f, 1.0f, (holdDb + 60.0f) / 60.0f);
        if (holdNorm > 0.02f)
        {
            const float hy = barTop + barH * (1.0f - holdNorm);
            g.setColour(holdDb > -0.2f ? p.clipColor : p.text.withAlpha(0.75f));
            g.fillRoundedRectangle(meterX, hy - 0.8f, meterW, 1.6f, 0.8f);
        }

        // Dedicated Gain Fader Rail (-24..+12 dB, linear)
        g.setColour(p.track);
        g.fillRoundedRectangle(railCenterX - 1.5f, barTop, 3.0f, barH, 1.5f);

        const double minG = slider.getMinimum();
        const double maxG = slider.getMaximum();
        const double span = juce::jmax(1.0, maxG - minG);
        const float zeroNorm = static_cast<float>((0.0 - minG) / span);
        const float valNorm  = static_cast<float>((slider.getValue() - minG) / span);

        const float zeroY = gainYForNormalized(zeroNorm, barTop, barH);
        const float thumbY = gainYForNormalized(valNorm, barTop, barH);

        // Unity 0 dB tick mark
        g.setColour(p.textMuted.withAlpha(0.75f));
        g.fillRect(railCenterX - 5.5f, zeroY - 0.6f, 11.0f, 1.2f);

        // Active delta bar from unity 0 dB to current gain
        if (std::abs(slider.getValue()) > 0.05)
        {
            const float topSeg = std::min(zeroY, thumbY);
            const float hSeg = std::abs(thumbY - zeroY);
            g.setColour(p.accent);
            g.fillRoundedRectangle(railCenterX - 1.5f, topSeg, 3.0f, hSeg, 1.5f);
        }

        // Crisp draggable thumb pill
        const bool active = slider.isMouseOverOrDragging();
        const float tw = active ? 13.0f : 11.0f;
        const float th = active ? 6.0f : 5.0f;
        g.setColour(active ? p.accentGlow : p.thumb);
        g.fillRoundedRectangle(railCenterX - tw * 0.5f, thumbY - th * 0.5f, tw, th, 2.0f);
        if (!lnf.isDarkMode())
        {
            g.setColour(p.border);
            g.drawRoundedRectangle(railCenterX - tw * 0.5f, thumbY - th * 0.5f, tw, th, 2.0f, 0.8f);
        }
    }

    void resized() override
    {
        slider.setBounds(0, 12, getWidth(), 172);
        nameLabel.setBounds(0, 192, getWidth(), 14);
        valueLabel.setBounds(0, 207, getWidth(), 18);
    }

    struct InvisibleSlider : public juce::Slider
    {
        void paint(juce::Graphics&) override {}
    };

    InvisibleSlider slider;

private:
    KronosonLookAndFeel& lnf;
    juce::Label nameLabel, valueLabel;
    bool railOnRight = true;
    float peakDb = -60.0f;
    float holdDb = -60.0f;
    int holdFrames = 0;
    bool clipped = false;
};
