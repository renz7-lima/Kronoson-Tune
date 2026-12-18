#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
constexpr std::array<std::array<bool, 12>, 7> kScaleMasks {{
    { true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true,  true  }, // Chromatic
    { true,  false, true,  false, true,  true,  false, true,  false, true,  false, true  }, // Major
    { true,  false, true,  true,  false, true,  false, true,  true,  false, true,  false }, // Minor
    { true,  false, true,  true,  false, true,  false, true,  true,  false, false, true  }, // Harmonic Minor
    { true,  false, true,  true,  false, true,  false, true,  false, true,  true,  false }, // Dorian
    { true,  false, false, true,  false, true,  false, true,  false, false, true,  false }, // Min Pentatonic
    { true,  false, true,  false, true,  false, false, true,  false, true,  false, false }  // Maj Pentatonic
}};

void drawRoundedCard(juce::Graphics& g, juce::Rectangle<float> r, const KronosonPalette& p, float radius = 12.0f)
{
    g.setColour(p.card);
    g.fillRoundedRectangle(r, radius);
    g.setColour(p.border);
    g.drawRoundedRectangle(r, radius, 1.0f);
}

juce::Path makeFabCapsulePath(juce::Rectangle<float> r, float domeRise, float domeHalfW)
{
    const float xL = r.getX();
    const float xR = r.getRight();
    const float yT = r.getY();
    const float yB = r.getBottom();
    const float cx = r.getCentreX();
    const float rad = 18.0f;

    juce::Path path;
    path.startNewSubPath(xL + rad, yT);
    path.lineTo(cx - domeHalfW, yT);
    path.cubicTo(cx - domeHalfW * 0.56f, yT,
                 cx - domeHalfW * 0.44f, yT - domeRise,
                 cx, yT - domeRise);
    path.cubicTo(cx + domeHalfW * 0.44f, yT - domeRise,
                 cx + domeHalfW * 0.56f, yT,
                 cx + domeHalfW, yT);
    path.lineTo(xR - rad, yT);
    path.quadraticTo(xR, yT, xR, yT + rad);
    path.lineTo(xR, yB - rad);
    path.quadraticTo(xR, yB, xR - rad, yB);
    path.lineTo(xL + rad, yB);
    path.quadraticTo(xL, yB, xL, yB - rad);
    path.lineTo(xL, yT + rad);
    path.quadraticTo(xL, yT, xL + rad, yT);
    path.closeSubPath();
    return path;
}
} // namespace

KronosonTuneAudioProcessorEditor::KronosonTuneAudioProcessorEditor(KronosonTuneAudioProcessor& p)
    : AudioProcessorEditor(&p),
      processor(p)
{
    setLookAndFeel(&lnf);

    // Lienzo logico escalable vectorialmente (estilo ventana de Windows)
    addAndMakeVisible(canvas);

    // Selectores superiores
    inputTypeBox.addItemList({ "Soprano", "Alto / Tenor", "Low Male", "Instrument" }, 1);
    inputTypeBox.getProperties().set("prefix", "Voice");
    inputTypeBox.getProperties().set("prefixWidth", 40);
    canvas.addAndMakeVisible(inputTypeBox);

    keyBox.addItemList({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    keyBox.getProperties().set("prefix", "Key");
    keyBox.getProperties().set("prefixWidth", 28);
    canvas.addAndMakeVisible(keyBox);

    scaleBox.addItemList({ "Chromatic", "Major", "Minor", "Harmonic Minor", "Dorian", "Min Pentatonic", "Maj Pentatonic" }, 1);
    scaleBox.getProperties().set("prefix", "Scale");
    scaleBox.getProperties().set("prefixWidth", 38);
    canvas.addAndMakeVisible(scaleBox);

    // Botones superiores de tema, modo y bypass
    themeBtn.getProperties().set("kind", "theme");
    themeBtn.setTooltip("Switch Dark / Light theme");
    themeBtn.onClick = [this]
    {
        darkTheme = !darkTheme;
        processor.uiDarkTheme.store(darkTheme, std::memory_order_relaxed);
        lnf.setDarkMode(darkTheme);
        applyTheme();
    };
    canvas.addAndMakeVisible(themeBtn);

    studioModeBtn.getProperties().set("kind", "studio");
    studioModeBtn.setTooltip("Studio: highest vocal transparency (~46 ms). Live: lower latency (~23 ms).");
    canvas.addAndMakeVisible(studioModeBtn);

    bypassBtn.getProperties().set("kind", "bypass");
    bypassBtn.setTooltip("Bypass pitch correction");
    canvas.addAndMakeVisible(bypassBtn);

    maximizeBtn.getProperties().set("kind", "maximize");
    maximizeBtn.setTooltip("Toggle Focus Mode (waveform + floating knobs)");
    maximizeBtn.onClick = [this]
    {
        focusMode = !focusMode;
        processor.uiFocusMode.store(focusMode, std::memory_order_relaxed);
        maximizeBtn.getProperties().set("focused", focusMode);
        updateModeLayout(true);
    };
    canvas.addAndMakeVisible(maximizeBtn);

    // Perilla principal con centro hundible (SNAP / HARD TUNE 0 ms)
    retuneKnob.onCenterToggle = [this] { toggleHardTune(); };
    canvas.addAndMakeVisible(retuneKnob);

    // Medidores de nivel + rieles de ganancia integrados con clipping auto-reset
    canvas.addAndMakeVisible(inMeter);
    canvas.addAndMakeVisible(outMeter);

    // Boton desplegable Advanced
    advancedBtn.getProperties().set("kind", "advanced");
    advancedBtn.onClick = [this]
    {
        advancedOpen = !advancedOpen;
        processor.uiAdvancedOpen.store(advancedOpen, std::memory_order_relaxed);
        advancedBtn.getProperties().set("open", advancedOpen);
        updateModeLayout(true);
    };
    canvas.addAndMakeVisible(advancedBtn);

    // Filas del panel Advanced (detuneRow se reutiliza en Focus)
    for (auto* row : { &flexRow, &humanizeRow, &vibratoRow, &trackingRow,
                       &formantUpRow, &formantDownRow, &sibBalRow, &detuneRow, &mixRow })
    {
        canvas.addAndMakeVisible(row);
    }

    // Perillas compactas de la capsula flotante (Modo Focus)
    for (auto* knob : { &focusFlexKnob, &focusHumanizeKnob, &focusVibratoKnob, &focusTrackingKnob,
                        &focusSibBalKnob, &focusFormantUpKnob, &focusFormantDownKnob, &focusMixKnob })
    {
        canvas.addAndMakeVisible(knob);
    }

    // Bind APVTS attachments
    auto& apvts = processor.apvts;
    inputTypeAtt  = std::make_unique<ComboAtt>(apvts, "input_type", inputTypeBox);
    keyAtt        = std::make_unique<ComboAtt>(apvts, "key", keyBox);
    scaleAtt      = std::make_unique<ComboAtt>(apvts, "scale", scaleBox);
    studioModeAtt = std::make_unique<ButtonAtt>(apvts, "studio_mode", studioModeBtn);
    bypassAtt     = std::make_unique<ButtonAtt>(apvts, "bypass", bypassBtn);

    inputGainAtt   = std::make_unique<SliderAtt>(apvts, "input_gain", inMeter.slider);
    outputGainAtt  = std::make_unique<SliderAtt>(apvts, "output_gain", outMeter.slider);
    retuneAtt      = std::make_unique<SliderAtt>(apvts, "retune_ms", retuneKnob);

    flexAtt        = std::make_unique<SliderAtt>(apvts, "flex_tune", flexRow.slider);
    humanizeAtt    = std::make_unique<SliderAtt>(apvts, "humanize", humanizeRow.slider);
    vibratoAtt     = std::make_unique<SliderAtt>(apvts, "vibrato", vibratoRow.slider);
    trackingAtt    = std::make_unique<SliderAtt>(apvts, "tracking", trackingRow.slider);
    formantUpAtt   = std::make_unique<SliderAtt>(apvts, "formant_up", formantUpRow.slider);
    formantDownAtt = std::make_unique<SliderAtt>(apvts, "formant_down", formantDownRow.slider);
    sibBalAtt      = std::make_unique<SliderAtt>(apvts, "sibilant_balance", sibBalRow.slider);
    detuneAtt      = std::make_unique<SliderAtt>(apvts, "detune", detuneRow.slider);
    mixAtt         = std::make_unique<SliderAtt>(apvts, "mix", mixRow.slider);

    focusFlexAtt        = std::make_unique<SliderAtt>(apvts, "flex_tune", focusFlexKnob.slider);
    focusHumanizeAtt    = std::make_unique<SliderAtt>(apvts, "humanize", focusHumanizeKnob.slider);
    focusVibratoAtt     = std::make_unique<SliderAtt>(apvts, "vibrato", focusVibratoKnob.slider);
    focusTrackingAtt    = std::make_unique<SliderAtt>(apvts, "tracking", focusTrackingKnob.slider);
    focusSibBalAtt      = std::make_unique<SliderAtt>(apvts, "sibilant_balance", focusSibBalKnob.slider);
    focusFormantUpAtt   = std::make_unique<SliderAtt>(apvts, "formant_up", focusFormantUpKnob.slider);
    focusFormantDownAtt = std::make_unique<SliderAtt>(apvts, "formant_down", focusFormantDownKnob.slider);
    focusMixAtt         = std::make_unique<SliderAtt>(apvts, "mix", focusMixKnob.slider);

    // Restaura estado visual guardado en el proyecto
    darkTheme      = processor.uiDarkTheme.load(std::memory_order_relaxed);
    advancedOpen   = processor.uiAdvancedOpen.load(std::memory_order_relaxed);
    focusMode      = processor.uiFocusMode.load(std::memory_order_relaxed);
    currentScale   = juce::jlimit(0.65f, 1.65f, processor.uiScale.load(std::memory_order_relaxed));

    if (auto* ht = apvts.getRawParameterValue("hard_tune"))
        hardTuneActive = ht->load(std::memory_order_relaxed) > 0.5f;

    retuneKnob.setHardTuneActive(hardTuneActive);
    advancedBtn.getProperties().set("open", advancedOpen);
    maximizeBtn.getProperties().set("focused", focusMode);

    // Escalado libre tipo ventana de Windows con esquina personalizada
    setResizable(true, false);
    setConstrainer(&constrainer);
    addAndMakeVisible(resizer);

    lnf.setDarkMode(darkTheme);
    applyTheme();
    updateModeLayout(true);

    startTimerHz(30);
}

KronosonTuneAudioProcessorEditor::~KronosonTuneAudioProcessorEditor()
{
    stopTimer();
    retuneKnob.onCenterToggle = nullptr;
    setLookAndFeel(nullptr);
}

int KronosonTuneAudioProcessorEditor::logicalWidth() const noexcept
{
    if (focusMode)
        return kFocusW;
    return advancedOpen ? kAdvancedW : kNormalW;
}

int KronosonTuneAudioProcessorEditor::logicalHeight() const noexcept
{
    if (focusMode)
        return kFocusH;
    return advancedOpen ? kAdvancedH : kNormalH;
}

bool KronosonTuneAudioProcessorEditor::keyUsesFlats(int key, int scaleIdx) const noexcept
{
    if (scaleIdx == 2 || scaleIdx == 3 || scaleIdx == 5) // Minor, Harmonic Minor, Min Pentatonic
        return key == 0 || key == 2 || key == 3 || key == 5 || key == 7 || key == 8 || key == 10;
    if (scaleIdx == 4) // Dorian
        return key == 0 || key == 3 || key == 5 || key == 8 || key == 10;
    return key == 1 || key == 3 || key == 5 || key == 8 || key == 10;
}

bool KronosonTuneAudioProcessorEditor::isNoteInScale(int midiNote, int key, int scaleIdx) const noexcept
{
    const int sIdx = juce::jlimit(0, static_cast<int>(kScaleMasks.size()) - 1, scaleIdx);
    const int deg = ((midiNote - key) % 12 + 12) % 12;
    return kScaleMasks[static_cast<size_t>(sIdx)][static_cast<size_t>(deg)];
}

juce::String KronosonTuneAudioProcessorEditor::formatNoteName(int midiNote, int key, int scaleIdx) const
{
    static const char* kSharps[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    static const char* kFlats[12]  = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };

    const int pc = ((midiNote % 12) + 12) % 12;
    const int octave = (midiNote / 12) - 1;
    return juce::String(keyUsesFlats(key, scaleIdx) ? kFlats[pc] : kSharps[pc]) + juce::String(octave);
}

void KronosonTuneAudioProcessorEditor::toggleHardTune()
{
    if (auto* param = processor.apvts.getParameter("hard_tune"))
    {
        const bool next = !hardTuneActive;
        param->beginChangeGesture();
        param->setValueNotifyingHost(next ? 1.0f : 0.0f);
        param->endChangeGesture();
        hardTuneActive = next;
        retuneKnob.setHardTuneActive(next);
        canvas.repaint();
    }
}

void KronosonTuneAudioProcessorEditor::applyTheme()
{
    const auto& p = lnf.palette();

    // Fuerza actualizacion de color de texto en todos los ComboBox (fix tema Claro)
    for (auto* box : { &inputTypeBox, &keyBox, &scaleBox })
    {
        box->setColour(juce::ComboBox::backgroundColourId, p.cardAlt);
        box->setColour(juce::ComboBox::outlineColourId, p.border);
        box->setColour(juce::ComboBox::textColourId, p.text);
        box->setColour(juce::ComboBox::arrowColourId, p.textMuted);
        box->sendLookAndFeelChange();
        box->repaint();
    }

    inMeter.refreshTheme();
    outMeter.refreshTheme();
    inMeter.refreshValueText();
    outMeter.refreshValueText();

    for (auto* row : { &flexRow, &humanizeRow, &vibratoRow, &trackingRow,
                       &formantUpRow, &formantDownRow, &sibBalRow, &detuneRow, &mixRow })
    {
        row->refreshTheme();
        row->refreshText();
    }

    for (auto* knob : { &focusFlexKnob, &focusHumanizeKnob, &focusVibratoKnob, &focusTrackingKnob,
                        &focusSibBalKnob, &focusFormantUpKnob, &focusFormantDownKnob, &focusMixKnob })
    {
        knob->refreshTheme();
        knob->refreshText();
    }

    retuneKnob.repaint();
    themeBtn.repaint();
    studioModeBtn.repaint();
    bypassBtn.repaint();
    maximizeBtn.repaint();
    advancedBtn.repaint();
    resizer.repaint();
    canvas.repaint();
    repaint();
}

void KronosonTuneAudioProcessorEditor::updateModeLayout(bool resizeWindow)
{
    retuneKnob.setHeroLayout(!focusMode);
    inMeter.setSlimMode(focusMode);
    outMeter.setSlimMode(focusMode);
    inMeter.refreshTheme();
    outMeter.refreshTheme();

    if (focusMode)
    {
        layoutFocus();
    }
    else
    {
        layoutNormalOrAdvanced();
    }

    for (auto* row : { &flexRow, &humanizeRow, &vibratoRow, &trackingRow,
                       &formantUpRow, &formantDownRow, &sibBalRow, &detuneRow, &mixRow })
    {
        row->refreshText();
    }
    for (auto* knob : { &focusFlexKnob, &focusHumanizeKnob, &focusVibratoKnob, &focusTrackingKnob,
                        &focusSibBalKnob, &focusFormantUpKnob, &focusFormantDownKnob, &focusMixKnob })
    {
        knob->refreshText();
    }

    const int lw = logicalWidth();
    const int lh = logicalHeight();
    const int minW = static_cast<int>(std::lround(lw * 0.65f));
    const int minH = static_cast<int>(std::lround(lh * 0.65f));
    const int maxW = static_cast<int>(std::lround(lw * 1.65f));
    const int maxH = static_cast<int>(std::lround(lh * 1.65f));

    if (resizeWindow)
    {
        applyingModeSize = true;
        constrainer.setFixedAspectRatio(0.0);
        constrainer.setSizeLimits(minW, minH, maxW, maxH);

        const int targetW = juce::jlimit(minW, maxW, static_cast<int>(std::lround(lw * currentScale)));
        const int targetH = juce::jlimit(minH, maxH, static_cast<int>(std::lround(lh * currentScale)));
        setSize(targetW, targetH);

        constrainer.setFixedAspectRatio(static_cast<double>(lw) / static_cast<double>(lh));
        applyingModeSize = false;
    }
    else
    {
        constrainer.setSizeLimits(minW, minH, maxW, maxH);
        constrainer.setFixedAspectRatio(static_cast<double>(lw) / static_cast<double>(lh));
    }

    resized();
    canvas.repaint();
}

void KronosonTuneAudioProcessorEditor::layoutNormalOrAdvanced()
{
    retuneCardRect   = { 24.0f,  74.0f, 224.0f, 320.0f };
    graphCardRect    = { 264.0f, 74.0f, 480.0f, 320.0f };
    levelCardRect    = { 760.0f, 74.0f, 176.0f, 320.0f };
    plotRect         = { 282.0f, 158.0f, 444.0f, 156.0f };
    centsBarRect     = { 282.0f, 328.0f, 444.0f, 20.0f };
    advancedCardRect = advancedOpen ? juce::Rectangle<float>(24.0f, 408.0f, 912.0f, 226.0f)
                                    : juce::Rectangle<float>(24.0f, 408.0f, 912.0f, 48.0f);

    // Header
    inputTypeBox.setBounds(186, 17, 172, 30);
    keyBox.setBounds(368, 17, 86, 30);
    scaleBox.setBounds(464, 17, 178, 30);
    themeBtn.setBounds(674, 17, 34, 30);
    studioModeBtn.setBounds(716, 17, 114, 30);
    bypassBtn.setBounds(838, 17, 98, 30);

    // Maximizar en la esquina superior derecha del panel central
    maximizeBtn.setBounds(696, 86, 30, 28);

    // Perilla protagonista + medidores simetricos
    retuneKnob.setBounds(52, 118, 168, 168);
    inMeter.setBounds(774, 114, 52, 266);
    outMeter.setBounds(870, 114, 52, 266);

    // Ocultar perillas flotantes de Focus
    for (auto* knob : { &focusFlexKnob, &focusHumanizeKnob, &focusVibratoKnob, &focusTrackingKnob,
                        &focusSibBalKnob, &focusFormantUpKnob, &focusFormantDownKnob, &focusMixKnob })
    {
        knob->setVisible(false);
    }

    // Panel inferior colapsado / desplegado
    advancedBtn.setVisible(true);
    advancedBtn.setBounds(38, advancedOpen ? 420 : 418, 114, 28);

    for (auto* row : { &flexRow, &humanizeRow, &vibratoRow, &trackingRow,
                       &formantUpRow, &formantDownRow, &sibBalRow, &detuneRow })
    {
        row->setVisible(advancedOpen);
    }
    mixRow.setVisible(true);

    if (advancedOpen)
    {
        // Columna 1: Timing & Expression
        flexRow.setBounds(42, 482, 246, 36);
        humanizeRow.setBounds(42, 526, 246, 36);
        vibratoRow.setBounds(42, 570, 246, 36);

        // Columna 2: Tracking & Formants
        trackingRow.setBounds(324, 482, 174, 36);
        sibBalRow.setBounds(518, 482, 174, 36);
        formantUpRow.setBounds(324, 526, 174, 36);
        formantDownRow.setBounds(518, 526, 174, 36);

        // Columna 3: Tuning & Mix
        detuneRow.setBounds(728, 482, 190, 36);
        mixRow.setBounds(728, 526, 190, 36);
    }
    else
    {
        mixRow.setBounds(712, 415, 206, 34);
    }
}

void KronosonTuneAudioProcessorEditor::layoutFocus()
{
    graphCardRect      = { 20.0f,  62.0f, 936.0f, 500.0f };
    levelCardRect      = { 966.0f, 62.0f, 96.0f,  500.0f };
    plotRect           = { 26.0f,  126.0f, 924.0f, 428.0f };
    centsBarRect       = { 326.0f, 81.0f,  324.0f, 18.0f  };
    capsuleRect        = { 78.0f,  434.0f, 820.0f, 112.0f };
    focusBottomBarRect = { 20.0f,  568.0f, 1022.0f, 34.0f };

    // Header
    inputTypeBox.setBounds(222, 13, 168, 28);
    keyBox.setBounds(400, 13, 84, 28);
    scaleBox.setBounds(494, 13, 174, 28);
    themeBtn.setBounds(766, 13, 32, 28);
    studioModeBtn.setBounds(806, 13, 112, 28);
    bypassBtn.setBounds(926, 13, 90, 28);
    maximizeBtn.setBounds(1024, 13, 34, 28);

    // Ocultar filas de Advanced salvo Detune en la barra inferior
    advancedBtn.setVisible(false);
    for (auto* row : { &flexRow, &humanizeRow, &vibratoRow, &trackingRow,
                       &formantUpRow, &formantDownRow, &sibBalRow, &mixRow })
    {
        row->setVisible(false);
    }
    detuneRow.setVisible(true);
    detuneRow.setBounds(680, 568, 174, 32);

    // Medidores delgados en el borde derecho
    inMeter.setBounds(971, 88, 32, 462);
    outMeter.setBounds(1025, 88, 32, 462);

    // Capsula flotante curvada estilo FabFilter: 4 perillas izq + Retune push central + 4 perillas der
    focusFlexKnob.setBounds(98, 458, 68, 76);
    focusHumanizeKnob.setBounds(176, 458, 68, 76);
    focusVibratoKnob.setBounds(254, 458, 68, 76);
    focusTrackingKnob.setBounds(332, 458, 68, 76);

    retuneKnob.setBounds(445, 435, 86, 86);

    focusSibBalKnob.setBounds(576, 458, 68, 76);
    focusFormantUpKnob.setBounds(654, 458, 68, 76);
    focusFormantDownKnob.setBounds(732, 458, 68, 76);
    focusMixKnob.setBounds(810, 458, 68, 76);

    for (auto* knob : { &focusFlexKnob, &focusHumanizeKnob, &focusVibratoKnob, &focusTrackingKnob,
                        &focusSibBalKnob, &focusFormantUpKnob, &focusFormantDownKnob, &focusMixKnob })
    {
        knob->setVisible(true);
    }
}

void KronosonTuneAudioProcessorEditor::timerCallback()
{
    dispDetectedMidi = processor.uiDetectedMidi.load(std::memory_order_relaxed);
    dispTargetMidi   = processor.uiTargetMidi.load(std::memory_order_relaxed);
    const float outMidi = processor.uiOutputMidi.load(std::memory_order_relaxed);
    dispCentsErr     = processor.uiCentsError.load(std::memory_order_relaxed);
    dispShiftCents   = processor.uiShiftCents.load(std::memory_order_relaxed);
    dispSib          = processor.uiSibilant.load(std::memory_order_relaxed);

    const float rawHum = processor.uiHumanizeAct.load(std::memory_order_relaxed);
    const float rawFlex = processor.uiFlexAct.load(std::memory_order_relaxed);
    dispHumAct  = (rawHum > dispHumAct) ? rawHum : (dispHumAct * 0.84f);
    dispFlexAct = (rawFlex > dispFlexAct) ? rawFlex : (dispFlexAct * 0.84f);

    if (auto* ht = processor.apvts.getRawParameterValue("hard_tune"))
    {
        const bool nextHt = ht->load(std::memory_order_relaxed) > 0.5f;
        if (nextHt != hardTuneActive)
        {
            hardTuneActive = nextHt;
            retuneKnob.setHardTuneActive(nextHt);
        }
    }
    retuneKnob.tickAnimation();

    currentKey      = juce::jlimit(0, 11, keyBox.getSelectedItemIndex());
    currentScaleIdx = juce::jlimit(0, 6, scaleBox.getSelectedItemIndex());
    currentStudio   = studioModeBtn.getToggleState();
    currentBypass   = bypassBtn.getToggleState();

    const double sr = std::max(8000.0, processor.uiSampleRate.load(std::memory_order_relaxed));
    const int latSamp = processor.uiLatencySamp.load(std::memory_order_relaxed);
    dispLatencyMs = static_cast<int>(std::lround(static_cast<double>(latSamp) * 1000.0 / sr));

    // Intercambia picos, envolvente de onda y banderas de clip desde el ultimo frame
    const float inPeak  = processor.uiInPeak.exchange(0.0f, std::memory_order_relaxed);
    const float outPeak = processor.uiOutPeak.exchange(0.0f, std::memory_order_relaxed);
    const float wMin    = processor.uiWaveMin.exchange(0.0f, std::memory_order_relaxed);
    const float wMax    = processor.uiWaveMax.exchange(0.0f, std::memory_order_relaxed);
    const bool  inClip  = processor.uiInClip.exchange(false, std::memory_order_relaxed);
    const bool  outClip = processor.uiOutClip.exchange(false, std::memory_order_relaxed);

    inMeter.setLevel(inPeak, inClip);
    outMeter.setLevel(outPeak, outClip);

    // Suavizado vertical inteligente del visor de notas
    if (dispDetectedMidi >= 0.0f)
    {
        if (std::abs(dispDetectedMidi - smoothedCenterMidi) > 6.5f)
            smoothedCenterMidi = dispDetectedMidi;
        else
            smoothedCenterMidi += 0.08f * (dispDetectedMidi - smoothedCenterMidi);
    }

    graphHistory[static_cast<size_t>(graphWriteIdx)] = {
        dispDetectedMidi,
        outMidi,
        wMin,
        wMax,
        dispSib > 0.35f
    };
    graphWriteIdx = (graphWriteIdx + 1) % kGraphPoints;

    canvas.repaint();
}

void KronosonTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(lnf.palette().bg);
}

void KronosonTuneAudioProcessorEditor::paintCanvas(juce::Graphics& g)
{
    const auto& p = lnf.palette();
    g.fillAll(p.bg);

    if (focusMode)
        paintFocus(g);
    else
        paintNormalOrAdvanced(g);
}

void KronosonTuneAudioProcessorEditor::paintLedDot(juce::Graphics& g, juce::Point<float> pos,
                                                   const juce::String& label, float activity,
                                                   juce::Colour onCol, bool rightAlign)
{
    const auto& p = lnf.palette();
    const float act = juce::jlimit(0.0f, 1.0f, activity);
    const bool lit = (act > 0.05f);

    if (lit)
    {
        g.setColour(onCol.withAlpha(0.24f * act));
        g.fillEllipse(pos.x - 6.0f, pos.y - 6.0f, 12.0f, 12.0f);
    }

    g.setColour(lit ? onCol.withAlpha(0.45f + 0.55f * act) : p.track);
    g.fillEllipse(pos.x - 3.3f, pos.y - 3.3f, 6.6f, 6.6f);

    g.setColour(lit ? p.text : p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    if (rightAlign)
        g.drawText(label, static_cast<int>(pos.x) - 108, static_cast<int>(pos.y) - 8, 98, 16, juce::Justification::centredRight, false);
    else
        g.drawText(label, static_cast<int>(pos.x) + 10, static_cast<int>(pos.y) - 8, 96, 16, juce::Justification::centredLeft, false);
}

void KronosonTuneAudioProcessorEditor::paintCentsMeter(juce::Graphics& g, juce::Rectangle<float> barArea)
{
    const auto& p = lnf.palette();
    const bool voiced = (dispDetectedMidi >= 0.0f && dispSib <= 0.35f);

    const float barL = barArea.getX() + 28.0f;
    const float barR = barArea.getRight() - 40.0f;
    const float barMid = 0.5f * (barL + barR);
    const float barY = barArea.getCentreY();

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(9.5f, false));
    g.drawText("-50", static_cast<int>(barArea.getX()), static_cast<int>(barY - 7.0f), 24, 14, juce::Justification::centredLeft, false);
    g.drawText("+50 ct", static_cast<int>(barR + 5.0f), static_cast<int>(barY - 7.0f), 36, 14, juce::Justification::centredLeft, false);

    g.setColour(p.track);
    g.fillRoundedRectangle(barL, barY - 1.2f, barR - barL, 2.4f, 1.2f);

    // Subtle quarter ticks
    g.setColour(p.textMuted.withAlpha(0.32f));
    for (float f : { -0.5f, 0.5f })
    {
        const float tx = barMid + f * ((barR - barL) * 0.5f);
        g.fillRect(tx - 0.5f, barY - 3.0f, 1.0f, 6.0f);
    }

    // Center 0 ct reference notch
    g.setColour(p.textMuted.withAlpha(0.75f));
    g.fillRect(barMid - 0.6f, barY - 5.2f, 1.2f, 10.4f);

    if (voiced)
    {
        const float errNorm = juce::jlimit(-1.0f, 1.0f, dispCentsErr / 50.0f);
        const float mx = barMid + errNorm * ((barR - barL) * 0.5f);
        const auto mCol = hardTuneActive ? p.snapColor : p.accent;

        g.setColour(mCol.withAlpha(0.28f));
        g.fillRoundedRectangle(mx - 4.0f, barY - 6.5f, 8.0f, 13.0f, 2.5f);
        g.setColour(mCol);
        g.fillRoundedRectangle(mx - 1.7f, barY - 6.5f, 3.4f, 13.0f, 1.5f);
    }
}

void KronosonTuneAudioProcessorEditor::paintPitchGraph(juce::Graphics& g, juce::Rectangle<float> plotArea, bool isFocus)
{
    const auto& p = lnf.palette();

    const float gutterW = isFocus ? 40.0f : 36.0f;
    const float plotLeft = plotArea.getX() + gutterW;
    const float plotW = plotArea.getRight() - plotLeft;
    const float plotH = plotArea.getHeight();
    const float halfSpanSt = isFocus ? 5.2f : 3.2f;
    const float minMidi = smoothedCenterMidi - halfSpanSt;
    const float maxMidi = smoothedCenterMidi + halfSpanSt;
    const float midiSpan = maxMidi - minMidi;

    auto yForMidi = [&](float m) -> float
    {
        const float norm = (m - minMidi) / midiSpan;
        return plotArea.getBottom() - norm * plotH;
    };

    // Bandas suaves por nota (resalta las notas permitidas en la escala actual)
    const int firstNote = static_cast<int>(std::floor(minMidi)) - 1;
    const int lastNote  = static_cast<int>(std::ceil(maxMidi)) + 1;

    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(juce::Rectangle<float>(plotLeft, plotArea.getY(), plotW, plotH).toNearestInt());

        for (int n = firstNote; n <= lastNote; ++n)
        {
            const float yTop = yForMidi(static_cast<float>(n) + 0.5f);
            const float yBot = yForMidi(static_cast<float>(n) - 0.5f);
            if (isNoteInScale(n, currentKey, currentScaleIdx))
            {
                g.setColour(p.accent.withAlpha(lnf.isDarkMode() ? (isFocus ? 0.045f : 0.032f)
                                                                : (isFocus ? 0.055f : 0.038f)));
                g.fillRect(plotLeft, yTop, plotW, yBot - yTop);
            }
        }

        // Lineas verticales de referencia temporal en Modo Focus
        if (isFocus)
        {
            g.setColour(p.gridLine.withAlpha(0.55f));
            const int vDivs = 8;
            for (int v = 1; v < vDivs; ++v)
            {
                const float vx = plotLeft + (static_cast<float>(v) / static_cast<float>(vDivs)) * plotW;
                g.drawVerticalLine(static_cast<int>(std::lround(vx)), plotArea.getY(), plotArea.getBottom());
            }
        }
    }

    // Lineas horizontales de semitonos y etiquetas con bemoles/sostenidos correctos
    g.setFont(lnf.makeFont(isFocus ? 10.5f : 9.8f, false));
    for (int n = firstNote; n <= lastNote; ++n)
    {
        const float y = yForMidi(static_cast<float>(n));
        if (y < plotArea.getY() + 6.0f || y > plotArea.getBottom() - 6.0f)
            continue;

        const bool inScale = isNoteInScale(n, currentKey, currentScaleIdx);
        g.setColour(inScale ? p.gridLine.brighter(lnf.isDarkMode() ? 0.14f : -0.05f) : p.gridLine.withAlpha(0.5f));
        g.drawHorizontalLine(static_cast<int>(std::lround(y)), plotLeft, plotArea.getRight());

        g.setColour(inScale ? p.textMuted : p.textMuted.withAlpha(0.45f));
        g.drawText(formatNoteName(n, currentKey, currentScaleIdx),
                   static_cast<int>(plotArea.getX()), static_cast<int>(y - 7.0f),
                   static_cast<int>(gutterW - 6.0f), 14,
                   juce::Justification::centredRight, false);
    }

    // Contenido dinamico recortado dentro del lienzo
    {
        juce::Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(juce::Rectangle<float>(plotLeft, plotArea.getY(), plotW, plotH).toNearestInt());

        // En Modo Focus: envolvente de onda de voz en vivo al fondo
        if (isFocus)
        {
            const float waveCy = plotArea.getY() + plotH * 0.42f;
            const float waveAmp = plotH * 0.34f;

            juce::Path waveTop, waveBot;
            for (int i = 0; i < kGraphPoints; ++i)
            {
                const auto& pt = graphHistory[static_cast<size_t>((graphWriteIdx + i) % kGraphPoints)];
                const float x = plotLeft + (static_cast<float>(i) / static_cast<float>(kGraphPoints - 1)) * plotW;
                const float yHi = waveCy - juce::jlimit(0.0f, 1.0f, std::abs(pt.waveMax) * 1.15f) * waveAmp;
                const float yLo = waveCy + juce::jlimit(0.0f, 1.0f, std::abs(pt.waveMin) * 1.15f) * waveAmp;

                if (i == 0)
                {
                    waveTop.startNewSubPath(x, yHi);
                    waveBot.startNewSubPath(x, yLo);
                }
                else
                {
                    waveTop.lineTo(x, yHi);
                    waveBot.lineTo(x, yLo);
                }
            }

            juce::Path waveFill = waveTop;
            for (int i = kGraphPoints - 1; i >= 0; --i)
            {
                const auto& pt = graphHistory[static_cast<size_t>((graphWriteIdx + i) % kGraphPoints)];
                const float x = plotLeft + (static_cast<float>(i) / static_cast<float>(kGraphPoints - 1)) * plotW;
                const float yLo = waveCy + juce::jlimit(0.0f, 1.0f, std::abs(pt.waveMin) * 1.15f) * waveAmp;
                waveFill.lineTo(x, yLo);
            }
            waveFill.closeSubPath();

            g.setColour(p.waveFill);
            g.fillPath(waveFill);
            g.setColour(p.waveStroke);
            g.strokePath(waveTop, juce::PathStrokeType(1.0f));
            g.strokePath(waveBot, juce::PathStrokeType(1.0f));
        }

        // Bandas discretas para frames sibilantes protegidos por SIB BYPASS
        const float colW = std::max(2.0f, plotW / static_cast<float>(kGraphPoints - 1));
        for (int i = 0; i < kGraphPoints; ++i)
        {
            const auto& pt = graphHistory[static_cast<size_t>((graphWriteIdx + i) % kGraphPoints)];
            if (!pt.isSib)
                continue;
            const float x = plotLeft + (static_cast<float>(i) / static_cast<float>(kGraphPoints - 1)) * plotW;
            g.setColour(p.sibColor.withAlpha(isFocus ? 0.085f : 0.06f));
            g.fillRect(x, plotArea.getY(), colW + 0.5f, plotH);
        }

        // Curvas cruda (gris) y afinada (menta / ambar SNAP), cortando trazos ante saltos bruscos
        juce::Path rawPath, outPath;
        bool rawOpen = false;
        bool outOpen = false;
        float prevRaw = -1.0f;
        float prevOut = -1.0f;
        float lastOutX = -1.0f;
        float lastOutY = -1.0f;

        for (int i = 0; i < kGraphPoints; ++i)
        {
            const auto& pt = graphHistory[static_cast<size_t>((graphWriteIdx + i) % kGraphPoints)];
            const float x = plotLeft + (static_cast<float>(i) / static_cast<float>(kGraphPoints - 1)) * plotW;

            if (pt.rawMidi >= 0.0f && !pt.isSib)
            {
                const float y = yForMidi(pt.rawMidi);
                if (!rawOpen || std::abs(pt.rawMidi - prevRaw) > 2.2f)
                {
                    rawPath.startNewSubPath(x, y);
                    rawOpen = true;
                }
                else
                {
                    rawPath.lineTo(x, y);
                }
                prevRaw = pt.rawMidi;
            }
            else
            {
                rawOpen = false;
            }

            if (pt.outMidi >= 0.0f && !pt.isSib)
            {
                const float y = yForMidi(pt.outMidi);
                if (!outOpen || std::abs(pt.outMidi - prevOut) > 2.2f)
                {
                    outPath.startNewSubPath(x, y);
                    outOpen = true;
                }
                else
                {
                    outPath.lineTo(x, y);
                }
                prevOut = pt.outMidi;
                lastOutX = x;
                lastOutY = y;
            }
            else
            {
                outOpen = false;
            }
        }

        const auto activeCurveCol = hardTuneActive ? p.snapColor : p.accent;

        if (!rawPath.isEmpty())
        {
            g.setColour(p.rawCurve.withAlpha(isFocus ? 0.90f : 0.85f));
            g.strokePath(rawPath, juce::PathStrokeType(isFocus ? 1.5f : 1.3f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        if (!outPath.isEmpty())
        {
            g.setColour(activeCurveCol.withAlpha(lnf.isDarkMode() ? 0.20f : 0.14f));
            g.strokePath(outPath, juce::PathStrokeType(isFocus ? 6.0f : 4.8f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setColour(activeCurveCol);
            g.strokePath(outPath, juce::PathStrokeType(isFocus ? 2.4f : 2.1f,
                                                       juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }

        // Punto luminoso en vivo al final de la curva corregida
        if (dispDetectedMidi >= 0.0f && dispSib <= 0.35f && lastOutX >= 0.0f)
        {
            g.setColour(activeCurveCol.withAlpha(0.28f));
            g.fillEllipse(lastOutX - 7.5f, lastOutY - 7.5f, 15.0f, 15.0f);
            g.setColour(p.thumb);
            g.fillEllipse(lastOutX - 3.6f, lastOutY - 3.6f, 7.2f, 7.2f);
            g.setColour(activeCurveCol);
            g.drawEllipse(lastOutX - 3.6f, lastOutY - 3.6f, 7.2f, 7.2f, 1.5f);
        }
    }
}

void KronosonTuneAudioProcessorEditor::paintNormalOrAdvanced(juce::Graphics& g)
{
    const auto& p = lnf.palette();

    // Wordmark en cabecera
    g.setColour(p.text);
    g.setFont(lnf.makeFont(17.5f, true));
    g.drawText("Kronoson", 24, 17, 86, 30, juce::Justification::centredLeft, false);
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(17.5f, false));
    g.drawText("Tune", 110, 17, 56, 30, juce::Justification::centredLeft, false);

    // Tarjetas principales
    drawRoundedCard(g, retuneCardRect, p, 12.0f);
    drawRoundedCard(g, graphCardRect, p, 12.0f);
    drawRoundedCard(g, levelCardRect, p, 12.0f);
    drawRoundedCard(g, advancedCardRect, p, 12.0f);

    // --- Tarjeta izquierda: RETUNE SPEED + SNAP ---
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("RETUNE SPEED", 40, 88, 124, 16, juce::Justification::centredLeft, false);

    if (hardTuneActive)
    {
        const juce::Rectangle<float> pill(166.0f, 86.0f, 66.0f, 18.0f);
        g.setColour(p.snapColor.withAlpha(lnf.isDarkMode() ? 0.20f : 0.14f));
        g.fillRoundedRectangle(pill, 5.0f);
        g.setColour(p.snapColor.withAlpha(0.75f));
        g.drawRoundedRectangle(pill, 5.0f, 1.0f);
        g.setColour(p.snapColor);
        g.setFont(lnf.makeFont(8.8f, true));
        g.drawText("SNAP ON", pill.toNearestInt(), juce::Justification::centred, false);
    }

    const double savedMs = retuneKnob.getValue();
    const juce::String savedStr = (savedMs < 10.0) ? juce::String(savedMs, 1)
                                                   : juce::String(static_cast<int>(std::lround(savedMs)));

    if (hardTuneActive)
    {
        g.setColour(p.snapColor);
        g.setFont(lnf.makeFont(28.0f, true));
        g.drawText("0", 52, 292, 92, 34, juce::Justification::centredRight, false);
        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(12.5f, false));
        g.drawText("ms", 148, 300, 34, 24, juce::Justification::centredLeft, false);
        g.setFont(lnf.makeFont(9.8f, false));
        g.drawText("Saved: " + savedStr + " ms", 40, 326, 192, 16, juce::Justification::centred, false);
    }
    else
    {
        g.setColour(p.text);
        g.setFont(lnf.makeFont(28.0f, true));
        g.drawText(savedStr, 52, 294, 88, 34, juce::Justification::centredRight, false);
        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(12.5f, false));
        g.drawText("ms", 144, 302, 36, 24, juce::Justification::centredLeft, false);
    }

    const float humLed = (humanizeRow.slider.getValue() > 0.5) ? juce::jmax(0.22f, dispHumAct) : 0.0f;
    const float flexLed = (flexRow.slider.getValue() > 0.5) ? juce::jmax(0.22f, dispFlexAct) : 0.0f;
    paintLedDot(g, { 48.0f, 368.0f },  "Humanize",  humLed,  hardTuneActive ? p.textMuted : p.accent, false);
    paintLedDot(g, { 226.0f, 368.0f }, "Flex-tune", flexLed, hardTuneActive ? p.textMuted : p.accent, true);

    // --- Tarjeta central: TARGET NOTE + grafica + barra cents + estado ---
    const bool voiced = (dispDetectedMidi >= 0.0f && dispSib <= 0.35f);
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("TARGET NOTE", 282, 88, 120, 14, juce::Justification::centredLeft, false);
    g.drawText("DETECTED", 582, 88, 102, 14, juce::Justification::centredRight, false);

    g.setColour(voiced ? p.text : p.textMuted);
    g.setFont(lnf.makeFont(42.0f, true));
    const juce::String noteTxt = voiced
        ? formatNoteName(static_cast<int>(std::lround(dispTargetMidi >= 0.0f ? dispTargetMidi : dispDetectedMidi)),
                         currentKey, currentScaleIdx)
        : "--";
    g.drawText(noteTxt, 282, 102, 160, 48, juce::Justification::centredLeft, false);

    if (voiced)
    {
        const int rCents = static_cast<int>(std::lround(dispCentsErr));
        const juce::String cTxt = (rCents > 0 ? "+" : "") + juce::String(rCents) + " ct";
        g.setColour(hardTuneActive ? p.snapColor : p.accent);
        g.setFont(lnf.makeFont(22.5f, false));
        g.drawText(cTxt, 540, 108, 144, 30, juce::Justification::centredRight, false);
    }
    else
    {
        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(12.0f, true));
        g.drawText(currentBypass ? "BYPASSED" : (dispSib > 0.35f ? "SIBILANT" : "WAITING"),
                   560, 112, 124, 24, juce::Justification::centredRight, false);
    }

    paintPitchGraph(g, plotRect, false);
    paintCentsMeter(g, centsBarRect);

    paintLedDot(g, { 288.0f, 370.0f }, "SIB BYPASS", dispSib > 0.35f ? 1.0f : 0.0f, p.sibColor, false);

    g.setColour(currentStudio ? p.accent : p.textMuted);
    g.setFont(lnf.makeFont(9.8f, true));
    const juce::String latTxt = (currentStudio ? "STUDIO  " : "LIVE  ") + juce::String(dispLatencyMs) + " ms";
    g.drawText(latTxt, 580, 361, 146, 18, juce::Justification::centredRight, false);

    // --- Tarjeta derecha: LEVEL + escala compartida (+12 / 0 / -24) ---
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(10.0f, true));
    g.drawText("LEVEL", 776, 88, 144, 16, juce::Justification::centredLeft, false);

    g.setColour(p.textMuted.withAlpha(0.88f));
    g.setFont(lnf.makeFont(9.0f, false));
    g.drawText("+12", 826, 119, 44, 14, juce::Justification::centred, false);
    g.drawText("0",   826, 188, 44, 14, juce::Justification::centred, false);
    g.drawText("-24", 826, 325, 44, 14, juce::Justification::centred, false);

    // --- Panel inferior Advanced ---
    if (advancedOpen)
    {
        g.setColour(p.border.withAlpha(0.7f));
        g.drawVerticalLine(306, 462, 608);
        g.drawVerticalLine(710, 462, 608);

        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(10.0f, true));
        g.drawText("TIMING & EXPRESSION", 42, 460, 246, 14, juce::Justification::centredLeft, false);
        g.drawText("TRACKING & FORMANTS", 324, 460, 368, 14, juce::Justification::centredLeft, false);
        g.drawText("TUNING & MIX",        728, 460, 190, 14, juce::Justification::centredLeft, false);

        g.setColour(p.textMuted.withAlpha(0.70f));
        g.setFont(lnf.makeFont(9.5f, false));
        const auto footer = juce::String::fromUTF8("Signalsmith Stretch  \xE2\x80\xA2  Anti-Aliased YIN  \xE2\x80\xA2  Phase-coherent stereo  \xE2\x80\xA2  v0.3");
        g.drawText(footer, 324, 594, 594, 18, juce::Justification::centredRight, false);
    }
}

void KronosonTuneAudioProcessorEditor::paintFocus(juce::Graphics& g)
{
    const auto& p = lnf.palette();

    // Header
    g.setColour(p.text);
    g.setFont(lnf.makeFont(17.0f, true));
    g.drawText("Kronoson", 22, 13, 82, 28, juce::Justification::centredLeft, false);
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(17.0f, false));
    g.drawText("Tune", 104, 13, 48, 28, juce::Justification::centredLeft, false);

    const juce::Rectangle<float> badge(156.0f, 18.0f, 52.0f, 18.0f);
    g.setColour(p.accent.withAlpha(lnf.isDarkMode() ? 0.14f : 0.10f));
    g.fillRoundedRectangle(badge, 5.0f);
    g.setColour(p.accent.withAlpha(0.65f));
    g.drawRoundedRectangle(badge, 5.0f, 1.0f);
    g.setColour(p.accent);
    g.setFont(lnf.makeFont(8.8f, true));
    g.drawText("FOCUS", badge.toNearestInt(), juce::Justification::centred, false);

    // Lienzo grafico principal + tira delgada de medidores
    drawRoundedCard(g, graphCardRect, p, 12.0f);
    drawRoundedCard(g, levelCardRect, p, 12.0f);

    // Lecturas flotantes superiores (Target Note | Cents Bar | Detected)
    const bool voiced = (dispDetectedMidi >= 0.0f && dispSib <= 0.35f);
    const juce::String noteTxt = voiced
        ? formatNoteName(static_cast<int>(std::lround(dispTargetMidi >= 0.0f ? dispTargetMidi : dispDetectedMidi)),
                         currentKey, currentScaleIdx)
        : "--";

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(9.5f, true));
    g.drawText("TARGET NOTE", 40, 72, 110, 12, juce::Justification::centredLeft, false);
    g.setColour(voiced ? p.text : p.textMuted);
    g.setFont(lnf.makeFont(30.0f, true));
    g.drawText(noteTxt, 40, 82, 120, 34, juce::Justification::centredLeft, false);

    paintCentsMeter(g, centsBarRect);

    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(9.5f, true));
    g.drawText("DETECTED", 826, 72, 112, 12, juce::Justification::centredRight, false);

    if (voiced)
    {
        const int rCents = static_cast<int>(std::lround(dispCentsErr));
        const juce::String cTxt = (rCents > 0 ? "+" : "") + juce::String(rCents) + " ct";
        g.setColour(hardTuneActive ? p.snapColor : p.accent);
        g.setFont(lnf.makeFont(22.0f, false));
        g.drawText(cTxt, 796, 84, 142, 28, juce::Justification::centredRight, false);
    }
    else
    {
        g.setColour(p.textMuted);
        g.setFont(lnf.makeFont(11.5f, true));
        g.drawText(currentBypass ? "BYPASSED" : (dispSib > 0.35f ? "SIBILANT" : "WAITING"),
                   810, 89, 128, 22, juce::Justification::centredRight, false);
    }

    // Grafica de onda + notas a pantalla completa
    paintPitchGraph(g, plotRect, true);

    // Capsula flotante translúcida curvada (estilo FabFilter Pro-Q)
    const auto capsulePath = makeFabCapsulePath(capsuleRect, 22.0f, 102.0f);
    juce::DropShadow shadow(juce::Colours::black.withAlpha(lnf.isDarkMode() ? 0.55f : 0.16f), 18, { 0, 6 });
    shadow.drawForPath(g, capsulePath);

    g.setColour(p.capsuleBg);
    g.fillPath(capsulePath);
    g.setColour(p.capsuleBorder);
    g.strokePath(capsulePath, juce::PathStrokeType(1.15f));

    // Lineas divisorias internas en la capsula
    g.setColour(p.border.withAlpha(0.75f));
    g.drawVerticalLine(414, capsuleRect.getY() + 24.0f, capsuleRect.getBottom() - 16.0f);
    g.drawVerticalLine(562, capsuleRect.getY() + 24.0f, capsuleRect.getBottom() - 16.0f);

    // Etiqueta y valor de la perilla central Retune / SNAP dentro del domo
    g.setColour(hardTuneActive ? p.snapColor : p.textMuted);
    g.setFont(lnf.makeFont(9.0f, true));
    g.drawText(hardTuneActive ? "SNAP ON" : "RETUNE", 436, 421, 104, 13, juce::Justification::centred, false);

    const double savedMs = retuneKnob.getValue();
    const juce::String savedStr = (savedMs < 10.0) ? juce::String(savedMs, 1)
                                                   : juce::String(static_cast<int>(std::lround(savedMs)));
    g.setColour(hardTuneActive ? p.snapColor : p.text);
    g.setFont(lnf.makeFont(10.8f, true));
    g.drawText(hardTuneActive ? ("0 ms  (" + savedStr + ")") : (savedStr + " ms"),
               424, 521, 128, 17, juce::Justification::centred, false);

    // Tira de medidores delgada derecha
    g.setColour(p.textMuted);
    g.setFont(lnf.makeFont(9.5f, true));
    g.drawText("LEVEL", 970, 70, 88, 14, juce::Justification::centred, false);

    g.setColour(p.textMuted.withAlpha(0.82f));
    g.setFont(lnf.makeFont(8.4f, false));
    g.drawText("+12", 1002, 93,  24, 12, juce::Justification::centred, false);
    g.drawText("0",   1002, 228, 24, 12, juce::Justification::centred, false);
    g.drawText("-24", 1002, 496, 24, 12, juce::Justification::centred, false);

    // Barra inferior de estado en Modo Focus
    paintLedDot(g, { 34.0f,  585.0f }, "SIB BYPASS", dispSib > 0.35f ? 1.0f : 0.0f, p.sibColor, false);
    paintLedDot(g, { 150.0f, 585.0f }, "Humanize",   (humanizeRow.slider.getValue() > 0.5) ? juce::jmax(0.20f, dispHumAct) : 0.0f,
                hardTuneActive ? p.textMuted : p.accent, false);
    paintLedDot(g, { 260.0f, 585.0f }, "Flex-tune",  (flexRow.slider.getValue() > 0.5) ? juce::jmax(0.20f, dispFlexAct) : 0.0f,
                hardTuneActive ? p.textMuted : p.accent, false);
    paintLedDot(g, { 370.0f, 585.0f }, "SNAP 0 ms",  hardTuneActive ? 1.0f : 0.0f, p.snapColor, false);

    g.setColour(p.textMuted.withAlpha(0.80f));
    g.setFont(lnf.makeFont(9.5f, true));
    const auto statusTxt = juce::String::fromUTF8((currentStudio ? "STUDIO " : "LIVE "))
                         + juce::String(dispLatencyMs) + " ms  "
                         + juce::String::fromUTF8("\xE2\x80\xA2  v0.3");
    g.drawText(statusTxt, 868, 575, 174, 20, juce::Justification::centredRight, false);
}

void KronosonTuneAudioProcessorEditor::resized()
{
    const int lw = logicalWidth();
    const int lh = logicalHeight();
    const int w = getWidth();
    const int h = getHeight();

    canvas.setBounds(0, 0, lw, lh);
    if (lw > 0 && lh > 0 && w > 0 && h > 0)
    {
        const float sx = static_cast<float>(w) / static_cast<float>(lw);
        const float sy = static_cast<float>(h) / static_cast<float>(lh);
        canvas.setTransform(juce::AffineTransform::scale(sx, sy));

        if (!applyingModeSize && w > 120)
        {
            currentScale = juce::jlimit(0.65f, 1.65f, sx);
            processor.uiScale.store(currentScale, std::memory_order_relaxed);
        }
    }

    resizer.setBounds(w - 18, h - 18, 18, 18);
    resizer.toFront(false);
}
