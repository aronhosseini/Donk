#pragma once

#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>

#include <array>
#include <cstdint>
#include <vector>

namespace nrg
{

//==============================================================================
struct Params
{
    float pitch = 11.0f;
    float decay = 300.0f;
    float tone = 0.35f;
    float fm = 0.7f;
    float fdecay = 25.0f;
    float sub = 0.7f;
    float layer = 0.0f;
    float sat = 0.0f;
    float sides = 0.0f;
    float noise = 0.0f;
    float smash = 0.0f;
    float volumeDb = -3.0f;

    bool swoop = false;
    bool drive = false;
    bool glide = false;

    int engine = 0;
    int layertype = 0;
    int noisetype = 0;
};

//==============================================================================
/** The original plugin's DonkVoice. */
struct Voice
{
    bool active = false;
    bool released = false;

    double phase = 0.0;          // main oscillator phase (radians, 0..2pi)
    double phase2 = 0.0;         // FM / second oscillator phase
    double time = 0.0;           // seconds since note-on
    double glideCurrent = 0.0;   // current (smoothed) frequency
    double glideTarget = 0.0;    // target frequency
    double subPhase = 0.0;
    double subRatio = 1.0;

    double layerPhase1 = 0.0;
    double layerPhase2 = 0.25;
    double layerLp1 = 0.0;
    double layerLp2 = 0.0;

    int engine = 0;
    double oscPhase = 0.5;

    double svf1Low = 0.0;
    double svf1Band = 0.0;
    double svf2Low = 0.0;
    double svf2Band = 0.0;

    double woodPhase1 = 0.0;
    double woodPhase2 = 0.0;

    std::uint32_t rng = 0x1337c0deu;
    double sampleHoldPhase = 1.0;
    double sampleHoldValue = 0.0;

    double noiseLp1 = 0.0;
    double noiseLp2 = 0.0;

    float velocityGain = 1.0f;
    float releaseEnv = 1.0f;

    void clear();
};

//==============================================================================
class DonkSynth
{
public:
    DonkSynth();

    void prepare (double sampleRate);
    void reset();

    void setParams (const Params& newParams);

    void handleMidi (const juce::MidiMessage& message);
    void triggerAudition (int midiNote);

    /** Renders a block, dispatching MIDI events at their sample positions. */
    void process (juce::AudioBuffer<float>& buffer,
                  const juce::MidiBuffer& midi,
                  int numSamples);

private:
    static constexpr int kNumVoices = 2;

    void startVoice (int voiceIndex, int midiNote, float velocity, bool audition);
    void renderVoice (Voice& voice, bool noiseEnabled,
                      float& mainOut, float& subOut, float& noiseOut);
    void renderSample (float& outL, float& outR);
    void allNotesOff();

    double sampleRate = 44100.0;

    Params params;

    Voice voices[kNumVoices];
    int currentVoice = 0;
    std::vector<int> noteStack;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> subSm, satSm, sidesSm, noiseSm, smashSm, volumeSm;
    bool firstParams = true;

    // Effect state ------------------------------------------------------------
    std::array<juce::dsp::IIR::Filter<float>, 4> hp115;
    std::array<juce::dsp::IIR::Filter<float>, 2> hp220;

    juce::dsp::LinkwitzRileyFilter<float> lrLow120;   // lowpass 120
    juce::dsp::LinkwitzRileyFilter<float> lrHigh120;  // highpass 120
    juce::dsp::LinkwitzRileyFilter<float> lrLow2500;  // lowpass 2500
    juce::dsp::LinkwitzRileyFilter<float> lrHigh2500; // highpass 2500
    juce::dsp::LinkwitzRileyFilter<float> lrAll2500;  // allpass 2500

    struct AllpassStage
    {
        std::vector<float> buffer;
        std::size_t writePos = 0;

        void prepare (double sr, double seconds);
        void reset();
        float process (float x) noexcept;
    };

    std::array<AllpassStage, 4> diffuser;

    struct CompressorBand
    {
        float env = 0.0f;
        float thresholdLow = -38.0f;
        float thresholdHigh = -20.0f;
        float ratioLow = 2.0f;
        float ratioHigh = 3.0f;
        float knee = 6.0f;
        float makeupDb = 4.5f;
        float attackCoeff = 0.0f;
        float releaseCoeff = 0.0f;
    };

    CompressorBand bands[3];
    float band2GainBlend = 1.0f;

    float satState = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DonkSynth)
};

} // namespace nrg
