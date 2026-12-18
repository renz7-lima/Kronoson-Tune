#include "PluginEditor.h"

namespace
{
juce::String midiToNoteName(float midiVal)
{
    if (midiVal < 0.0f)
        return "--";
    static const char* names[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
    const int n = static_cast<int>(std::lround(midiVal));
    const int pc = ((n % 12) + 12) % 12;
    return juce::String(names[pc]);
}

juce::String midiToNoteWithOctave(float midiVal)
{
    if (midiVal < 0.0f)
        return "IDLE";
    const int n = static_cast<int>(std::lround(midiVal));
    const int octave = (n / 12) - 1;
    return midiToNoteName(midiVal) + juce::String(octave);
}
} // namespace

KronosonTuneAudioProcessorEditor::KronosonTuneAudioProcessorEditor(KronosonTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lnf);

    inputTypeBox.addItemList({ "Soprano", "Alto / Tenor", "Low Male", "Instrument" }, 1);
    keyBox.addItemList({ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 1);
    scaleBox.addItemList({ "Chromatic", "Major", "Minor", "Harmonic Minor", "Dorian", "Min Pentatonic", "Maj Pentatonic" }, 1);

    addAndMakeVisible(inputTypeBox);
    addAndMakeVisible(keyBox);
    addAndMakeVisible(scaleBox);
    addAndMakeVisible(studioBtn);
    addAndMakeVisible(bypassBtn);

    setupKnob(retuneSlider,      retuneLabel,      "RETUNE SPEED", " ms");
    setupKnob(flexSlider,        flexLabel,        "FLEX-TUNE",    " %");
    setupKnob(humanizeSlider,    humanizeLabel,    "HUMANIZE",     " %");
    setupKnob(vibratoSlider,     vibratoLabel,     "VIBRATO",      " %");

    setupKnob(trackingSlider,    trackingLabel,    "TRACKING",     " %");
    setupKnob(sibBalSlider,      sibBalLabel,      "SIBILANT BAL", " dB");
    setupKnob(formantUpSlider,   formantUpLabel,   "FORMANT UP",   " %");
    setupKnob(formantDownSlider, formantDownLabel, "FORMANT DOWN", " %");

    setupBottomSlider(detuneSlider, detuneLabel, "DETUNE",      " ct");
    setupBottomSlider(mixSlider,    mixLabel,    "MIX",         " %");
    setupBottomSlider(outputSlider, outputLabel, "OUTPUT GAIN", " dB");

    auto& apvts = audioProcessor.apvts;
    inputTypeAtt   = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "input_type", inputTypeBox);
    keyAtt         = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "key", keyBox);
    scaleAtt       = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(apvts, "scale", scaleBox);
    studioAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "studio_mode", studioBtn);
    bypassAtt      = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(apvts, "bypass", bypassBtn);

    retuneAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "retune", retuneSlider);
    flexAtt        = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "flex_tune", flexSlider);
    humanizeAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "humanize", humanizeSlider);
    vibratoAtt     = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "vibrato", vibratoSlider);

    trackingAtt    = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "tracking", trackingSlider);
    sibBalAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "sibilant_bal", sibBalSlider);
    formantUpAtt   = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "formant_up", formantUpSlider);
    formantDownAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "formant_down", formantDownSlider);

    detuneAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "detune", detuneSlider);
    mixAtt         = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "mix", mixSlider);
    outputAtt      = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(apvts, "output_gain", outputSlider);

    setSize(760, 440);
    startTimerHz(30);
}

KronosonTuneAudioProcessorEditor::~KronosonTuneAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void KronosonTuneAudioProcessorEditor::setupKnob(juce::Slider& slider, juce::Label& label,
                                                 const juce::String& text, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 76, 18);
    slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centred);
    label.setColour(juce::Label::textColourId, KronosonLookAndFeel::textMuted());
    label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(label);
}

void KronosonTuneAudioProcessorEditor::setupBottomSlider(juce::Slider& slider, juce::Label& label,
                                                         const juce::String& text, const juce::String& suffix)
{
    slider.setSliderStyle(juce::Slider::LinearHorizontal);
    slider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 64, 20);
    slider.setTextValueSuffix(suffix);
    addAndMakeVisible(slider);

    label.setText(text, juce::dontSendNotification);
    label.setJustificationType(juce::Justification::centredLeft);
    label.setColour(juce::Label::textColourId, KronosonLookAndFeel::textMuted());
    label.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    addAndMakeVisible(label);
}

void KronosonTuneAudioProcessorEditor::timerCallback()
{
    dispDetectedMidi = audioProcessor.uiDetectedMidi.load(std::memory_order_relaxed);
    dispTargetMidi   = audioProcessor.uiTargetMidi.load(std::memory_order_relaxed);
    dispShiftCents   = audioProcessor.uiShiftCents.load(std::memory_order_relaxed);
    dispSibilant     = audioProcessor.uiSibilant.load(std::memory_order_relaxed);
    dispInputRms     = audioProcessor.uiInputRms.load(std::memory_order_relaxed);

    const double sr = std::max(8000.0, audioProcessor.uiSampleRate.load(std::memory_order_relaxed));
    const int lat = audioProcessor.uiLatencySamp.load(std::memory_order_relaxed);
    dispLatencyMs = static_cast<float>(lat * 1000.0 / sr);

    repaint(266, 70, 228, 250);
}

void KronosonTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(KronosonLookAndFeel::bgObsidian());

    // Header bar background
    g.setColour(KronosonLookAndFeel::panelDark());
    g.fillRoundedRectangle(16.0f, 12.0f, 728.0f, 44.0f, 8.0f);
    g.setColour(KronosonLookAndFeel::borderSubtle());
    g.drawRoundedRectangle(16.0f, 12.0f, 728.0f, 44.0f, 8.0f, 1.0f);

    // Brand wordmark
    g.setColour(KronosonLookAndFeel::textMain());
    g.setFont(juce::Font(juce::FontOptions(16.0f, juce::Font::bold)));
    g.drawText("KRONOSON", 28, 12, 95, 44, juce::Justification::centredLeft);
    g.setColour(KronosonLookAndFeel::amber());
    g.drawText("TUNE", 118, 12, 58, 44, juce::Justification::centredLeft);

    // Card panels (Left, Center, Right, Bottom)
    const auto drawCard = [&g](juce::Rectangle<float> r)
    {
        g.setColour(KronosonLookAndFeel::panelDark());
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(KronosonLookAndFeel::borderSubtle());
        g.drawRoundedRectangle(r, 10.0f, 1.0f);
    };

    drawCard({ 16.0f,  70.0f, 236.0f, 250.0f });
    drawCard({ 266.0f, 70.0f, 228.0f, 250.0f });
    drawCard({ 508.0f, 70.0f, 236.0f, 250.0f });
    drawCard({ 16.0f, 334.0f, 728.0f,  90.0f });

    // Center live pitch meter
    const float cx = 380.0f;
    const float cy = 180.0f;
    const float radius = 78.0f;
    const float startAng = juce::degreesToRadians(-130.0f);
    const float endAng   = juce::degreesToRadians(130.0f);

    juce::Path bgArc;
    bgArc.addCentredArc(cx, cy, radius, radius, 0.0f, startAng, endAng, true);
    g.setColour(KronosonLookAndFeel::borderSubtle().brighter(0.25f));
    g.strokePath(bgArc, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    // Zero center tick
    g.setColour(KronosonLookAndFeel::textMuted());
    g.fillRoundedRectangle(cx - 1.5f, cy - radius - 9.0f, 3.0f, 10.0f, 1.0f);

    // Active correction arc from 0 cents to shiftCents (-100..+100)
    const float clampedCents = juce::jlimit(-100.0f, 100.0f, dispShiftCents);
    if (std::abs(clampedCents) > 0.5f && dispDetectedMidi >= 0.0f)
    {
        const float valAng = juce::degreesToRadians((clampedCents / 100.0f) * 130.0f);
        juce::Path valArc;
        valArc.addCentredArc(cx, cy, radius, radius, 0.0f,
                             std::min(0.0f, valAng), std::max(0.0f, valAng), true);
        g.setColour(KronosonLookAndFeel::amber().withAlpha(0.25f));
        g.strokePath(valArc, juce::PathStrokeType(11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour(KronosonLookAndFeel::amberGlow());
        g.strokePath(valArc, juce::PathStrokeType(6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // Center inner disc
    g.setColour(KronosonLookAndFeel::bgObsidian());
    g.fillEllipse(cx - 56.0f, cy - 56.0f, 112.0f, 112.0f);
    g.setColour(KronosonLookAndFeel::borderSubtle());
    g.drawEllipse(cx - 56.0f, cy - 56.0f, 112.0f, 112.0f, 1.0f);

    // Target note display
    const bool activeVoice = (dispDetectedMidi >= 0.0f);
    g.setColour(activeVoice ? KronosonLookAndFeel::amberGlow() : KronosonLookAndFeel::textMuted());
    g.setFont(juce::Font(juce::FontOptions(44.0f, juce::Font::bold)));
    g.drawText(midiToNoteName(dispTargetMidi >= 0.0f ? dispTargetMidi : dispDetectedMidi),
               static_cast<int>(cx - 56), static_cast<int>(cy - 34), 112, 54, juce::Justification::centred);

    // Detected -> cents readout
    g.setColour(KronosonLookAndFeel::textMuted());
    g.setFont(12.0f);
    const juce::String shiftText = activeVoice
        ? (midiToNoteWithOctave(dispDetectedMidi) + "  |  " + (clampedCents >= 0.0f ? "+" : "") + juce::String(std::lround(clampedCents)) + " ct")
        : "WAITING VOICE";
    g.drawText(shiftText, static_cast<int>(cx - 80), static_cast<int>(cy + 20), 160, 20, juce::Justification::centred);

    // Bottom status pills inside center card
    const bool sibActive = (dispSibilant > 0.35f);
    g.setColour(sibActive ? KronosonLookAndFeel::cyanSib() : KronosonLookAndFeel::borderSubtle());
    g.fillEllipse(288.0f, 287.0f, 8.0f, 8.0f);
    g.setColour(sibActive ? KronosonLookAndFeel::cyanSib() : KronosonLookAndFeel::textMuted());
    g.setFont(11.0f);
    g.drawText("SIB BYPASS", 302, 280, 76, 22, juce::Justification::centredLeft);

    const bool isStudio = studioBtn.getToggleState();
    const juce::String latText = (isStudio ? "STUDIO " : "LIVE ") + juce::String(std::lround(dispLatencyMs)) + " ms";
    g.setColour(KronosonLookAndFeel::amber());
    g.drawText(latText, 386, 280, 92, 22, juce::Justification::centredRight);

    // Subtle footer signature
    g.setColour(KronosonLookAndFeel::textMuted().withAlpha(0.65f));
    g.setFont(10.5f);
    g.drawText("DETECTOR ASSIST ACTIVE  •  PHASE-COHERENT STEREO  •  v1.0", 16, 403, 728, 16, juce::Justification::centred);
}

void KronosonTuneAudioProcessorEditor::resized()
{
    // Header
    inputTypeBox.setBounds(184, 21, 108, 26);
    keyBox.setBounds(300, 21, 58, 26);
    scaleBox.setBounds(366, 21, 134, 26);
    studioBtn.setBounds(512, 21, 110, 26);
    bypassBtn.setBounds(630, 21, 100, 26);

    const auto placeKnob = [](juce::Slider& s, juce::Label& l, int x, int y)
    {
        l.setBounds(x, y, 108, 16);
        s.setBounds(x, y + 14, 108, 96);
    };

    // Left 2x2 panel
    placeKnob(retuneSlider,   retuneLabel,   24,  82);
    placeKnob(flexSlider,     flexLabel,     136, 82);
    placeKnob(humanizeSlider, humanizeLabel, 24,  200);
    placeKnob(vibratoSlider,  vibratoLabel,  136, 200);

    // Right 2x2 panel
    placeKnob(trackingSlider,    trackingLabel,    516, 82);
    placeKnob(sibBalSlider,      sibBalLabel,      628, 82);
    placeKnob(formantUpSlider,   formantUpLabel,   516, 200);
    placeKnob(formantDownSlider, formantDownLabel, 628, 200);

    // Bottom horizontal strip
    detuneLabel.setBounds(34, 348, 212, 16);
    detuneSlider.setBounds(34, 366, 212, 28);

    mixLabel.setBounds(274, 348, 212, 16);
    mixSlider.setBounds(274, 366, 212, 28);

    outputLabel.setBounds(514, 348, 212, 16);
    outputSlider.setBounds(514, 366, 212, 28);
}
