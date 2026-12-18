#include "PluginProcessor.h"
#include "PluginEditor.h"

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
    pRetune      = apvts.getRawParameterValue("retune");
    pFlex        = apvts.getRawParameterValue("flex_tune");
    pHumanize    = apvts.getRawParameterValue("humanize");
    pVibrato     = apvts.getRawParameterValue("vibrato");
    pSibBal      = apvts.getRawParameterValue("sibilant_bal");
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
        juce::ParameterID{ "input_type", 1 }, "Voice",
        juce::StringArray{ "Soprano", "Alto / Tenor", "Low Male", "Instrument" }, 1));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "key", 1 }, "Key",
        juce::StringArray{ "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "scale", 1 }, "Scale",
        juce::StringArray{ "Chromatic", "Major", "Minor", "Harmonic Minor", "Dorian", "Min Pentatonic", "Maj Pentatonic" }, 0));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "input_gain", 1 }, "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "detune", 1 }, "Detune (ct)",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 0.5f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "tracking", 1 }, "Tracking",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "retune", 1 }, "Retune Speed",
        juce::NormalisableRange<float>(0.0f, 200.0f, 0.1f, 0.45f), 18.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "flex_tune", 1 }, "Flex-Tune",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 25.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "humanize", 1 }, "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 35.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "vibrato", 1 }, "Natural Vibrato",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 75.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "sibilant_bal", 1 }, "Sibilant Balance",
        juce::NormalisableRange<float>(-12.0f, 6.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant_up", 1 }, "Formant Up",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 100.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant_down", 1 }, "Formant Down",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "mix", 1 }, "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 100.0f));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "output_gain", 1 }, "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f), 0.0f));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "studio_mode", 1 }, "Studio Mode", true));

    params.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bypass", 1 }, "Bypass", false));

    return { params.begin(), params.end() };
}

void KronosonTuneAudioProcessor::prepareToPlay(double sampleRate, int /*samplesPerBlock*/)
{
    engine.prepare(sampleRate);
    uiSampleRate.store(sampleRate, std::memory_order_relaxed);

    const bool studio = (pStudioMode->load(std::memory_order_relaxed) >= 0.5f);
    const int lat = engine.getLatencySamples(studio);
    setLatencySamples(lat);
    lastReportedLatency = lat;
    uiLatencySamp.store(lat, std::memory_order_relaxed);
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

void KronosonTuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int totalIn = getTotalNumInputChannels();
    const int totalOut = getTotalNumOutputChannels();
    for (int ch = totalIn; ch < totalOut; ++ch)
        buffer.clear(ch, 0, buffer.getNumSamples());

    const int numSamples = buffer.getNumSamples();
    if (numSamples <= 0 || totalIn <= 0)
        return;

    kronoson::Params p;
    p.inputType         = static_cast<int>(std::lround(pInputType->load(std::memory_order_relaxed)));
    p.key               = static_cast<int>(std::lround(pKey->load(std::memory_order_relaxed)));
    p.scale             = static_cast<int>(std::lround(pScale->load(std::memory_order_relaxed)));
    p.inputGainDb       = pInputGain->load(std::memory_order_relaxed);
    p.detuneCents       = pDetune->load(std::memory_order_relaxed);
    p.tracking          = pTracking->load(std::memory_order_relaxed) * 0.01f;
    p.retuneMs          = pRetune->load(std::memory_order_relaxed);
    p.flexTune          = pFlex->load(std::memory_order_relaxed) * 0.01f;
    p.humanize          = pHumanize->load(std::memory_order_relaxed) * 0.01f;
    p.vibratoPreserve   = pVibrato->load(std::memory_order_relaxed) * 0.01f;
    p.sibilantBalanceDb = pSibBal->load(std::memory_order_relaxed);
    p.formantUp         = pFormantUp->load(std::memory_order_relaxed) * 0.01f;
    p.formantDown       = pFormantDown->load(std::memory_order_relaxed) * 0.01f;
    p.mix               = pMix->load(std::memory_order_relaxed) * 0.01f;
    p.outputGainDb      = pOutput->load(std::memory_order_relaxed);
    p.studioMode        = (pStudioMode->load(std::memory_order_relaxed) >= 0.5f);
    p.bypass            = (pBypass->load(std::memory_order_relaxed) >= 0.5f);

    float* left = buffer.getWritePointer(0);
    float* right = (totalIn >= 2) ? buffer.getWritePointer(1) : nullptr;

    const auto t = engine.process(left, right, numSamples, p);

    if (t.latencySamples != lastReportedLatency)
    {
        lastReportedLatency = t.latencySamples;
        setLatencySamples(t.latencySamples);
    }

    uiDetectedMidi.store(t.detectedMidi, std::memory_order_relaxed);
    uiTargetMidi.store(t.targetMidi, std::memory_order_relaxed);
    uiOutputMidi.store(t.outputMidi, std::memory_order_relaxed);
    uiCentsError.store(t.centsError, std::memory_order_relaxed);
    uiShiftCents.store(t.shiftCents, std::memory_order_relaxed);
    uiSibilant.store(t.sibilant, std::memory_order_relaxed);
    uiHumanizeAct.store(t.humanizeActivity, std::memory_order_relaxed);
    uiFlexAct.store(t.flexActivity, std::memory_order_relaxed);
    uiLatencySamp.store(t.latencySamples, std::memory_order_relaxed);

    const float prevIn = uiInPeak.load(std::memory_order_relaxed);
    if (t.inputPeak > prevIn)
        uiInPeak.store(t.inputPeak, std::memory_order_relaxed);

    const float prevOut = uiOutPeak.load(std::memory_order_relaxed);
    if (t.outputPeak > prevOut)
        uiOutPeak.store(t.outputPeak, std::memory_order_relaxed);

    if (t.inputPeak > 1.0f)
        uiInClip.store(true, std::memory_order_relaxed);
    if (t.outputPeak > 1.0f)
        uiOutClip.store(true, std::memory_order_relaxed);
}

void KronosonTuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("dark_theme", uiDarkTheme.load(std::memory_order_relaxed), nullptr);
    state.setProperty("advanced_open", uiAdvancedOpen.load(std::memory_order_relaxed), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KronosonTuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto vt = juce::ValueTree::fromXml(*xmlState);
        if (vt.hasProperty("dark_theme"))
            uiDarkTheme.store(static_cast<bool>(vt.getProperty("dark_theme")), std::memory_order_relaxed);
        if (vt.hasProperty("advanced_open"))
            uiAdvancedOpen.store(static_cast<bool>(vt.getProperty("advanced_open")), std::memory_order_relaxed);
        apvts.replaceState(vt);
    }
}

juce::AudioProcessorEditor* KronosonTuneAudioProcessor::createEditor()
{
    return new KronosonTuneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KronosonTuneAudioProcessor();
}
