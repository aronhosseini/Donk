#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include "DonkSynth.h"

#include <atomic>
#include <cstdint>

class NRGdonkAudioProcessor : public juce::AudioProcessor
{
public:
    NRGdonkAudioProcessor();
    ~NRGdonkAudioProcessor() override;

    //==============================================================================
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    //==============================================================================
    const juce::String getName() const override;

    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    //==============================================================================
    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    //==============================================================================
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    //==============================================================================
    juce::AudioProcessorValueTreeState& getValueTreeState() noexcept { return apvts; }

    /** Triggers the on-screen speaker (audition). */
    void auditionNote (int midiNote);

    int getCurrentPresetIndex() const noexcept { return currentProgram.load(); }
    int getPresetCount() const noexcept;
    juce::String getPresetName (int index) const;

    std::uint32_t getPresetChangeCounter() const noexcept { return presetCounter.load(); }
    std::uint32_t getNoteOnCounter() const noexcept { return noteOnCounter.load(); }
    int getLastNoteOn() const noexcept { return lastNoteOn.load(); }

private:
    //==============================================================================
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    void cacheParameterPointers();
    nrg::Params readParams() const;

    //==============================================================================
    juce::AudioProcessorValueTreeState apvts;

    juce::AudioParameterFloat*  pitchParam   = nullptr;
    juce::AudioParameterFloat*  decayParam   = nullptr;
    juce::AudioParameterFloat*  toneParam    = nullptr;
    juce::AudioParameterFloat*  fmParam      = nullptr;
    juce::AudioParameterFloat*  fdecayParam  = nullptr;
    juce::AudioParameterFloat*  subParam     = nullptr;
    juce::AudioParameterFloat*  layerParam   = nullptr;
    juce::AudioParameterFloat*  satParam     = nullptr;
    juce::AudioParameterFloat*  sidesParam   = nullptr;
    juce::AudioParameterFloat*  noiseParam   = nullptr;
    juce::AudioParameterFloat*  smashParam   = nullptr;
    juce::AudioParameterFloat*  volumeParam  = nullptr;

    juce::AudioParameterBool*   swoopParam   = nullptr;
    juce::AudioParameterBool*   driveParam   = nullptr;
    juce::AudioParameterBool*   glideParam   = nullptr;

    juce::AudioParameterChoice* engineParam    = nullptr;
    juce::AudioParameterChoice* layertypeParam = nullptr;
    juce::AudioParameterChoice* noisetypeParam = nullptr;

    //==============================================================================
    nrg::DonkSynth synth;

    std::atomic<int> currentProgram { 0 };
    std::atomic<int> pendingAuditionNote { -1 };

    std::atomic<std::uint32_t> presetCounter { 0 };
    std::atomic<std::uint32_t> noteOnCounter { 0 };
    std::atomic<int> lastNoteOn { 36 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NRGdonkAudioProcessor)
};
