#include "PluginEditor.h"

namespace
{
bool keyUsesFlats(int keyIndex) noexcept
{
    return keyIndex == 1 || keyIndex == 3 || keyIndex == 5 || keyIndex == 8 || keyIndex == 10;
}

juce::String midiNoteName(int midiNote, bool useFlats)
{
    static const char* sharps[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* flats[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
    const int pc = ((midiNote % 12) + 12) % 12;
    const int octave = (midiNote / 12) - 1;
    return juce::String(useFlats ? flats[pc] : sharps[pc]) + juce::String(octave);
}
} // namespace

KronosonTuneAudioProcessorEditor::KronosonTuneAudioProcessorEditor(KronosonTuneAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      inMeter(lnf, "In", true),
      outMeter(lnf, "Out", false),
      flexRow(lnf, "Flex-tune", "%", 0, 25.0),
      humanizeRow(lnf, "Humanize", "%", 0, 35.0),
      vibratoRow(lnf, "Vibrato", "%", 0, 75.0),
      trackingRow(lnf, "Tracking", "%", 0, 50.0),
      sibBalRow(lnf, "Sibilant balance", " dB", 1, 0.0),
      formantUpRow(lnf, "Formant up", "%", 0, 100.0),
      formantDownRow(lnf, "Formant down", "%", 0, 50.0),
      detuneRow(lnf, "Detune", " ct", 1, 0.0),
      mixRow(lnf, "Mix", "%", 0, 100.0)
{
    setLookAndFeel(&lnf);

    // Header pill dropdowns
    inputTypeBox.addItemList({ "Soprano", "Alto / Tenor", "Low Male", "Instrument" }, 1);
    inputTypeBox.getProperties().set("prefix", "Voice");
    inputTypeBox.getProperties().set("prefixWidth", 38);
    addAndMakeVisible(inputTypeBox);

    keyBox.addItemList({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    keyBox.getProperties().set("prefix", "Key");
    keyBox.getProperties().set("prefixWidth", 26);
    addAndMakeVisible(keyBox);

    scaleBox.addItemList({ "Chromatic", "Major", "Minor", "Harmonic Minor", "Dorian", "Min Pentatonic", "Maj Pentatonic" }, 1);
    scaleBox.getProperties().set("prefix", "Scale");
    scaleBox.getProperties().set("prefixWidth", 36);
    addAndMakeVisible(scaleBox);

    // Theme icon button
    themeBtn.getProperties().set("kind", "theme");
    themeBtn.setTooltip("Switch Dark / Light theme");
    themeBtn.onClick = [this]
    {
        const bool nextDark = !lnf.isDarkMode();
        audioProcessor.uiDarkTheme.store(nextDark, std::memory_order_relaxed);
        lnf.setDarkMode(nextDark);
        applyTheme();
    };
    addAndMakeVisible(themeBtn);

    studioBtn.getProperties().set("kind", "studio");
    addAndMakeVisible(studioBtn);

    bypassBtn.getProperties().set("kind", "bypass");
    addAndMakeVisible(bypassBtn);

    // Hero Retune Speed knob (no internal textbox; big editable readout below)
    retuneSlider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    retuneSlider.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    retuneSlider.setDoubleClickReturnValue(true, 18.0);
    retuneSlider.onValueChange = [this] { refreshRetuneText(); };
    addAndMakeVisible(retuneSlider);

    retuneValueLabel.setJustificationType(juce::Justification::centredRight);
    retuneValueLabel.setEditable(false, true, false);
    retuneValueLabel.onTextChange = [this]
    {
        auto raw = retuneValueLabel.getText().retainCharacters("0123456789.");
        if (raw.isNotEmpty())
        {
            const double v = juce::jlimit(retuneSlider.getMinimum(), retuneSlider.getMaximum(), raw.getDoubleValue());
            retuneSlider.setValue(v, juce::sendNotificationSync);
        }
        refreshRetuneText();
    };
    addAndMakeVisible(retuneValueLabel);

    // Symmetrical Level Meters + Gain Rails
    inMeter.onClearClip = [this] { audioProcessor.uiInClip.store(false, std::memory_order_relaxed); };
    outMeter.onClearClip = [this] { audioProcessor.uiOutClip.store(false, std::memory_order_relaxed); };
    addAndMakeVisible(inMeter);
    addAndMakeVisible(outMeter);

    // Collapsible Advanced button
    advancedBtn.getProperties().set("kind", "advanced");
    advancedBtn.onClick = [this] { setAdvancedOpen(!advancedOpen); };
    addAndMakeVisible(advancedBtn);

    addAndMakeVisible(flexRow);
    addAndMakeVisible(humanizeRow);
    addAndMakeVisible(vibratoRow);
    addAndMakeVisible(trackingRow);
    addAndMakeVisible(sibBalRow);
    addAndMakeVisible(formantUpRow);
    addAndMakeVisible(formantDownRow);
    addAndMakeVisible(detuneRow);
    addAndMakeVisible(mixRow);

    // Bind APVTS attachments
    auto& apvts = audioProcessor.apvts;
    inputTypeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "input_type", inputTypeBox);
    keyAtt         = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "key", keyBox);
    scaleAtt       = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "scale", scaleBox);
    studioAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "studio_mode", studioBtn);
    bypassAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", bypassBtn);

    retuneAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "retune", retuneSlider);
    inGainAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "input_gain", inMeter.slider);
    outGainAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "output_gain", outMeter.slider);

    flexAtt        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "flex_tune", flexRow.slider);
    humanizeAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "humanize", humanizeRow.slider);
    vibratoAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "vibrato", vibratoRow.slider);
    trackingAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "tracking", trackingRow.slider);
    sibBalAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sibilant_bal", sibBalRow.slider);
    formantUpAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "formant_up", formantUpRow.slider);
    formantDownAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "formant_down", formantDownRow.slider);
    detuneAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "detune", detuneRow.slider);
    mixAtt         = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixRow.slider);

    // Sync initial readouts
    refreshRetuneText();
    inMeter.refreshValueText();
    outMeter.refreshValueText();
    flexRow.refreshText();
    humanizeRow.refreshText();
    vibratoRow.refreshText();
    trackingRow.refreshText();
    sibBalRow.refreshText();
    formantUpRow.refreshText();
    formantDownRow.refreshText();
    detuneRow.refreshText();
    mixRow.refreshText();

    lnf.setDarkMode(audioProcessor.uiDarkTheme.load(std::memory_order_relaxed));
    applyTheme();
    setAdvancedOpen(audioProcessor.uiAdvancedOpen.load(std::memory_order_relaxed));

    startTimerHz(30);
}

KronosonTuneAudioProcessorEditor::~KronosonTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KronosonTuneAudioProcessorEditor::refreshRetuneText()
{
    const double v = retuneSlider.getValue();
    const juce::String s = (v < 10.0) ? juce::String(v, 1) : juce::String(static_cast<int>(std::lround(v)));
    retuneValueLabel.setText(s, juce::dontSendNotification);
}

void KronosonTuneAudioProcessorEditor::applyTheme()
{
    const auto& p = lnf.palette();

    retuneValueLabel.setFont(lnf.makeFont(27.0f, true));
    retuneValueLabel.setColour(juce::Label::textColourId, p.text);
    retuneValueLabel.setColour(juce::Label::textWhenEditingColourId, p.text);
    retuneValueLabel.setColour(juce::Label::backgroundWhenEditingColourId, p.cardAlt);
    retuneValueLabel.setColour(juce::Label::outlineWhenEditingColourId, p.accent);

    inMeter.refreshTheme();
    outMeter.refreshTheme();
    flexRow.refreshTheme();
    humanizeRow.refreshTheme();
    vibratoRow.refreshTheme();
    trackingRow.refreshTheme();
    sibBalRow.refreshTheme();
    formantUpRow.refreshTheme();
    formantDownRow.refreshTheme();
    detuneRow.refreshTheme();
    mixRow.refreshTheme();

    repaint();
    inputTypeBox.repaint();
    keyBox.repaint();
    scaleBox.repaint();
    themeBtn.repaint();
    studioBtn.repaint();
    bypassBtn.repaint();
    advancedBtn.repaint();
    retuneSlider.repaint();
}

void KronosonTuneAudioProcessorEditor::setAdvancedOpen(bool shouldOpen)
{
    advancedOpen = shouldOpen;
    audioProcessor.uiAdvancedOpen.store(shouldOpen, std::memory_order_relaxed);
    advancedBtn.getProperties().set("open", shouldOpen);

    flexRow.setVisible(shouldOpen);
    humanizeRow.setVisible(shouldOpen);
    vibratoRow.setVisible(shouldOpen);
    trackingRow.setVisible(shouldOpen);
    sibBalRow.setVisible(shouldOpen);
    formantUpRow.setVisible(shouldOpen);
    formantDownRow.setVisible(shouldOpen);
    detuneRow.setVisible(shouldOpen);
    mixRow.setVisible(true);

    setSize(860, shouldOpen ? 548 : 418);
    resized();
    repaint();
}

void KronosonTuneAudioProcessorEditor::mouseDown(const juce::MouseEvent& e)
{
    if (humanizeLedBounds.contains(e.getPosition()) || flexLedBounds.contains(e.getPosition()))
    {
        if (!advancedOpen)
            setAdvancedOpen(true);
    }
}

void KronosonTuneAudioProcessorEditor::timerCallback()
{
    dispDetectedMidi = audioProcessor.uiDetectedMidi.load(std::memory_order_relaxed);
    dispTargetMidi   = audioProcessor.uiTargetMidi.load(std::memory_order_relaxed);
    const float outMidi = audioProcessor.uiOutputMidi.load(std::memory_order_relaxed);
    dispCentsError   = audioProcessor.uiCentsError.load(std::memory_order_relaxed);
    dispSibilant     = audioProcessor.uiSibilant.load(std::memory_order_relaxed);

    const float rawHumAct = audioProcessor.uiHumanizeAct.load(std::memory_order_relaxed);
    const float rawFlexAct = audioProcessor.uiFlexAct.load(std::memory_order_relaxed);
    dispHumanizeAct = (rawHumAct > dispHumanizeAct) ? rawHumAct : (dispHumanizeAct * 0.84f);
    dispFlexAct = (rawFlexAct > dispFlexAct) ? rawFlexAct : (dispFlexAct * 0.84f);

    const double sr = std::max(8000.0, audioProcessor.uiSampleRate.load(std::memory_order_relaxed));
    const int lat = audioProcessor.uiLatencySamp.load(std::memory_order_relaxed);
    dispLatencyMs = static_cast<float>(lat * 1000.0 / sr);

    const float inPeak = audioProcessor.uiInPeak.exchange(0.0f, std::memory_order_relaxed);
    const float outPeak = audioProcessor.uiOutPeak.exchange(0.0f, std::memory_order_relaxed);
    inMeter.setLevel(inPeak, audioProcessor.uiInClip.load(std::memory_order_relaxed));
    outMeter.setLevel(outPeak, audioProcessor.uiOutClip.load(std::memory_order_relaxed));

    // Smooth vertical pitch view center when voiced
    if (dispDetectedMidi >= 0.0f)
    {
        if (std::abs(dispDetectedMidi - viewCenterMidi) > 6.0f)
            viewCenterMidi = dispDetectedMidi;
        else
            viewCenterMidi += 0.07f * (dispDetectedMidi - viewCenterMidi);
    }

    // Push live graph sample
    graphHistory[static_cast<size_t>(graphWriteIdx)] = { dispDetectedMidi, outMidi, dispSibilant > 0.35f };
    graphWriteIdx = (graphWriteIdx + 1) % kGraphPoints;

    repaint(20, 66, 200, 280);   // Retune LEDs
    repaint(234, 66, 456, 280);  // Target Note + Live Graph + Cents + Status
}

void KronosonTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto& p = lnf.palette();
    g.fillAll(p.bg);

    // Header Wordmark
    g.setColour(p.text);
    g.setFont(lnf.makeFont(16.5f, true));
    g.drawText("Kronoson", 20, 14, 78, 30, juce::Justification::centredLeft, false);
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(16.5f, false));
    g.drawText("Tune", 98, 14, 52, 30, juce::Justification::centredLeft, false);

    // Main Card helper
    const auto drawCard = [&g, &p](juce::Rectangle<float> r)
    {
        g.setColour(p.card);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(p.border);
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
    };

    drawCard({ 20.0f,  66.0f, 200.0f, 280.0f }); // Retune speed
    drawCard({ 234.0f, 66.0f, 456.0f, 280.0f }); // Target note + pitch visualizer
    drawCard({ 704.0f, 66.0f, 136.0f, 280.0f }); // Levels + Gain rails

    // Left Card: Retune Speed
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("RETUNE SPEED", 34, 78, 172, 16, juce::Justification::centredLeft, false);

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(12.5f, false));
    g.drawText("ms", 128, 261, 32, 22, juce::Justification::centredLeft, false);

    // Live LEDs under Retune knob (Humanize & Flex-tune)
    const auto drawLed = [&g, &p, this](juce::Rectangle<int> bounds, const juce::String& text, float valuePct, float activity)
    {
        const bool enabled = (valuePct > 0.5f);
        const float glowAlpha = enabled ? juce::jlimit(0.28f, 1.0f, 0.30f + activity * 0.70f) : 0.0f;
        const float dotX = static_cast<float>(bounds.getX()) + 10.0f;
        const float dotY = static_cast<float>(bounds.getCentreY());

        if (enabled && activity > 0.05f)
        {
            g.setColour(p.accent.withAlpha(0.24f * activity));
            g.fillEllipse(dotX - 6.0f, dotY - 6.0f, 12.0f, 12.0f);
        }
        g.setColour(enabled ? p.accent.withAlpha(glowAlpha) : p.track);
        g.fillEllipse(dotX - 3.2f, dotY - 3.2f, 6.4f, 6.4f);

        g.setColour(enabled ? p.text : p.textMuted);
        g.setFont(lnf.makeFont(11.0f, false));
        g.drawText(text, bounds.getX() + 18, bounds.getY(), bounds.getWidth() - 18, bounds.getHeight(),
                   juce::Justification::centredLeft, false);
    };

    drawLed(humanizeLedBounds, "Humanize",  static_cast<float>(humanizeRow.slider.getValue()), dispHumanizeAct);
    drawLed(flexLedBounds,     "Flex-tune", static_cast<float>(flexRow.slider.getValue()),     dispFlexAct);

    // Center Card: Target Note Header
    const bool activeVoice = (dispDetectedMidi >= 0.0f);
    const bool useFlats = keyUsesFlats(keyBox.getSelectedItemIndex());

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("TARGET NOTE", 252, 78, 120, 14, juce::Justification::centredLeft, false);
    g.drawText("DETECTED", 570, 78, 102, 14, juce::Justification::centredRight, false);

    g.setColour(activeVoice ? p.text : p.textMuted);
    g.setFont(lnf.makeFont(40.0f, true));
    const juce::String targetText = activeVoice
        ? midiNoteName(static_cast<int>(std::lround(dispTargetMidi >= 0.0f ? dispTargetMidi : dispDetectedMidi)), useFlats)
        : "--";
    g.drawText(targetText, 252, 92, 130, 48, juce::Justification::centredLeft, false);

    if (activeVoice)
    {
        const int roundedCents = static_cast<int>(std::lround(dispCentsError));
        const juce::String centsStr = (roundedCents > 0 ? "+" : "") + juce::String(roundedCents) + " ct";
        g.setColour(p.accent);
        g.setFont(lnf.makeFont(22.0f, false));
        g.drawText(centsStr, 540, 100, 132, 32, juce::Justification::centredRight, false);
    }
    else
    {
        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(12.5f, true));
        g.drawText("WAITING", 560, 105, 112, 24, juce::Justification::centredRight, false);
    }

    // Center Card: Rolling Live Pitch Visualizer
    const juce::Rectangle<float> graphRect(252.0f, 148.0f, 420.0f, 128.0f);
    const float plotLeft = graphRect.getX() + 34.0f;
    const float plotW = graphRect.getRight() - plotLeft;
    const float minMidi = viewCenterMidi - 2.35f;
    const float maxMidi = viewCenterMidi + 2.35f;
    const float midiSpan = maxMidi - minMidi;

    auto yForMidi = [&](float m) -> float
    {
        const float norm = (m - minMidi) / midiSpan;
        return graphRect.getBottom() - norm * graphRect.getHeight();
    };

    // Horizontal note grid lines
    const int firstNote = static_cast<int>(std::floor(minMidi)) - 1;
    const int lastNote  = static_cast<int>(std::ceil(maxMidi)) + 1;
    g.setFont(lnf.makeFont(10.0f, false));

    for (int n = firstNote; n <= lastNote; ++n)
    {
        const float y = yForMidi(static_cast<float>(n));
        if (y < graphRect.getY() + 4.0f || y > graphRect.getBottom() - 4.0f)
            continue;
        g.setColour(p.gridLine);
        g.drawHorizontalLine(static_cast<int>(std::lround(y)), plotLeft, graphRect.getRight());
        g.setColour(p.textMuted);
        g.drawText(midiNoteName(n, useFlats),
                   static_cast<int>(graphRect.getX()), static_cast<int>(y - 7.0f), 30, 14,
                   juce::Justification::centredLeft, false);
    }

    // Curves (clipped safely inside plot area)
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(juce::Rectangle<float>(plotLeft, graphRect.getY(), plotW, graphRect.getHeight()).toNearestInt());

        juce::Path rawPath;
        juce::Path outPath;
        bool rawOpen = false;
        bool outOpen = false;

        for (int i = 0; i < kGraphPoints; ++i)
        {
            const auto& pt = graphHistory[static_cast<size_t>((graphWriteIdx + i) % kGraphPoints)];
            const float x = plotLeft + (static_cast<float>(i) / static_cast<float>(kGraphPoints - 1)) * plotW;

            if (pt.rawMidi >= 0.0f)
            {
                const float y = yForMidi(pt.rawMidi);
                if (!rawOpen) { rawPath.startNewSubPath(x, y); rawOpen = true; }
                else          { rawPath.lineTo(x, y); }
            }
            else
            {
                rawOpen = false;
            }

            if (pt.outMidi >= 0.0f)
            {
                const float y = yForMidi(pt.outMidi);
                if (!outOpen) { outPath.startNewSubPath(x, y); outOpen = true; }
                else          { outPath.lineTo(x, y); }
            }
            else
            {
                outOpen = false;
            }
        }

        if (!rawPath.isEmpty())
        {
            g.setColour(p.rawCurve);
            g.strokePath(rawPath, juce::PathStrokeType(1.3f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        if (!outPath.isEmpty())
        {
            g.setColour(p.accent.withAlpha(lnf.isDarkMode() ? 0.18f : 0.14f));
            g.strokePath(outPath, juce::PathStrokeType(4.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            g.setColour(p.accent);
            g.strokePath(outPath, juce::PathStrokeType(2.1f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
    }

    // Center Card: Horizontal Cents Deviation Bar (-50 .. 0 .. +50 ct)
    const float barY = 297.0f;
    const float barL = 282.0f;
    const float barR = 630.0f;
    const float barMid = (barL + barR) * 0.5f;

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, false));
    g.drawText("-50", 252, 290, 26, 14, juce::Justification::centredLeft, false);
    g.drawText("+50 ct", 636, 290, 38, 14, juce::Justification::centredRight, false);

    g.setColour(p.track);
    g.fillRoundedRectangle(barL, barY - 1.0f, barR - barL, 2.0f, 1.0f);
    g.setColour(p.textMuted.withAlpha(0.7f));
    g.fillRect(barMid - 0.6f, barY - 5.0f, 1.2f, 10.0f);

    if (activeVoice)
    {
        const float errNorm = juce::jlimit(-1.0f, 1.0f, dispCentsError / 50.0f);
        const float markerX = barMid + errNorm * ((barR - barL) * 0.5f);
        g.setColour(p.accent.withAlpha(0.28f));
        g.fillRoundedRectangle(markerX - 4.0f, barY - 6.0f, 8.0f, 12.0f, 2.5f);
        g.setColour(p.accent);
        g.fillRoundedRectangle(markerX - 1.6f, barY - 6.0f, 3.2f, 12.0f, 1.5f);
    }

    // Center Card: Recovered SIB BYPASS LED + Real Latency Readout
    const bool sibActive = (dispSibilant > 0.35f);
    g.setColour(sibActive ? p.sibColor : p.track);
    g.fillEllipse(252.0f, 322.0f, 6.6f, 6.6f);
    g.setColour(sibActive ? p.sibColor : p.textMuted);
    g.setFont(lnf.makeFont(9.8f, true));
    g.drawText("SIB BYPASS", 263, 316, 86, 18, juce::Justification::centredLeft, false);

    const bool isStudio = studioBtn.getToggleState();
    const juce::String latText = (isStudio ? "STUDIO  " : "LIVE  ") + juce::String(static_cast<int>(std::lround(dispLatencyMs))) + " ms";
    g.setColour(isStudio ? p.accent : p.textMuted);
    g.drawText(latText, 550, 316, 122, 18, juce::Justification::centredRight, false);

    // Right Card: LEVEL header & shared gain rail reference scale (+12, 0, -24 dB)
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("LEVEL", 718, 78, 108, 16, juce::Justification::centredLeft, false);

    g.setColour(p.textMuted.withAlpha(0.85f));
    g.setFont(lnf.makeFont(8.8f, false));
    // Aligned precisely to inMeter/outMeter slider area (y = 102 + 12 = 114, h = 172)
    g.drawText("+12", 756, 107, 32, 14, juce::Justification::centred, false);
    g.drawText("0",   756, 164, 32, 14, juce::Justification::centred, false);
    g.drawText("-24", 756, 279, 32, 14, juce::Justification::centred, false);

    // Bottom card (collapsed strip OR expanded Advanced drawer)
    if (advancedOpen)
    {
        drawCard({ 20.0f, 360.0f, 820.0f, 172.0f });

        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(10.0f, true));
        g.drawText("TIMING & EXPRESSION", 38, 403, 206, 14, juce::Justification::centredLeft, false);
        g.drawText("TRACKING & FORMANTS", 278, 403, 336, 14, juce::Justification::centredLeft, false);
        g.drawText("TUNING & MIX",        648, 403, 174, 14, juce::Justification::centredLeft, false);

        g.setColour(p.textMuted.withAlpha(0.65f));
        g.setFont(lnf.makeFont(9.5f, false));
        const auto footer = juce::String::fromUTF8("Detector Assist active  \xE2\x80\xA2  Phase-coherent stereo  \xE2\x80\xA2  v0.2");
        g.drawText(footer, 278, 504, 544, 16, juce::Justification::centredRight, false);
    }
    else
    {
        drawCard({ 20.0f, 360.0f, 820.0f, 44.0f });
    }
}

void KronosonTuneAudioProcessorEditor::resized()
{
    // Header
    inputTypeBox.setBounds(164, 15, 156, 28);
    keyBox.setBounds(328, 15, 82, 28);
    scaleBox.setBounds(418, 15, 166, 28);
    themeBtn.setBounds(612, 15, 32, 28);
    studioBtn.setBounds(652, 15, 104, 28);
    bypassBtn.setBounds(764, 15, 76, 28);

    // Hero Retune Speed knob & editable value readout
    retuneSlider.setBounds(46, 102, 148, 148);
    retuneValueLabel.setBounds(64, 255, 60, 30);

    // Symmetrical Level Meters + Gain Rails
    inMeter.setBounds(714, 102, 44, 232);
    outMeter.setBounds(786, 102, 44, 232);

    // Advanced drawer toggle (stays pinned at same coordinates)
    advancedBtn.setBounds(34, 369, 104, 26);

    if (advancedOpen)
    {
        // Column 1: Timing & Expression
        flexRow.setBounds(38, 422, 206, 32);
        humanizeRow.setBounds(38, 458, 206, 32);
        vibratoRow.setBounds(38, 494, 206, 32);

        // Column 2: Tracking & Formants
        trackingRow.setBounds(278, 422, 158, 32);
        sibBalRow.setBounds(456, 422, 158, 32);
        formantUpRow.setBounds(278, 458, 158, 32);
        formantDownRow.setBounds(456, 458, 158, 32);

        // Column 3: Tuning & Mix
        detuneRow.setBounds(648, 422, 174, 32);
        mixRow.setBounds(648, 458, 174, 32);
    }
    else
    {
        // Collapsed compact Mix slider on right of bottom strip
        mixRow.setBounds(646, 366, 176, 32);
    }
}
