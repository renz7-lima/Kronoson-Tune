#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "KronosonLookAndFeel.h"

class KronosonTuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit KronosonTuneAudioProcessorEditor(KronosonTuneAudioProcessor&);
    ~KronosonTuneAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void setupKnob(juce::Slider& slider, juce::Label& label, const juce::String& text, const juce::String& suffix);
    void setupBottomSlider(juce::Slider& slider, juce::Label& label, const juce::String& text, const juce::String& suffix);

    KronosonTuneAudioProcessor& audioProcessor;
    KronosonLookAndFeel lnf;

    // Header controls
    juce::ComboBox inputTypeBox, keyBox, scaleBox;
    juce::ToggleButton studioBtn { "STUDIO MODE" };
    juce::ToggleButton bypassBtn { "BYPASS" };

    // Left 2x2 ballistics knobs
    juce::Slider retuneSlider, flexSlider, humanizeSlider, vibratoSlider;
    juce::Label  retuneLabel,  flexLabel,  humanizeLabel,  vibratoLabel;

    // Right 2x2 tone/sibilance knobs
    juce::Slider trackingSlider, sibBalSlider, formantUpSlider, formantDownSlider;
    juce::Label  trackingLabel,  sibBalLabel,  formantUpLabel,  formantDownLabel;

    // Bottom horizontal strip
    juce::Slider detuneSlider, mixSlider, outputSlider;
    juce::Label  detuneLabel,  mixLabel,  outputLabel;

    // UI telemetry cache
    float dispDetectedMidi = -1.0f;
    float dispTargetMidi   = -1.0f;
    float dispShiftCents   = 0.0f;
    float dispSibilant     = 0.0f;
    float dispInputRms     = 0.0f;
    float dispLatencyMs    = 25.0f;

    // APVTS attachments (declared AFTER controls so they destruct FIRST)
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> inputTypeAtt, keyAtt, scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   studioAtt, bypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   retuneAtt, flexAtt, humanizeAtt, vibratoAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   trackingAtt, sibBalAtt, formantUpAtt, formantDownAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   detuneAtt, mixAtt, outputAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KronosonTuneAudioProcessorEditor)
};
