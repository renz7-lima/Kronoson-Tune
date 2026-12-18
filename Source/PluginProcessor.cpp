#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
inline void updateAtomicMax(std::atomic<float>& target, float candidate) noexcept
{
    float current = target.load(std::memory_order_relaxed);
    while (candidate > current
           && !target.compare_exchange_weak(current, candidate, std::memory_order_relaxed))
    {
    }
}

inline void updateAtomicMin(std::atomic<float>& target, float candidate) noexcept
{
    float current = target.load(std::memory_order_relaxed);
    while (candidate < current
           && !target.compare_exchange_weak(current, candidate, std::memory_order_relaxed))
    {
    }
}
} // namespace

KronosonTuneAudioProcessor::KronosonTuneAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    pInputType   = apvts.getRawParameterValue("input_type");
    pKey         = apvts.getRawParameterValue("key");
    pScale       = apvts.getRawParameterValue("scale");
    pInputGain   = apvts.getRawParameterValue("input_gain");
    pDetune      = apvts.getRawParameterValue("detune");
    pTracking    = apvts.getRawParameterValue("tracking");
    pRetune      = apvts.getRawParameterValue("retune_ms");
    pHardTune    = apvts.getRawParameterValue("hard_tune");
    pFlex        = apvts.getRawParameterValue("flex_tune");
    pHumanize    = apvts.getRawParameterValue("humanize");
    pVibrato     = apvts.getRawParameterValue("vibrato");
    pSibBal      = apvts.getRawParameterValue("sibilant_balance");
    pFormantUp   = apvts.getRawParameterValue("formant_up");
    pFormantDown = apvts.getRawParameterValue("formant_down");
    pMix         = apvts.getRawParameterValue("mix");
    pOutput      = apvts.getRawParameterValue("output_gain");
    pStudioMode  = apvts.getRawParameterValue("studio_mode");
    pBypass      = apvts.getRawParameterValue("bypass");
}

juce::AudioProcessorValueTreeState::ParameterLayout KronosonTuneAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "input_type", 1 },
        "Voice Type",
        juce::StringArray{ "Soprano", "Alto / Tenor", "Low Male", "Instrument" },
        1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "key", 1 },
        "Key",
        juce::StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "scale", 1 },
        "Scale",
        juce::StringArray{ "Chromatic", "Major", "Minor", "Harmonic Minor", "Dorian", "Min Pentatonic", "Maj Pentatonic" },
        0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "input_gain", 1 },
        "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "detune", 1 },
        "Detune",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("ct")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "tracking", 1 },
        "Tracking",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "retune_ms", 1 },
        "Retune Speed",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f, 0.5f),
        18.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "hard_tune", 1 },
        "Snap 0 ms",
        false));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "flex_tune", 1 },
        "Flex-tune",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        25.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "humanize", 1 },
        "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        35.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "vibrato", 1 },
        "Vibrato",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        75.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sibilant_balance", 1 },
        "Sibilant Balance",
        juce::NormalisableRange<float>(-12.0f, 6.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant_up", 1 },
        "Formant Up",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant_down", 1 },
        "Formant Down",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        50.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mix", 1 },
        "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f),
        100.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "output_gain", 1 },
        "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "studio_mode", 1 },
        "Studio Mode",
        true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bypass", 1 },
        "Bypass",
        false));

    return { params.begin(), params.end() };
}

void KronosonTuneAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    juce::ignoreUnused(samplesPerBlock);

    engine.prepare(sampleRate);
    uiSampleRate.store(sampleRate, std::memory_order_relaxed);

    const bool studioMode = (pStudioMode != nullptr)
        ? (pStudioMode->load(std::memory_order_relaxed) > 0.5f)
        : true;

    const int latency = engine.getLatencySamples(studioMode);
    lastReportedLatency = latency;
    setLatencySamples(latency);
    uiLatencySamp.store(latency, std::memory_order_relaxed);
}

void KronosonTuneAudioProcessor::releaseResources()
{
    engine.reset();
}

bool KronosonTuneAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto outSet = layouts.getMainOutputChannelSet();
    if (outSet != juce::AudioChannelSet::mono() && outSet != juce::AudioChannelSet::stereo())
        return false;

    return layouts.getMainInputChannelSet() == outSet;
}

void KronosonTuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels  = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int ch = totalNumInputChannels; ch < totalNumOutputChannels; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0 || totalNumInputChannels <= 0)
        return;

    kronoson::Params params;
    params.inputType         = static_cast<int>(std::lround(pInputType->load(std::memory_order_relaxed)));
    params.key               = static_cast<int>(std::lround(pKey->load(std::memory_order_relaxed)));
    params.scale             = static_cast<int>(std::lround(pScale->load(std::memory_order_relaxed)));
    params.inputGainDb       = pInputGain->load(std::memory_order_relaxed);
    params.detuneCents       = pDetune->load(std::memory_order_relaxed);
    params.tracking          = pTracking->load(std::memory_order_relaxed) * 0.01f;
    params.retuneMs          = pRetune->load(std::memory_order_relaxed);
    params.hardTune          = pHardTune->load(std::memory_order_relaxed) > 0.5f;
    params.flexTune          = pFlex->load(std::memory_order_relaxed) * 0.01f;
    params.humanize          = pHumanize->load(std::memory_order_relaxed) * 0.01f;
    params.vibratoPreserve   = pVibrato->load(std::memory_order_relaxed) * 0.01f;
    params.sibilantBalanceDb = pSibBal->load(std::memory_order_relaxed);
    params.formantUp         = pFormantUp->load(std::memory_order_relaxed) * 0.01f;
    params.formantDown       = pFormantDown->load(std::memory_order_relaxed) * 0.01f;
    params.mix               = pMix->load(std::memory_order_relaxed) * 0.01f;
    params.outputGainDb      = pOutput->load(std::memory_order_relaxed);
    params.studioMode        = pStudioMode->load(std::memory_order_relaxed) > 0.5f;
    params.bypass            = pBypass->load(std::memory_order_relaxed) > 0.5f;

    float* left  = buffer.getWritePointer(0);
    float* right = (totalNumInputChannels > 1 && totalNumOutputChannels > 1)
        ? buffer.getWritePointer(1)
        : nullptr;

    const auto tel = engine.process(left, right, numSamples, params);

    const int currentLatency = engine.getLatencySamples(params.studioMode);
    if (currentLatency != lastReportedLatency)
    {
        lastReportedLatency = currentLatency;
        setLatencySamples(currentLatency);
    }

    uiDetectedMidi.store(tel.detectedMidi, std::memory_order_relaxed);
    uiTargetMidi.store(tel.targetMidi, std::memory_order_relaxed);
    uiOutputMidi.store(tel.outputMidi, std::memory_order_relaxed);
    uiCentsError.store(tel.centsError, std::memory_order_relaxed);
    uiShiftCents.store(tel.shiftCents, std::memory_order_relaxed);
    uiSibilant.store(tel.sibilant, std::memory_order_relaxed);
    uiHumanizeAct.store(tel.humanizeActivity, std::memory_order_relaxed);
    uiFlexAct.store(tel.flexActivity, std::memory_order_relaxed);
    uiLatencySamp.store(currentLatency, std::memory_order_relaxed);

    // Acumula maximos/minimos reales entre ticks de la interfaz (30 Hz)
    updateAtomicMax(uiInPeak,  tel.inputPeak);
    updateAtomicMax(uiOutPeak, tel.outputPeak);
    updateAtomicMin(uiWaveMin, tel.waveMin);
    updateAtomicMax(uiWaveMax, tel.waveMax);

    if (tel.inputPeak > 1.0f)
        uiInClip.store(true, std::memory_order_relaxed);
    if (tel.outputPeak > 1.0f)
        uiOutClip.store(true, std::memory_order_relaxed);
}

void KronosonTuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("uiDarkTheme",    uiDarkTheme.load(std::memory_order_relaxed), nullptr);
    state.setProperty("uiAdvancedOpen", uiAdvancedOpen.load(std::memory_order_relaxed), nullptr);
    state.setProperty("uiFocusMode",    uiFocusMode.load(std::memory_order_relaxed), nullptr);
    state.setProperty("uiScale",        static_cast<double>(uiScale.load(std::memory_order_relaxed)), nullptr);

    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void KronosonTuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml == nullptr || !xml->hasTagName(apvts.state.getType()))
        return;

    auto tree = juce::ValueTree::fromXml(*xml);

    if (tree.hasProperty("uiDarkTheme"))
        uiDarkTheme.store(static_cast<bool>(tree.getProperty("uiDarkTheme")), std::memory_order_relaxed);
    if (tree.hasProperty("uiAdvancedOpen"))
        uiAdvancedOpen.store(static_cast<bool>(tree.getProperty("uiAdvancedOpen")), std::memory_order_relaxed);
    if (tree.hasProperty("uiFocusMode"))
        uiFocusMode.store(static_cast<bool>(tree.getProperty("uiFocusMode")), std::memory_order_relaxed);
    if (tree.hasProperty("uiScale"))
    {
        const float savedScale = static_cast<float>(static_cast<double>(tree.getProperty("uiScale")));
        uiScale.store(juce::jlimit(0.65f, 1.65f, savedScale), std::memory_order_relaxed);
    }

    apvts.replaceState(tree);
}

juce::AudioProcessorEditor* KronosonTuneAudioProcessor::createEditor()
{
    return new KronosonTuneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KronosonTuneAudioProcessor();
}
