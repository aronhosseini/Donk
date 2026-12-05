#include "PluginProcessor.h"
#if ! NRGDONK_HEADLESS_TEST
 #include "PluginEditor.h"
#endif
#include "Presets.h"

#include <cstring>

namespace
{
constexpr juce::int32 stateMagic = 0x21324356;
constexpr const char* stateRootType = "NRGdonk";

void setFloatParameter (juce::RangedAudioParameter* parameter, float value)
{
    if (parameter != nullptr)
        parameter->setValueNotifyingHost (parameter->convertTo0to1 (value));
}

void setBoolParameter (juce::AudioParameterBool* parameter, bool value)
{
    if (parameter != nullptr)
        *parameter = value;
}

void setChoiceParameter (juce::AudioParameterChoice* parameter, int index)
{
    if (parameter != nullptr)
        *parameter = juce::jlimit (0, parameter->choices.size() - 1, index);
}
} // namespace

//==============================================================================
NRGdonkAudioProcessor::NRGdonkAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, juce::Identifier (stateRootType), createParameterLayout())
{
    cacheParameterPointers();

    // The original plugin defaults to the last factory preset ("NEWT"), whose
    // values are also the UI's default knob positions.
    currentProgram.store (nrg::kNumPresets - 1);
}

NRGdonkAudioProcessor::~NRGdonkAudioProcessor() = default;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout NRGdonkAudioProcessor::createParameterLayout()
{
    using Range = juce::NormalisableRange<float>;

    std::vector<std::unique_ptr<juce::RangedAudioParameter>> parameters;
    parameters.reserve (20);

    auto addFloat = [&parameters] (const char* id, const char* name,
                                   Range range, float defaultValue)
    {
        parameters.push_back (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, range, defaultValue));
    };

    addFloat ("pitch",  "Pitch",  Range (0.0f, 24.0f, 0.0f, 1.0f),    11.0f);
    addFloat ("decay",  "Decay",  Range (80.0f, 1500.0f, 0.0f, 0.5f), 300.0f);
    addFloat ("tone",   "Tone",   Range (0.0f, 1.0f, 0.0f, 1.0f),     0.35f);
    addFloat ("fm",     "FM",     Range (0.0f, 1.0f, 0.0f, 1.0f),     0.7f);
    addFloat ("fdecay", "F.Decay", Range (4.0f, 250.0f, 0.0f, 0.335f), 25.0f);
    addFloat ("sub",    "Sub",    Range (0.0f, 1.0f, 0.0f, 1.0f),     0.7f);
    addFloat ("layer",  "Layer",  Range (0.0f, 1.0f, 0.0f, 1.0f),     0.0f);
    addFloat ("sat",    "Sat",    Range (0.0f, 1.0f, 0.0f, 1.0f),     0.0f);
    addFloat ("sides",  "Sides",  Range (0.0f, 1.0f, 0.0f, 1.0f),     0.0f);
    addFloat ("noise",  "Noise",  Range (0.0f, 1.0f, 0.0f, 1.0f),     0.0f);
    addFloat ("smash",  "Smash",  Range (0.0f, 1.0f, 0.0f, 1.0f),     0.0f);
    addFloat ("volume", "Volume", Range (-24.0f, 6.0f, 0.0f, 1.0f),   -3.0f);

    parameters.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "swoop", 1 }, "Swoop", false));
    parameters.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "drive", 1 }, "Drive", false));
    parameters.push_back (std::make_unique<juce::AudioParameterBool> (
        juce::ParameterID { "glide", 1 }, "Glide", false));

    parameters.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "engine", 1 }, "Engine",
        juce::StringArray { "FM", "SQUARE", "SAW", "PULSE", "ACID", "WOOD" }, 0));

    parameters.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "layertype", 1 }, "Layer Type",
        juce::StringArray { "REESE", "SAW", "SQUARE", "OCTAVE" }, 0));

    parameters.push_back (std::make_unique<juce::AudioParameterChoice> (
        juce::ParameterID { "noisetype", 1 }, "Noise Type",
        juce::StringArray { "WHITE", "AIR", "CLICK", "GRIT" }, 0));

    return { parameters.begin(), parameters.end() };
}

void NRGdonkAudioProcessor::cacheParameterPointers()
{
    pitchParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("pitch"));
    decayParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("decay"));
    toneParam    = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("tone"));
    fmParam      = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("fm"));
    fdecayParam  = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("fdecay"));
    subParam     = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("sub"));
    layerParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("layer"));
    satParam     = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("sat"));
    sidesParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("sides"));
    noiseParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("noise"));
    smashParam   = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("smash"));
    volumeParam  = dynamic_cast<juce::AudioParameterFloat*>  (apvts.getParameter ("volume"));

    swoopParam   = dynamic_cast<juce::AudioParameterBool*>   (apvts.getParameter ("swoop"));
    driveParam   = dynamic_cast<juce::AudioParameterBool*>   (apvts.getParameter ("drive"));
    glideParam   = dynamic_cast<juce::AudioParameterBool*>   (apvts.getParameter ("glide"));

    engineParam    = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("engine"));
    layertypeParam = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("layertype"));
    noisetypeParam = dynamic_cast<juce::AudioParameterChoice*> (apvts.getParameter ("noisetype"));
}

//==============================================================================
void NRGdonkAudioProcessor::prepareToPlay (double sampleRate, int /*samplesPerBlock*/)
{
    synth.prepare (sampleRate);
    synth.setParams (readParams());
}

void NRGdonkAudioProcessor::releaseResources()
{
}

bool NRGdonkAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& mainOutput = layouts.getMainOutputChannelSet();

    if (mainOutput != juce::AudioChannelSet::stereo()
        && mainOutput != juce::AudioChannelSet::mono())
        return false;

    return layouts.getMainInputChannelSet().isDisabled();
}

//==============================================================================
nrg::Params NRGdonkAudioProcessor::readParams() const
{
    nrg::Params p;

    if (pitchParam  != nullptr) p.pitch      = pitchParam->get();
    if (decayParam  != nullptr) p.decay      = decayParam->get();
    if (toneParam   != nullptr) p.tone       = toneParam->get();
    if (fmParam     != nullptr) p.fm         = fmParam->get();
    if (fdecayParam != nullptr) p.fdecay     = fdecayParam->get();
    if (subParam    != nullptr) p.sub        = subParam->get();
    if (layerParam  != nullptr) p.layer      = layerParam->get();
    if (satParam    != nullptr) p.sat        = satParam->get();
    if (sidesParam  != nullptr) p.sides      = sidesParam->get();
    if (noiseParam  != nullptr) p.noise      = noiseParam->get();
    if (smashParam  != nullptr) p.smash      = smashParam->get();
    if (volumeParam != nullptr) p.volumeDb   = volumeParam->get();

    if (swoopParam != nullptr) p.swoop = swoopParam->get();
    if (driveParam != nullptr) p.drive = driveParam->get();
    if (glideParam != nullptr) p.glide = glideParam->get();

    if (engineParam    != nullptr) p.engine    = engineParam->getIndex();
    if (layertypeParam != nullptr) p.layertype = layertypeParam->getIndex();
    if (noisetypeParam != nullptr) p.noisetype = noisetypeParam->getIndex();

    return p;
}

void NRGdonkAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                          juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    buffer.clear();

    if (buffer.getNumChannels() < 1 || numSamples <= 0)
        return;

    // Pick up any audition requests coming from the web UI.
    const int note = pendingAuditionNote.exchange (-1);

    if (note >= 0)
        synth.triggerAudition (note);

    // Let the UI animate for incoming notes.
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            lastNoteOn.store (message.getNoteNumber());
            noteOnCounter.fetch_add (1);
        }
    }

    synth.setParams (readParams());
    synth.process (buffer, midiMessages, numSamples);
}

//==============================================================================
juce::AudioProcessorEditor* NRGdonkAudioProcessor::createEditor()
{
#if NRGDONK_HEADLESS_TEST
    return nullptr;
#else
    return new NRGdonkAudioProcessorEditor (*this);
#endif
}

bool NRGdonkAudioProcessor::hasEditor() const
{
#if NRGDONK_HEADLESS_TEST
    return false;
#else
    return true;
#endif
}

//==============================================================================
const juce::String NRGdonkAudioProcessor::getName() const
{
    return "NRGdonk";
}

bool NRGdonkAudioProcessor::acceptsMidi() const
{
    return true;
}

bool NRGdonkAudioProcessor::producesMidi() const
{
    return false;
}

bool NRGdonkAudioProcessor::isMidiEffect() const
{
    return false;
}

double NRGdonkAudioProcessor::getTailLengthSeconds() const
{
    return 2.0;
}

//==============================================================================
int NRGdonkAudioProcessor::getNumPrograms()
{
    return nrg::kNumPresets;
}

int NRGdonkAudioProcessor::getCurrentProgram()
{
    return currentProgram.load();
}

void NRGdonkAudioProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= nrg::kNumPresets)
        return;

    const auto& preset = nrg::kPresets[index];

    setFloatParameter  (pitchParam,   preset.pitch);
    setFloatParameter  (decayParam,   preset.decay);
    setFloatParameter  (toneParam,    preset.tone);
    setFloatParameter  (fmParam,      preset.fm);
    setFloatParameter  (fdecayParam,  preset.fdecay);
    setFloatParameter  (subParam,     preset.sub);
    setFloatParameter  (layerParam,   preset.layer);
    setFloatParameter  (satParam,     preset.sat);
    setFloatParameter  (sidesParam,   preset.sides);
    setFloatParameter  (noiseParam,   preset.noise);
    setFloatParameter  (smashParam,   preset.smash);
    setFloatParameter  (volumeParam,  preset.volume);

    setBoolParameter   (swoopParam,   preset.swoop);
    setBoolParameter   (driveParam,   preset.drive);
    setBoolParameter   (glideParam,   preset.glide);

    setChoiceParameter (engineParam,    preset.engine);
    setChoiceParameter (layertypeParam, preset.layertype);
    setChoiceParameter (noisetypeParam, preset.noisetype);

    currentProgram.store (index);
    presetCounter.fetch_add (1);
}

const juce::String NRGdonkAudioProcessor::getProgramName (int index)
{
    if (index >= 0 && index < nrg::kNumPresets)
        return nrg::kPresets[index].name;

    return {};
}

void NRGdonkAudioProcessor::changeProgramName (int /*index*/, const juce::String& /*newName*/)
{
}

int NRGdonkAudioProcessor::getPresetCount() const noexcept
{
    return nrg::kNumPresets;
}

juce::String NRGdonkAudioProcessor::getPresetName (int index) const
{
    if (index >= 0 && index < nrg::kNumPresets)
        return nrg::kPresets[index].name;

    return {};
}

void NRGdonkAudioProcessor::auditionNote (int midiNote)
{
    const int note = juce::jlimit (0, 127, midiNote);
    pendingAuditionNote.store (note);
    lastNoteOn.store (note);
    noteOnCounter.fetch_add (1);
}

//==============================================================================
void NRGdonkAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram.load(), nullptr);

    std::unique_ptr<juce::XmlElement> xml (state.createXml());

    if (xml == nullptr)
    {
        destData.reset();
        return;
    }

    juce::MemoryOutputStream xmlStream;
    xml->writeTo (xmlStream);

    const auto xmlSize = (juce::int32) xmlStream.getDataSize();

    destData.setSize ((size_t) 8 + (size_t) xmlSize + 1);
    auto* destination = static_cast<char*> (destData.getData());

    std::memcpy (destination, &stateMagic, 4);
    std::memcpy (destination + 4, &xmlSize, 4);
    std::memcpy (destination + 8, xmlStream.getData(), (size_t) xmlSize);
    destination[8 + xmlSize] = 0;
}

void NRGdonkAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 8)
        return;

    const auto* bytes = static_cast<const char*> (data);

    juce::int32 magic = 0;
    std::memcpy (&magic, bytes, 4);

    if (magic != stateMagic)
        return;

    juce::int32 xmlSize = 0;
    std::memcpy (&xmlSize, bytes + 4, 4);

    if (xmlSize <= 0)
        return;

    const int available = sizeInBytes - 8;
    const int length = juce::jmin ((int) xmlSize, available);

    std::unique_ptr<juce::XmlElement> xml (
        juce::parseXML (juce::String::fromUTF8 (bytes + 8, length)));

    if (xml == nullptr)
        return;

    if (! xml->getTagName().equalsIgnoreCase (apvts.state.getType().toString()))
        return;

    const int program = xml->getIntAttribute ("program", currentProgram.load());
    currentProgram.store (juce::jlimit (0, nrg::kNumPresets - 1, program));

    auto tree = juce::ValueTree::fromXml (*xml);

    if (tree.isValid())
        apvts.replaceState (tree);

    presetCounter.fetch_add (1);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NRGdonkAudioProcessor();
}
