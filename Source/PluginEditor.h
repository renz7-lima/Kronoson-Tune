#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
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
    void mouseDown(const juce::MouseEvent&) override;

private:
    struct GraphPoint
    {
        float rawMidi = -1.0f;
        float outMidi = -1.0f;
        bool sibilant = false;
    };

    static constexpr int kGraphPoints = 160;

    void timerCallback() override;
    void applyTheme();
    void setAdvancedOpen(bool shouldOpen);
    void refreshRetuneText();

    KronosonTuneAudioProcessor& audioProcessor;
    KronosonLookAndFeel lnf;

    bool advancedOpen = false;

    // Header controls
    juce::ComboBox inputTypeBox, keyBox, scaleBox;
    juce::TextButton themeBtn;
    juce::ToggleButton studioBtn, bypassBtn;

    // Hero Retune Speed card
    juce::Slider retuneSlider;
    juce::Label  retuneValueLabel;

    // Right Level card (symmetrical meters + dedicated gain rails)
    LevelMeterFader inMeter, outMeter;

    // Bottom drawer toggle + modern horizontal rows
    juce::TextButton advancedBtn;
    ModernSliderRow flexRow, humanizeRow, vibratoRow;
    ModernSliderRow trackingRow, sibBalRow, formantUpRow, formantDownRow;
    ModernSliderRow detuneRow, mixRow;

    // Live UI telemetry cache
    float dispDetectedMidi = -1.0f;
    float dispTargetMidi   = -1.0f;
    float dispCentsError   = 0.0f;
    float dispSibilant     = 0.0f;
    float dispHumanizeAct  = 0.0f;
    float dispFlexAct      = 0.0f;
    float dispLatencyMs    = 25.0f;
    float viewCenterMidi   = 56.0f;

    std::array<GraphPoint, kGraphPoints> graphHistory {};
    int graphWriteIdx = 0;

    // LED click zones under Retune knob
    juce::Rectangle<int> humanizeLedBounds { 28, 304, 88, 26 };
    juce::Rectangle<int> flexLedBounds     { 122, 304, 88, 26 };

    // APVTS attachments (declared LAST so they destruct FIRST)
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> inputTypeAtt, keyAtt, scaleAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>   studioAtt, bypassAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   retuneAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   inGainAtt, outGainAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   flexAtt, humanizeAtt, vibratoAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   trackingAtt, sibBalAtt, formantUpAtt, formantDownAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>   detuneAtt, mixAtt;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KronosonTuneAudioProcessorEditor)
};
