#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>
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
    static constexpr int kNormalW    = 960;
    static constexpr int kNormalH    = 474;
    static constexpr int kAdvancedW  = 960;
    static constexpr int kAdvancedH  = 656;
    static constexpr int kFocusW     = 1080;
    static constexpr int kFocusH     = 610;
    static constexpr int kGraphPoints = 220;

    struct GraphPoint
    {
        float rawMidi = -1.0f;
        float outMidi = -1.0f;
        float waveMin = 0.0f;
        float waveMax = 0.0f;
        bool  isSib   = false;
    };

    class CanvasComponent : public juce::Component
    {
    public:
        explicit CanvasComponent(KronosonTuneAudioProcessorEditor& owner) : ed(owner) {}
        void paint(juce::Graphics& g) override { ed.paintCanvas(g); }

    private:
        KronosonTuneAudioProcessorEditor& ed;
    };

    void timerCallback() override;
    void applyTheme();
    void toggleHardTune();
    void updateModeLayout(bool resizeWindow);
    void layoutNormalOrAdvanced();
    void layoutFocus();

    void paintCanvas(juce::Graphics& g);
    void paintNormalOrAdvanced(juce::Graphics& g);
    void paintFocus(juce::Graphics& g);
    void paintPitchGraph(juce::Graphics& g, juce::Rectangle<float> plotArea, bool isFocus);
    void paintCentsMeter(juce::Graphics& g, juce::Rectangle<float> barArea);
    void paintLedDot(juce::Graphics& g, juce::Point<float> pos, const juce::String& label,
                     float activity, juce::Colour onCol, bool rightAlign = false);

    int logicalWidth() const noexcept;
    int logicalHeight() const noexcept;
    bool keyUsesFlats(int key, int scaleIdx) const noexcept;
    bool isNoteInScale(int midiNote, int key, int scaleIdx) const noexcept;
    juce::String formatNoteName(int midiNote, int key, int scaleIdx) const;

    KronosonTuneAudioProcessor& processor;
    KronosonLookAndFeel lnf;
    juce::TooltipWindow tooltipWindow { this, 450 };

    CanvasComponent canvas { *this };
    juce::ComponentBoundsConstrainer constrainer;
    juce::ResizableCornerComponent resizer { this, &constrainer };

    // Controles superiores y de navegacion
    juce::ComboBox     inputTypeBox, keyBox, scaleBox;
    juce::TextButton   themeBtn, maximizeBtn, advancedBtn;
    juce::ToggleButton studioModeBtn, bypassBtn;

    // Controles principales (reutilizados en Normal, Advanced y Focus)
    PushRotarySlider retuneKnob { lnf, true };
    LevelMeterFader  inMeter    { lnf, "In",  true  };
    LevelMeterFader  outMeter   { lnf, "Out", false };

    // Filas horizontales del panel Advanced (detuneRow se reutiliza en la barra inferior Focus)
    ModernSliderRow flexRow        { lnf, "Flex-tune",        "%",   0, 25.0  };
    ModernSliderRow humanizeRow    { lnf, "Humanize",         "%",   0, 35.0  };
    ModernSliderRow vibratoRow     { lnf, "Vibrato",          "%",   0, 75.0  };
    ModernSliderRow trackingRow    { lnf, "Tracking",         "%",   0, 50.0  };
    ModernSliderRow formantUpRow   { lnf, "Formant up",       "%",   0, 100.0 };
    ModernSliderRow formantDownRow { lnf, "Formant down",     "%",   0, 50.0  };
    ModernSliderRow sibBalRow      { lnf, "Sibilant balance", " dB", 1, 0.0   };
    ModernSliderRow detuneRow      { lnf, "Detune",           " ct", 1, 0.0   };
    ModernSliderRow mixRow         { lnf, "Mix",              "%",   0, 100.0 };

    // Perillas compactas de la capsula flotante estilo FabFilter (Modo Focus)
    CompactKnob focusFlexKnob        { lnf, "FLEX",      "%",   0, 25.0,  false };
    CompactKnob focusHumanizeKnob    { lnf, "HUMAN",     "%",   0, 35.0,  false };
    CompactKnob focusVibratoKnob     { lnf, "VIBRATO",   "%",   0, 75.0,  false };
    CompactKnob focusTrackingKnob    { lnf, "TRACK",     "%",   0, 50.0,  false };
    CompactKnob focusSibBalKnob      { lnf, "SIB BAL",   " dB", 1, 0.0,   true  };
    CompactKnob focusFormantUpKnob   { lnf, "FORM +",    "%",   0, 100.0, false };
    CompactKnob focusFormantDownKnob { lnf, "FORM -",    "%",   0, 50.0,  false };
    CompactKnob focusMixKnob         { lnf, "MIX",       "%",   0, 100.0, false };

    // Attachments principales (APVTS)
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<ComboAtt>  inputTypeAtt, keyAtt, scaleAtt;
    std::unique_ptr<ButtonAtt> studioModeAtt, bypassAtt;
    std::unique_ptr<SliderAtt> inputGainAtt, outputGainAtt, retuneAtt;
    std::unique_ptr<SliderAtt> flexAtt, humanizeAtt, vibratoAtt, trackingAtt;
    std::unique_ptr<SliderAtt> formantUpAtt, formantDownAtt, sibBalAtt, detuneAtt, mixAtt;

    // Attachments de las perillas flotantes del Modo Focus
    std::unique_ptr<SliderAtt> focusFlexAtt, focusHumanizeAtt, focusVibratoAtt, focusTrackingAtt;
    std::unique_ptr<SliderAtt> focusSibBalAtt, focusFormantUpAtt, focusFormantDownAtt, focusMixAtt;

    // Estado de la interfaz
    bool  darkTheme        = true;
    bool  advancedOpen     = false;
    bool  focusMode        = false;
    bool  hardTuneActive   = false;
    bool  applyingModeSize = false;
    float currentScale     = 1.0f;

    // Telemetria en cache (30 Hz)
    float dispDetectedMidi   = -1.0f;
    float dispTargetMidi     = -1.0f;
    float dispCentsErr       = 0.0f;
    float dispShiftCents     = 0.0f;
    float dispSib            = 0.0f;
    float dispHumAct         = 0.0f;
    float dispFlexAct        = 0.0f;
    float smoothedCenterMidi = 60.0f;
    int   dispLatencyMs      = 0;
    int   currentKey         = 0;
    int   currentScaleIdx    = 0;
    bool  currentStudio      = true;
    bool  currentBypass      = false;

    std::array<GraphPoint, kGraphPoints> graphHistory {};
    int graphWriteIdx = 0;

    // Geometria cacheada para coincidencia exacta entre dibujo e interaccion
    juce::Rectangle<float> retuneCardRect, graphCardRect, levelCardRect, advancedCardRect;
    juce::Rectangle<float> plotRect, centsBarRect, capsuleRect, focusBottomBarRect;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KronosonTuneAudioProcessorEditor)
};
