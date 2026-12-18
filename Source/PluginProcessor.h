#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "KronosonDSP.h"

class KronosonTuneAudioProcessor : public juce::AudioProcessor
{
public:
    KronosonTuneAudioProcessor();
    ~KronosonTuneAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Kronoson-Tune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

    // Telemetria lock-free para el hilo de interfaz (30 Hz)
    std::atomic<float>  uiDetectedMidi { -1.0f };
    std::atomic<float>  uiTargetMidi   { -1.0f };
    std::atomic<float>  uiOutputMidi   { -1.0f };
    std::atomic<float>  uiCentsError   { 0.0f };
    std::atomic<float>  uiShiftCents   { 0.0f };
    std::atomic<float>  uiSibilant     { 0.0f };
    std::atomic<float>  uiHumanizeAct  { 0.0f };
    std::atomic<float>  uiFlexAct      { 0.0f };
    std::atomic<float>  uiInPeak       { 0.0f };
    std::atomic<float>  uiOutPeak      { 0.0f };
    std::atomic<float>  uiWaveMin      { 0.0f };
    std::atomic<float>  uiWaveMax      { 0.0f };
    std::atomic<bool>   uiInClip       { false };
    std::atomic<bool>   uiOutClip      { false };
    std::atomic<int>    uiLatencySamp  { 0 };
    std::atomic<double> uiSampleRate   { 44100.0 };

    // Estado persistente de la UI (fuera de automatizaciones del DAW)
    std::atomic<bool>   uiDarkTheme    { true };
    std::atomic<bool>   uiAdvancedOpen { false };
    std::atomic<bool>   uiFocusMode    { false };
    std::atomic<float>  uiScale        { 1.0f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    kronoson::KronosonEngine engine;
    int lastReportedLatency = -1;

    // Punteros cacheados a parametros (cero busquedas por string en audio)
    std::atomic<float>* pInputType   = nullptr;
    std::atomic<float>* pKey         = nullptr;
    std::atomic<float>* pScale       = nullptr;
    std::atomic<float>* pInputGain   = nullptr;
    std::atomic<float>* pDetune      = nullptr;
    std::atomic<float>* pTracking    = nullptr;
    std::atomic<float>* pRetune      = nullptr;
    std::atomic<float>* pHardTune    = nullptr;
    std::atomic<float>* pFlex        = nullptr;
    std::atomic<float>* pHumanize    = nullptr;
    std::atomic<float>* pVibrato     = nullptr;
    std::atomic<float>* pSibBal      = nullptr;
    std::atomic<float>* pFormantUp   = nullptr;
    std::atomic<float>* pFormantDown = nullptr;
    std::atomic<float>* pMix         = nullptr;
    std::atomic<float>* pOutput      = nullptr;
    std::atomic<float>* pStudioMode  = nullptr;
    std::atomic<float>* pBypass      = nullptr;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KronosonTuneAudioProcessor)
};
