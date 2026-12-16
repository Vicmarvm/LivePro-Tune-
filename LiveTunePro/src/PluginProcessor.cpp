#include "PluginProcessor.h"
#include "PluginEditor.h"

LiveTuneProcessor::LiveTuneProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMS", createParams())
{
    for (auto& n : activeNotes) n.store(true);
}

juce::AudioProcessorValueTreeState::ParameterLayout LiveTuneProcessor::createParams()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "vocalRange", 1 }, "Vocal Range",
        juce::StringArray{ "Soprano", "Alto/Tenor", "Low Male" }, 1));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "keyRoot", 1 }, "Key",
        juce::StringArray{ "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }, 0));
    p.push_back(std::make_unique<juce::AudioParameterChoice>(
        juce::ParameterID{ "scaleType", 1 }, "Scale",
        juce::StringArray{ "Chromatic", "Major", "Minor", "Harmonic Minor", "Minor Pentatonic" }, 0));

    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "retune", 1 }, "Retune Speed",
        juce::NormalisableRange<float>(0.0f, 200.0f, 1.0f), 30.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "humanize", 1 }, "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 50.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "flextune", 1 }, "Flex Tune",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 30.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "transpose", 1 }, "Transpose",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 1.0f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "formant", 1 }, "Formant",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 1.0f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "formantLink", 1 }, "Formant Link", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "vibPreserve", 1 }, "Vibrato Preserve", true));
    p.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "vibCutBoost", 1 }, "Vibrato Cut/Boost",
        juce::NormalisableRange<float>(-100.0f, 100.0f, 1.0f), 0.0f));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "classic", 1 }, "Classic Mode", false));
    p.push_back(std::make_unique<juce::AudioParameterBool>(
        juce::ParameterID{ "bypass", 1 }, "Bypass", false));

    return { p.begin(), p.end() };
}

void LiveTuneProcessor::applyScalePreset(int keyRoot, int scaleIndex)
{
    static const std::array<std::vector<int>, 5> scales = {{
        { 0,1,2,3,4,5,6,7,8,9,10,11 },
        { 0,2,4,5,7,9,11 },
        { 0,2,3,5,7,8,10 },
        { 0,2,3,5,7,8,11 },
        { 0,3,5,7,10 }
    }};

    for (auto& n : activeNotes) n.store(false);
    const auto idx = static_cast<size_t>(juce::jlimit(0, 4, scaleIndex));
    const int safeRoot = ((keyRoot % 12) + 12) % 12;
    for (int interval : scales[idx])
        activeNotes[static_cast<size_t>((safeRoot + interval) % 12)].store(true);
}

void LiveTuneProcessor::setAutoKeyListening(bool shouldListen)
{
    if (shouldListen)
    {
        engineL.resetAutoKey();
        autoKeyDetectedFlag.store(false);
    }
    autoKeyListening.store(shouldListen);
}

void LiveTuneProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    engineL.prepare(sampleRate, samplesPerBlock);
    engineR.prepare(sampleRate, samplesPerBlock);
    setLatencySamples(0);
}

void LiveTuneProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue("bypass")->load() > 0.5f)
        return;

    LivePitchEngine::Params params;
    params.vocalRange       = static_cast<int>(apvts.getRawParameterValue("vocalRange")->load());
    params.retuneSpeedMs    = apvts.getRawParameterValue("retune")->load();
    params.humanize         = apvts.getRawParameterValue("humanize")->load() / 100.0f;
    params.flexTune         = apvts.getRawParameterValue("flextune")->load() / 100.0f;
    params.transposeSt      = apvts.getRawParameterValue("transpose")->load();
    params.formantSt        = apvts.getRawParameterValue("formant")->load();
    params.vibratoPreserve  = apvts.getRawParameterValue("vibPreserve")->load() > 0.5f ? 1.0f : 0.0f;
    params.vibratoCutBoost  = apvts.getRawParameterValue("vibCutBoost")->load() / 100.0f;
    params.classicMode      = apvts.getRawParameterValue("classic")->load() > 0.5f;
    params.autoKeyListening = autoKeyListening.load();

    for (size_t i = 0; i < 12; ++i)
        params.activeNotes[i] = activeNotes[i].load();

    const auto numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        left[i] = engineL.processSample(left[i], params);
        if (right != nullptr)
            right[i] = engineR.processSample(right[i], params);
    }

    uiNoteMidi.store(engineL.getCurrentNoteMidi());
    uiCents.store(engineL.getCentsError());
    uiVibrato.store(engineL.getVibratoOffset());
    uiVoiced.store(engineL.isVoiced());

    if (params.autoKeyListening)
    {
        const auto est = engineL.getAutoKeyEstimate();
        if (est.ready)
        {
            autoKeyDetectedRoot.store(est.keyRoot);
            autoKeyDetectedScale.store(est.scaleType);
            autoKeyDetectedFlag.store(true);
            autoKeyListening.store(false);
        }
    }
}

juce::AudioProcessorEditor* LiveTuneProcessor::createEditor() { return new LiveTuneEditor(*this); }

void LiveTuneProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void LiveTuneProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new LiveTuneProcessor(); }
