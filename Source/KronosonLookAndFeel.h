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
    juce::Colour snapColor;
    juce::Colour knobFace;
    juce::Colour knobRim;
    juce::Colour track;
    juce::Colour text;
    juce::Colour textMuted;
    juce::Colour gridLine;
    juce::Colour rawCurve;
    juce::Colour sibColor;
    juce::Colour clipColor;
    juce::Colour thumb;
    juce::Colour waveFill;
    juce::Colour waveStroke;
    juce::Colour capsuleBg;
    juce::Colour capsuleBorder;

    static KronosonPalette dark()
    {
        return {
            juce::Colour::fromRGB(19, 21, 21),           // bg
            juce::Colour::fromRGB(26, 29, 29),           // card
            juce::Colour::fromRGB(33, 37, 37),           // cardAlt
            juce::Colour::fromRGB(46, 52, 51),           // border
            juce::Colour::fromRGB(90, 212, 180),         // accent (mint)
            juce::Colour::fromRGB(124, 232, 204),        // accentGlow
            juce::Colour::fromRGB(245, 158, 11),         // snapColor (amber hard-tune)
            juce::Colour::fromRGB(29, 33, 33),           // knobFace
            juce::Colour::fromRGB(58, 66, 65),           // knobRim
            juce::Colour::fromRGB(46, 53, 52),           // track
            juce::Colour::fromRGB(240, 243, 242),        // text
            juce::Colour::fromRGB(142, 150, 148),        // textMuted
            juce::Colour::fromRGB(38, 44, 43),           // gridLine
            juce::Colour::fromRGB(116, 128, 126),        // rawCurve
            juce::Colour::fromRGB(56, 189, 248),         // sibColor
            juce::Colour::fromRGB(248, 113, 113),        // clipColor
            juce::Colour::fromRGB(242, 245, 244),        // thumb
            juce::Colour::fromRGBA(90, 212, 180, 24),    // waveFill
            juce::Colour::fromRGBA(90, 212, 180, 56),    // waveStroke
            juce::Colour::fromRGBA(22, 25, 26, 228),     // capsuleBg
            juce::Colour::fromRGBA(82, 94, 92, 185)      // capsuleBorder
        };
    }

    static KronosonPalette light()
    {
        return {
            juce::Colour::fromRGB(239, 239, 233),        // bg (warm stone)
            juce::Colour::fromRGB(248, 248, 244),        // card (paper white)
            juce::Colour::fromRGB(255, 255, 255),        // cardAlt
            juce::Colour::fromRGB(216, 216, 208),        // border
            juce::Colour::fromRGB(14, 138, 114),         // accent (emerald)
            juce::Colour::fromRGB(20, 162, 134),         // accentGlow
            juce::Colour::fromRGB(217, 119, 6),          // snapColor (amber hard-tune)
            juce::Colour::fromRGB(255, 255, 255),        // knobFace
            juce::Colour::fromRGB(198, 200, 192),        // knobRim
            juce::Colour::fromRGB(216, 216, 208),        // track
            juce::Colour::fromRGB(26, 30, 29),           // text
            juce::Colour::fromRGB(106, 112, 108),        // textMuted
            juce::Colour::fromRGB(224, 224, 216),        // gridLine
            juce::Colour::fromRGB(122, 130, 126),        // rawCurve
            juce::Colour::fromRGB(2, 132, 199),          // sibColor
            juce::Colour::fromRGB(220, 38, 38),          // clipColor
            juce::Colour::fromRGB(26, 30, 29),           // thumb
            juce::Colour::fromRGBA(14, 138, 114, 22),    // waveFill
            juce::Colour::fromRGBA(14, 138, 114, 58),    // waveStroke
            juce::Colour::fromRGBA(252, 252, 249, 232),  // capsuleBg
            juce::Colour::fromRGBA(182, 184, 174, 200)   // capsuleBorder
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

        setColour(juce::TooltipWindow::backgroundColourId, pal.cardAlt);
        setColour(juce::TooltipWindow::textColourId, pal.text);
        setColour(juce::TooltipWindow::outlineColourId, pal.border);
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
        const bool isCompact = static_cast<bool>(slider.getProperties().getWithDefault("compact", false));
        const bool isBipolar = static_cast<bool>(slider.getProperties().getWithDefault("bipolar", false));

        const auto bounds = juce::Rectangle<int>(x, y, width, height).toFloat().reduced(isCompact ? 3.5f : 8.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float lineW = isCompact ? 3.0f : 4.5f;
        const float arcR = radius - lineW * 0.5f;
        const float toAngle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const float midAngle = 0.5f * (rotaryStartAngle + rotaryEndAngle);

        // Background track arc
        juce::Path track;
        track.addCentredArc(cx, cy, arcR, arcR, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(pal.track);
        g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active arc (supports bipolar knobs such as Detune & Sibilant Balance)
        const bool drawActive = isBipolar
            ? (std::abs(sliderPos - 0.5f) > 0.008f)
            : (sliderPos > 0.002f);

        if (drawActive)
        {
            const float aStart = isBipolar ? std::min(midAngle, toAngle) : rotaryStartAngle;
            const float aEnd   = isBipolar ? std::max(midAngle, toAngle) : toAngle;

            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcR, arcR, 0.0f, aStart, aEnd, true);
            g.setColour(pal.accent.withAlpha(darkMode ? 0.22f : 0.14f));
            g.strokePath(valArc, juce::PathStrokeType(lineW + (isCompact ? 2.6f : 4.2f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(pal.accent);
            g.strokePath(valArc, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Center notch for bipolar knobs
        if (isBipolar)
        {
            const float notchX = cx + std::sin(midAngle) * (arcR + 1.5f);
            const float notchY = cy - std::cos(midAngle) * (arcR + 1.5f);
            g.setColour(pal.textMuted.withAlpha(0.75f));
            g.fillEllipse(notchX - 1.3f, notchY - 1.3f, 2.6f, 2.6f);
        }

        // Inner cap
        const float capR = arcR * (isCompact ? 0.74f : 0.78f);
        g.setColour(pal.knobFace);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour(slider.isMouseOverOrDragging() ? pal.accent.withAlpha(0.55f) : pal.border);
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, isCompact ? 1.0f : 1.15f);

        // Pointer indicator
        juce::Path ptr;
        const float pw = isCompact ? 2.1f : 2.9f;
        const float ph = isCompact ? (capR * 0.50f) : (capR * 0.44f);
        const float topOff = isCompact ? 3.5f : 7.0f;
        ptr.addRoundedRectangle(-pw * 0.5f, -capR + topOff, pw, ph, pw * 0.5f);
        ptr.applyTransform(juce::AffineTransform::rotation(toAngle).translated(cx, cy));
        g.setColour(pal.text);
        g.fillPath(ptr);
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

            // Subtle zero center reference tick
            g.setColour(pal.textMuted.withAlpha(0.65f));
            g.fillRect(zeroX - 0.6f, cy - 4.2f, 1.2f, 8.4f);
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
            g.setColour(on ? pal.accent.withAlpha(0.72f) : pal.border);
            g.drawRoundedRectangle(area, 7.0f, 1.0f);

            g.setColour(on ? pal.accent : pal.textMuted);
            g.setFont(makeFont(11.6f, true));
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
            g.setFont(makeFont(11.6f, true));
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

        const auto baseBg = isHovered ? pal.cardAlt.brighter(darkMode ? 0.08f : -0.02f) : pal.cardAlt;
        g.setColour(baseBg);
        g.fillRoundedRectangle(area, 7.0f);
        g.setColour(isHovered && kind == "maximize" ? pal.accent.withAlpha(0.65f) : pal.border);
        g.drawRoundedRectangle(area, 7.0f, 1.0f);

        const float cx = area.getCentreX();
        const float cy = area.getCentreY();

        if (kind == "theme")
        {
            g.setColour(darkMode ? pal.textMuted : pal.text);

            if (darkMode)
            {
                g.drawEllipse(cx - 4.0f, cy - 4.0f, 8.0f, 8.0f, 1.35f);
                for (int i = 0; i < 8; ++i)
                {
                    const float a = static_cast<float>(i) * 0.78539816f;
                    g.drawLine(cx + std::cos(a) * 6.0f, cy + std::sin(a) * 6.0f,
                               cx + std::cos(a) * 7.8f, cy + std::sin(a) * 7.8f, 1.25f);
                }
            }
            else
            {
                juce::Path moon;
                moon.addCentredArc(cx + 0.5f, cy, 6.0f, 6.0f, 0.0f, 0.55f, 5.73f, true);
                moon.addCentredArc(cx + 3.0f, cy - 1.2f, 4.9f, 4.9f, 0.0f, 5.65f, 0.75f, false);
                moon.closeSubPath();
                g.fillPath(moon);
            }
        }
        else if (kind == "maximize")
        {
            const bool focused = static_cast<bool>(button.getProperties().getWithDefault("focused", false));
            g.setColour(focused || isHovered ? pal.accent : pal.textMuted);

            juce::Path icon;
            const float r = 4.6f;
            if (!focused)
            {
                // Expand outward brackets (top-right and bottom-left)
                icon.startNewSubPath(cx + 0.8f, cy - r);
                icon.lineTo(cx + r, cy - r);
                icon.lineTo(cx + r, cy - 0.8f);
                icon.startNewSubPath(cx + r, cy - r);
                icon.lineTo(cx + 1.2f, cy - 1.2f);

                icon.startNewSubPath(cx - 0.8f, cy + r);
                icon.lineTo(cx - r, cy + r);
                icon.lineTo(cx - r, cy + 0.8f);
                icon.startNewSubPath(cx - r, cy + r);
                icon.lineTo(cx - 1.2f, cy + 1.2f);
            }
            else
            {
                // Collapse inward arrows
                icon.startNewSubPath(cx + 1.0f, cy - 3.8f);
                icon.lineTo(cx + 1.0f, cy - 1.0f);
                icon.lineTo(cx + 3.8f, cy - 1.0f);
                icon.startNewSubPath(cx + 1.0f, cy - 1.0f);
                icon.lineTo(cx + 4.8f, cy - 4.8f);

                icon.startNewSubPath(cx - 1.0f, cy + 3.8f);
                icon.lineTo(cx - 1.0f, cy + 1.0f);
                icon.lineTo(cx - 3.8f, cy + 1.0f);
                icon.startNewSubPath(cx - 1.0f, cy + 1.0f);
                icon.lineTo(cx - 4.8f, cy + 4.8f);
            }
            g.strokePath(icon, juce::PathStrokeType(1.45f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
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
    }

    void drawCornerResizer(juce::Graphics& g, int w, int h, bool isMouseOver, bool isMouseDragging) override
    {
        const float fw = static_cast<float>(w);
        const float fh = static_cast<float>(h);
        const auto col = (isMouseOver || isMouseDragging) ? pal.accent : pal.textMuted.withAlpha(0.55f);
        g.setColour(col);

        // Minimal Windows-style diagonal grip lines
        g.drawLine(fw - 5.0f,  fh - 1.5f, fw - 1.5f, fh - 5.0f,  1.2f);
        g.drawLine(fw - 9.5f,  fh - 1.5f, fw - 1.5f, fh - 9.5f,  1.2f);
        g.drawLine(fw - 14.0f, fh - 1.5f, fw - 1.5f, fh - 14.0f, 1.2f);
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

// Rotary encoder with physically animated push-button center (SNAP / HARD TUNE 0 ms)
class PushRotarySlider : public juce::Slider
{
public:
    std::function<void()> onCenterToggle;

    explicit PushRotarySlider(KronosonLookAndFeel& look, bool heroLayout = true)
        : lnf(look), isHero(heroLayout)
    {
        setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        setScrollWheelEnabled(true);
        setDoubleClickReturnValue(false, 18.0);
        setTooltip("Drag ring to adjust Retune Speed (Shift = fine). Click center to toggle SNAP 0 ms.");
    }

    void setHardTuneActive(bool active)
    {
        if (hardTuneActive != active)
        {
            hardTuneActive = active;
            repaint();
        }
    }

    void setHeroLayout(bool hero)
    {
        if (isHero != hero)
        {
            isHero = hero;
            repaint();
        }
    }

    void tickAnimation()
    {
        const float target = centerPressedVisual ? 1.0f : (hardTuneActive ? 0.72f : 0.0f);
        const float diff = target - depressAmount;
        if (std::abs(diff) > 0.005f)
        {
            depressAmount += diff * 0.34f;
            repaint();
        }
        else if (depressAmount != target)
        {
            depressAmount = target;
            repaint();
        }
    }

    void paint(juce::Graphics& g) override
    {
        const auto& p = lnf.palette();
        const auto geom = getGeometry();
        const auto rp = getRotaryParameters();
        const float startAng = rp.startAngleRadians;
        const float endAng = rp.endAngleRadians;
        const float sliderPos = static_cast<float>(valueToProportionOfLength(getValue()));
        const float toAngle = startAng + sliderPos * (endAng - startAng);

        // Subtle outer tick ring for hardware feel
        const int numTicks = isHero ? 25 : 15;
        const float tickInner = geom.arcR + (isHero ? 5.5f : 3.5f);
        const float tickOuter = tickInner + (isHero ? 3.5f : 2.2f);
        for (int i = 0; i < numTicks; ++i)
        {
            const float norm = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float ang = startAng + norm * (endAng - startAng);
            const bool lit = (norm <= sliderPos + 0.005f);
            const auto tickCol = hardTuneActive
                ? p.snapColor.withAlpha(lit ? 0.55f : 0.16f)
                : (lit ? p.accent.withAlpha(isHero ? 0.65f : 0.50f) : p.textMuted.withAlpha(0.20f));
            g.setColour(tickCol);
            g.drawLine(geom.cx + std::sin(ang) * tickInner, geom.cy - std::cos(ang) * tickInner,
                       geom.cx + std::sin(ang) * tickOuter, geom.cy - std::cos(ang) * tickOuter,
                       (i % 4 == 0) ? 1.4f : 0.9f);
        }

        // Background track arc
        juce::Path track;
        track.addCentredArc(geom.cx, geom.cy, geom.arcR, geom.arcR, 0.0f, startAng, endAng, true);
        g.setColour(p.track);
        g.strokePath(track, juce::PathStrokeType(geom.lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active saved speed arc (dimmed slightly when SNAP 0 ms overrides it)
        if (sliderPos > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(geom.cx, geom.cy, geom.arcR, geom.arcR, 0.0f, startAng, toAngle, true);
            const auto arcCol = hardTuneActive ? p.accent.withAlpha(0.42f) : p.accent;
            g.setColour(arcCol.withAlpha(lnf.isDarkMode() ? 0.22f : 0.14f));
            g.strokePath(valArc, juce::PathStrokeType(geom.lineW + (isHero ? 4.2f : 2.6f), juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(arcCol);
            g.strokePath(valArc, juce::PathStrokeType(geom.lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Bezel recess shadow when center cap is pushed down
        if (depressAmount > 0.02f)
        {
            const float wellR = geom.capR + 1.5f;
            g.setColour(juce::Colours::black.withAlpha((lnf.isDarkMode() ? 0.55f : 0.16f) * depressAmount));
            g.fillEllipse(geom.cx - wellR, geom.cy - wellR, wellR * 2.0f, wellR * 2.0f);
        }

        // Center push-button cap (scales inward and drops slightly when depressed)
        const float capScale = 1.0f - (isHero ? 0.075f : 0.09f) * depressAmount;
        const float curCapR = geom.capR * capScale;
        const float curCy = geom.cy + (isHero ? 1.8f : 1.1f) * depressAmount;

        // Ambient glow behind active SNAP cap
        if (hardTuneActive)
        {
            g.setColour(p.snapColor.withAlpha(lnf.isDarkMode() ? 0.20f : 0.14f));
            g.fillEllipse(geom.cx - curCapR - 3.0f, curCy - curCapR - 3.0f, (curCapR + 3.0f) * 2.0f, (curCapR + 3.0f) * 2.0f);
        }

        // Cap face fill with subtle top-to-bottom depth
        const auto faceTop = hardTuneActive
            ? p.knobFace.interpolatedWith(p.snapColor, lnf.isDarkMode() ? 0.10f : 0.07f)
            : p.knobFace.brighter(lnf.isDarkMode() ? (0.04f * (1.0f - depressAmount)) : 0.0f);
        const auto faceBot = p.knobFace.darker(lnf.isDarkMode() ? (0.18f + 0.14f * depressAmount) : (0.04f + 0.04f * depressAmount));
        juce::ColourGradient grad(faceTop, geom.cx, curCy - curCapR, faceBot, geom.cx, curCy + curCapR, false);
        g.setGradientFill(grad);
        g.fillEllipse(geom.cx - curCapR, curCy - curCapR, curCapR * 2.0f, curCapR * 2.0f);

        // Rim highlight / SNAP ring
        const auto rimCol = hardTuneActive
            ? p.snapColor.withAlpha(0.92f)
            : (hoverCenter ? p.accent.withAlpha(0.65f) : p.knobRim);
        g.setColour(rimCol);
        g.drawEllipse(geom.cx - curCapR, curCy - curCapR, curCapR * 2.0f, curCapR * 2.0f,
                      hardTuneActive ? (isHero ? 1.8f : 1.5f) : 1.15f);

        // Inner top recessed shadow arc when pressed
        if (depressAmount > 0.05f)
        {
            juce::Path innerShadow;
            innerShadow.addCentredArc(geom.cx, curCy, curCapR - 1.5f, curCapR - 1.5f, 0.0f,
                                      -1.35f, 1.35f, true);
            g.setColour(juce::Colours::black.withAlpha((lnf.isDarkMode() ? 0.45f : 0.12f) * depressAmount));
            g.strokePath(innerShadow, juce::PathStrokeType(2.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Pointer tick (tracks saved ms setting)
        juce::Path ptr;
        const float pw = isHero ? 2.9f : 2.1f;
        const float ph = curCapR * (isHero ? 0.34f : 0.38f);
        ptr.addRoundedRectangle(-pw * 0.5f, -curCapR + (isHero ? 7.0f : 4.0f), pw, ph, pw * 0.5f);
        ptr.applyTransform(juce::AffineTransform::rotation(toAngle).translated(geom.cx, curCy));
        g.setColour(hardTuneActive ? p.text.withAlpha(0.55f) : p.text);
        g.fillPath(ptr);

        // Subtle tactile badge in center so user intuitively knows it clicks
        const int labelW = static_cast<int>(curCapR * 1.5f);
        const int labelH = isHero ? 18 : 13;
        if (hardTuneActive)
        {
            g.setColour(p.snapColor);
            g.setFont(lnf.makeFont(isHero ? 10.5f : 7.8f, true));
            g.drawText("SNAP", static_cast<int>(geom.cx) - labelW / 2, static_cast<int>(curCy) - labelH / 2 + (isHero ? 6 : 3),
                       labelW, labelH, juce::Justification::centred, false);
        }
        else if (hoverCenter || isHero)
        {
            g.setColour(hoverCenter ? p.accent : p.textMuted.withAlpha(0.45f));
            g.setFont(lnf.makeFont(isHero ? 8.8f : 7.0f, true));
            g.drawText(hoverCenter ? "SNAP" : "PUSH",
                       static_cast<int>(geom.cx) - labelW / 2, static_cast<int>(curCy) - labelH / 2 + (isHero ? 7 : 3),
                       labelW, labelH, juce::Justification::centred, false);
        }
    }

    void mouseMove(const juce::MouseEvent& e) override
    {
        const bool over = isPointInCenter(e.position);
        if (over != hoverCenter)
        {
            hoverCenter = over;
            setMouseCursor(over ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::UpDownResizeCursor);
            repaint();
        }
    }

    void mouseExit(const juce::MouseEvent&) override
    {
        if (hoverCenter || centerPressedVisual)
        {
            hoverCenter = false;
            centerPressedVisual = false;
            repaint();
        }
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (!e.mods.isLeftButtonDown() || getMaximum() <= getMinimum())
            return;

        downPos = e.position;
        lastDragY = e.position.y;
        curProp = valueToProportionOfLength(getValue());
        startedInCenter = isPointInCenter(e.position);
        isDraggingRing = false;
        inDragGesture = false;

        if (startedInCenter)
        {
            centerPressedVisual = true;
            repaint();
        }
    }

    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (!e.mods.isLeftButtonDown() || getMaximum() <= getMinimum())
            return;

        if (!isDraggingRing)
        {
            const float threshold = startedInCenter ? 4.5f : 1.5f;
            if (e.position.getDistanceFrom(downPos) < threshold)
                return;

            isDraggingRing = true;
            centerPressedVisual = false;
            inDragGesture = true;
            startedDragging();
            lastDragY = e.position.y;
        }

        const float dy = lastDragY - e.position.y;
        lastDragY = e.position.y;
        const double sens = e.mods.isShiftDown() ? 520.0 : 175.0;
        curProp = juce::jlimit(0.0, 1.0, curProp + static_cast<double>(dy) / sens);
        setValue(proportionOfLengthToValue(curProp), juce::sendNotificationSync);
        repaint();
    }

    void mouseUp(const juce::MouseEvent& e) override
    {
        const bool shouldToggle = startedInCenter && !isDraggingRing && !e.mods.isPopupMenu();

        if (inDragGesture)
        {
            inDragGesture = false;
            stoppedDragging();
        }

        centerPressedVisual = false;
        startedInCenter = false;
        isDraggingRing = false;

        if (shouldToggle && onCenterToggle)
            onCenterToggle();

        repaint();
    }

    void mouseDoubleClick(const juce::MouseEvent& e) override
    {
        // Only reset outer ring double-click; center cap stays responsive to fast toggles
        if (!isPointInCenter(e.position))
            setValue(18.0, juce::sendNotificationSync);
    }

private:
    struct Geom
    {
        float cx, cy, arcR, capR, lineW;
    };

    Geom getGeometry() const noexcept
    {
        const float pad = isHero ? 11.0f : 6.0f;
        const auto bounds = getLocalBounds().toFloat().reduced(pad);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float lw = isHero ? 4.8f : 3.4f;
        const float arcR = std::max(8.0f, radius - lw * 0.5f);
        const float capR = arcR * (isHero ? 0.77f : 0.74f);
        return { bounds.getCentreX(), bounds.getCentreY(), arcR, capR, lw };
    }

    bool isPointInCenter(juce::Point<float> pt) const noexcept
    {
        const auto g = getGeometry();
        return pt.getDistanceFrom({ g.cx, g.cy }) <= g.capR * 1.02f;
    }

    KronosonLookAndFeel& lnf;
    bool isHero = true;
    bool hardTuneActive = false;
    bool hoverCenter = false;
    bool centerPressedVisual = false;
    bool startedInCenter = false;
    bool isDraggingRing = false;
    bool inDragGesture = false;
    float depressAmount = 0.0f;
    float lastDragY = 0.0f;
    double curProp = 0.0;
    juce::Point<float> downPos;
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

// Compact rotary dial for the FabFilter-style floating Focus capsule
class CompactKnob : public juce::Component
{
public:
    CompactKnob(KronosonLookAndFeel& look, const juce::String& title,
                const juce::String& valueSuffix, int numDecimals, double defaultVal,
                bool isBipolar = false)
        : lnf(look), suffix(valueSuffix), decimals(numDecimals), defaultValue(defaultVal)
    {
        nameLabel.setText(title, juce::dontSendNotification);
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
            refreshText();
        };
        addAndMakeVisible(valueLabel);

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
        slider.setDoubleClickReturnValue(true, defaultValue);
        slider.setScrollWheelEnabled(true);
        slider.getProperties().set("compact", true);
        slider.getProperties().set("bipolar", isBipolar);
        slider.onValueChange = [this] { refreshText(); };
        addAndMakeVisible(slider);

        refreshTheme();
        refreshText();
    }

    void refreshTheme()
    {
        const auto& p = lnf.palette();
        nameLabel.setFont(lnf.makeFont(9.0f, true));
        nameLabel.setColour(juce::Label::textColourId, p.textMuted);

        valueLabel.setFont(lnf.makeFont(9.8f, true));
        valueLabel.setColour(juce::Label::textColourId, p.text);
        valueLabel.setColour(juce::Label::backgroundWhenEditingColourId, p.cardAlt);
        valueLabel.setColour(juce::Label::textWhenEditingColourId, p.text);
        valueLabel.setColour(juce::Label::outlineWhenEditingColourId, p.accent);
        slider.repaint();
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
        const int w = getWidth();
        const int h = getHeight();
        nameLabel.setBounds(0, 0, w, 13);
        const int dialSize = juce::jmin(w - 8, h - 28);
        const int dialX = (w - dialSize) / 2;
        const int dialY = 13 + juce::jmax(0, (h - 28 - dialSize) / 2);
        slider.setBounds(dialX, dialY, dialSize, dialSize);
        valueLabel.setBounds(0, h - 14, w, 14);
    }

    juce::Slider slider;

private:
    KronosonLookAndFeel& lnf;
    juce::Label nameLabel, valueLabel;
    juce::String suffix;
    int decimals = 0;
    double defaultValue = 0.0;
};

// Symmetrical Audio Level Meter + Dedicated Gain Rail + Auto-Reset Clip LED
class LevelMeterFader : public juce::Component
{
public:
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

    void setSlimMode(bool slim)
    {
        if (slimMode != slim)
        {
            slimMode = slim;
            resized();
            repaint();
        }
    }

    void clearClip()
    {
        clipHoldFrames = 0;
        clipAlpha = 0.0f;
        repaint();
    }

    void refreshTheme()
    {
        const auto& p = lnf.palette();
        nameLabel.setFont(lnf.makeFont(slimMode ? 9.5f : 10.5f, false));
        nameLabel.setColour(juce::Label::textColourId, p.textMuted);

        valueLabel.setFont(lnf.makeFont(slimMode ? 9.8f : 11.0f, true));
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

    // Auto-resetting clip LED: holds ~1.8 s after >0 dBFS peak, then smoothly fades out
    void setLevel(float linearPeak, bool newClipEvent)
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

        if (newClipEvent || clamped > 0.0f)
        {
            clipHoldFrames = 54; // ~1.8 s at 30 Hz
            clipAlpha = 1.0f;
        }
        else if (clipHoldFrames > 0)
        {
            --clipHoldFrames;
            clipAlpha = 1.0f;
        }
        else if (clipAlpha > 0.0f)
        {
            clipAlpha = std::max(0.0f, clipAlpha - 0.08f); // ~0.4 s smooth fade-out
        }

        repaint();
    }

    void mouseDown(const juce::MouseEvent& e) override
    {
        if (e.y <= 12)
            clearClip();
    }

    void paint(juce::Graphics& g) override
    {
        const auto& p = lnf.palette();

        const float meterW = slimMode ? 11.0f : 16.0f;
        const float meterX = railOnRight ? 3.0f : (static_cast<float>(getWidth()) - meterW - 3.0f);
        const float railCenterX = railOnRight ? (static_cast<float>(getWidth()) - 10.0f) : 10.0f;
        const float barTop = 12.0f;
        const float barH = std::max(60.0f, static_cast<float>(getHeight()) - 60.0f);

        // Top Clip LED indicator (auto-resets after ~1.8 s; click to clear immediately)
        g.setColour(p.track);
        g.fillRoundedRectangle(meterX, 2.0f, meterW, 6.0f, 2.5f);
        if (clipAlpha > 0.01f)
        {
            g.setColour(p.clipColor.withAlpha(clipAlpha * 0.35f));
            g.fillRoundedRectangle(meterX - 1.5f, 0.5f, meterW + 3.0f, 9.0f, 3.5f);
            g.setColour(p.clipColor.withAlpha(clipAlpha));
            g.fillRoundedRectangle(meterX, 2.0f, meterW, 6.0f, 2.5f);
        }

        // Live Audio Meter track (-60..0 dBFS)
        g.setColour(p.track);
        g.fillRoundedRectangle(meterX, barTop, meterW, barH, slimMode ? 3.0f : 4.0f);

        const float fillNorm = juce::jlimit(0.0f, 1.0f, (peakDb + 60.0f) / 60.0f);
        if (fillNorm > 0.005f)
        {
            const float fh = barH * fillNorm;
            const juce::Rectangle<float> fillRect(meterX, barTop + barH - fh, meterW, fh);
            g.setColour(peakDb > -0.2f ? p.clipColor : p.accent);
            g.fillRoundedRectangle(fillRect, slimMode ? 3.0f : 4.0f);
        }

        // Peak-hold hairline
        const float holdNorm = juce::jlimit(0.0f, 1.0f, (holdDb + 60.0f) / 60.0f);
        if (holdNorm > 0.02f)
        {
            const float hy = barTop + barH * (1.0f - holdNorm);
            g.setColour(holdDb > -0.2f ? p.clipColor : p.text.withAlpha(0.75f));
            g.fillRoundedRectangle(meterX, hy - 0.8f, meterW, 1.6f, 0.8f);
        }

        // Dedicated Gain Fader Rail (-24..+12 dB)
        g.setColour(p.track);
        g.fillRoundedRectangle(railCenterX - 1.4f, barTop, 2.8f, barH, 1.4f);

        const double minG = slider.getMinimum();
        const double maxG = slider.getMaximum();
        const double span = juce::jmax(1.0, maxG - minG);
        const float zeroNorm = static_cast<float>((0.0 - minG) / span);
        const float valNorm  = static_cast<float>((slider.getValue() - minG) / span);

        const float zeroY  = barTop + barH * (1.0f - juce::jlimit(0.0f, 1.0f, zeroNorm));
        const float thumbY = barTop + barH * (1.0f - juce::jlimit(0.0f, 1.0f, valNorm));

        // Unity 0 dB tick mark
        g.setColour(p.textMuted.withAlpha(0.78f));
        g.fillRect(railCenterX - (slimMode ? 4.2f : 5.5f), zeroY - 0.6f, slimMode ? 8.4f : 11.0f, 1.2f);

        // Active delta bar from unity 0 dB to current gain
        if (std::abs(slider.getValue()) > 0.05)
        {
            const float topSeg = std::min(zeroY, thumbY);
            const float hSeg = std::abs(thumbY - zeroY);
            g.setColour(p.accent);
            g.fillRoundedRectangle(railCenterX - 1.4f, topSeg, 2.8f, hSeg, 1.4f);
        }

        // Crisp draggable thumb pill
        const bool active = slider.isMouseOverOrDragging();
        const float tw = slimMode ? (active ? 10.5f : 9.0f) : (active ? 13.0f : 11.0f);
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
        const int barH = std::max(60, getHeight() - 60);
        slider.setBounds(0, 12, getWidth(), barH);
        nameLabel.setBounds(0, 12 + barH + 8, getWidth(), 14);
        valueLabel.setBounds(0, 12 + barH + 23, getWidth(), 18);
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
    bool slimMode = false;
    float peakDb = -60.0f;
    float holdDb = -60.0f;
    int holdFrames = 0;
    int clipHoldFrames = 0;
    float clipAlpha = 0.0f;
};
