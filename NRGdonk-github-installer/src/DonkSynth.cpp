#include "DonkSynth.h"

#include <algorithm>
#include <cmath>

namespace nrg
{
namespace
{
constexpr double twoPi = 6.283185307179586476925286766559;
constexpr double phaseWrap = 64.0 * twoPi; // the original only runs fmod occasionally
constexpr double ln2 = 0.693147180559945309417232121458;

inline double noteFrequency (int midiNote) noexcept
{
    return 440.0 * std::exp2 ((double) (midiNote - 69) / 12.0);
}

inline double polyBlep (double t, double dt) noexcept
{
    if (dt <= 0.0)
        return 0.0;

    if (t < dt)
    {
        t /= dt;
        return t + t - t * t - 1.0;
    }

    if (t > 1.0 - dt)
    {
        t = (t - 1.0) / dt;
        return t * t + t + t + 1.0;
    }

    return 0.0;
}

inline double wrap01 (double x) noexcept
{
    x -= std::floor (x);
    return x;
}

inline double sawWave (double phase, double dt) noexcept
{
    return 2.0 * phase - 1.0 - polyBlep (phase, dt);
}

inline double squareWave (double phase, double dt) noexcept
{
    const double polarity = phase < 0.5 ? -1.0 : 1.0;
    return polarity + polyBlep (phase, dt) - polyBlep (wrap01 (phase + 0.5), dt);
}

inline double pulseWave (double phase, double dt) noexcept
{
    return sawWave (phase, dt) - sawWave (wrap01 (phase + 0.18), dt);
}
} // namespace

//==============================================================================
void Voice::clear()
{
    *this = Voice{};
}

//==============================================================================
DonkSynth::DonkSynth() = default;

void DonkSynth::prepare (double newSampleRate)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;

    subSm.reset (sampleRate, 0.02);
    satSm.reset (sampleRate, 0.03);
    sidesSm.reset (sampleRate, 0.03);
    noiseSm.reset (sampleRate, 0.02);
    smashSm.reset (sampleRate, 0.03);
    volumeSm.reset (sampleRate, 0.02);

    firstParams = true;

    const float q115[4] = { 0.5098f, 0.6013f, 0.9f, 2.5629f };
    juce::dsp::ProcessSpec spec { sampleRate, 1, 1 };

    for (int i = 0; i < 4; ++i)
    {
        hp115[(size_t) i].coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 115.0, q115[i]);
        hp115[(size_t) i].prepare (spec);
        hp115[(size_t) i].reset();
    }

    hp220[0].coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 220.0, 0.5412f);
    hp220[1].coefficients = juce::dsp::IIR::Coefficients<float>::makeHighPass (sampleRate, 220.0, 1.3066f);

    for (auto& f : hp220)
    {
        f.prepare (spec);
        f.reset();
    }

    lrLow120.prepare (spec);
    lrHigh120.prepare (spec);
    lrLow2500.prepare (spec);
    lrHigh2500.prepare (spec);
    lrAll2500.prepare (spec);

    lrLow120.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    lrHigh120.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    lrLow2500.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    lrHigh2500.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    lrAll2500.setType (juce::dsp::LinkwitzRileyFilterType::allpass);

    lrLow120.setCutoffFrequency (120.0f);
    lrHigh120.setCutoffFrequency (120.0f);
    lrLow2500.setCutoffFrequency (2500.0f);
    lrHigh2500.setCutoffFrequency (2500.0f);
    lrAll2500.setCutoffFrequency (2500.0f);

    lrLow120.reset();
    lrHigh120.reset();
    lrLow2500.reset();
    lrHigh2500.reset();
    lrAll2500.reset();

    diffuser[0].prepare (sampleRate, 0.0017);
    diffuser[1].prepare (sampleRate, 0.0031);
    diffuser[2].prepare (sampleRate, 0.0053);
    diffuser[3].prepare (sampleRate, 0.0079);

    auto setupBand = [this] (int i, float lo, float hi, float rlo, float rhi, float knee, float makeup)
    {
        auto& b = bands[i];
        b.env = 0.0f;
        b.thresholdLow = lo;
        b.thresholdHigh = hi;
        b.ratioLow = rlo;
        b.ratioHigh = rhi;
        b.knee = knee;
        b.makeupDb = makeup;
        b.attackCoeff = (float) std::exp (-1.0 / (sampleRate * 0.003));
        b.releaseCoeff = (float) std::exp (-1.0 / (sampleRate * 0.09));
    };

    setupBand (0, -38.0f, -20.0f, 2.0f, 3.0f, 6.0f, 4.5f);
    setupBand (1, -42.0f, -26.0f, 3.5f, 10.0f, 18.0f, 4.0f);
    setupBand (2, -42.0f, -28.0f, 3.5f, 10.0f, 18.0f, 5.0f);

    satState = 0.0f;
    band2GainBlend = 1.0f;

    reset();
}

void DonkSynth::reset()
{
    for (auto& v : voices)
        v.clear();

    currentVoice = 0;
    noteStack.clear();

    for (auto& f : hp115)
        f.reset();

    for (auto& f : hp220)
        f.reset();

    lrLow120.reset();
    lrHigh120.reset();
    lrLow2500.reset();
    lrHigh2500.reset();
    lrAll2500.reset();

    for (auto& d : diffuser)
        d.reset();

    for (auto& b : bands)
        b.env = 0.0f;

    satState = 0.0f;
    band2GainBlend = 1.0f;
}

void DonkSynth::setParams (const Params& newParams)
{
    params = newParams;

    const float volumeGain = params.volumeDb <= -100.0f
                               ? 0.0f
                               : std::pow (10.0f, params.volumeDb * 0.05f);

    if (firstParams)
    {
        subSm.setCurrentAndTargetValue (params.sub);
        satSm.setCurrentAndTargetValue (params.sat);
        sidesSm.setCurrentAndTargetValue (params.sides);
        noiseSm.setCurrentAndTargetValue (params.noise);
        smashSm.setCurrentAndTargetValue (params.smash);
        volumeSm.setCurrentAndTargetValue (volumeGain);
        firstParams = false;
    }
    else
    {
        subSm.setTargetValue (params.sub);
        satSm.setTargetValue (params.sat);
        sidesSm.setTargetValue (params.sides);
        noiseSm.setTargetValue (params.noise);
        smashSm.setTargetValue (params.smash);
        volumeSm.setTargetValue (volumeGain);
    }
}

//==============================================================================
void DonkSynth::startVoice (int voiceIndex, int midiNote, float velocity, bool audition)
{
    auto& v = voices[voiceIndex];
    v.clear();

    v.engine = params.engine;
    v.glideCurrent = noteFrequency (midiNote);
    v.glideTarget = v.glideCurrent;

    double ratio = 1.0;
    while (v.glideCurrent * ratio >= 84.0)
        ratio *= 0.5;
    v.subRatio = ratio;

    v.velocityGain = audition ? 0.954f : 0.55f + 0.45f * juce::jlimit (0.0f, 1.0f, velocity);
    v.active = true;
}

void DonkSynth::handleMidi (const juce::MidiMessage& message)
{
    if (message.isNoteOn())
    {
        const int note = message.getNoteNumber();

        // Remove an existing instance of this note, then push it on top.
        noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());
        noteStack.push_back (note);

        auto& cur = voices[currentVoice];

        if (params.glide && cur.active && ! cur.released && noteStack.size() > 1)
        {
            cur.glideTarget = noteFrequency (note);
            return;
        }

        if (cur.active)
            cur.released = true;

        currentVoice ^= 1;
        startVoice (currentVoice, note, message.getFloatVelocity(), false);
        return;
    }

    if (message.isNoteOff())
    {
        const int note = message.getNoteNumber();
        const bool wasTop = ! noteStack.empty() && noteStack.back() == note;

        noteStack.erase (std::remove (noteStack.begin(), noteStack.end(), note), noteStack.end());

        if (! (wasTop && params.glide))
            return;

        if (noteStack.empty())
            return;

        auto& cur = voices[currentVoice];
        if (cur.active && ! cur.released)
            cur.glideTarget = noteFrequency (noteStack.back());

        return;
    }

    if (message.isAllNotesOff() || message.isAllSoundOff())
        allNotesOff();
}

void DonkSynth::allNotesOff()
{
    noteStack.clear();

    for (auto& v : voices)
    {
        if (v.active)
            v.released = true;
    }
}

void DonkSynth::triggerAudition (int midiNote)
{
    auto& cur = voices[currentVoice];

    if (params.glide && cur.active && ! cur.released && noteStack.size() > 1)
    {
        cur.glideTarget = noteFrequency (midiNote);
        return;
    }

    if (cur.active)
        cur.released = true;

    currentVoice ^= 1;
    startVoice (currentVoice, midiNote, 1.0f, true);
}

//==============================================================================
void DonkSynth::renderVoice (Voice& v, bool noiseEnabled,
                             float& mainOut, float& subOut, float& noiseOut)
{
    mainOut = subOut = noiseOut = 0.0f;

    if (! v.active)
        return;

    const double t = v.time;

    // Glide smoothing (one-pole, 25 ms).
    if (v.glideCurrent != v.glideTarget)
    {
        const double coeff = 1.0 - std::exp (-1.0 / (0.025 * sampleRate));
        v.glideCurrent += (v.glideTarget - v.glideCurrent) * coeff;

        if (std::abs (v.glideCurrent - v.glideTarget) < 0.01)
            v.glideCurrent = v.glideTarget;
    }

    const double glideFreq = v.glideCurrent;
    const double pitchTau = params.swoop ? 0.03 : 0.006;
    const double pitchFactor = std::exp2 (std::exp (-t / pitchTau) * (double) params.pitch / 5.0);

    double oscFreq = pitchFactor * glideFreq;
    oscFreq = juce::jlimit (5.0, 0.45 * sampleRate, oscFreq);

    const double fmTau = (double) params.fdecay * 0.001;
    const double fmEnv = std::exp (-t / fmTau);

    const double mainPhase = v.phase;
    double mainSignal = 0.0;

    if (v.engine == 5)
    {
        // WOOD
        const double f1 = juce::jmin (0.45 * sampleRate, oscFreq * 3.93);
        const double f2 = juce::jmin (0.45 * sampleRate, oscFreq * 9.2);

        v.woodPhase1 += (twoPi / sampleRate) * f1;
        v.woodPhase2 += (twoPi / sampleRate) * f2;

        if (v.woodPhase1 >= twoPi)
            v.woodPhase1 -= twoPi;
        if (v.woodPhase2 >= twoPi)
            v.woodPhase2 -= twoPi;

        const double amp1 = (double) params.fm * 0.85 + 0.15;
        const double amp2 = (double) params.tone * 0.75 + 0.25;
        const double env1 = std::exp (-t / fmTau);
        const double env2 = std::exp (-t / (2.0 * fmTau));
        const double env3 = std::exp (-t / (3.0 * fmTau));

        mainSignal = (amp1 * std::sin (v.woodPhase1) * env1
                      + env2 * amp2 * std::sin (v.woodPhase2)
                      + std::sin (mainPhase) * 0.55
                      + env3 * (std::sin (mainPhase + mainPhase) * 0.35)) * 0.8;
    }
    else
    {
        const double fmMod = std::pow ((double) params.tone, 1.4) * 3.2
                             + 6.0 * (double) params.fm * fmEnv;
        const double fmSignal = std::sin (std::sin (v.phase2) * fmMod + mainPhase);

        if (v.engine < 1)
        {
            const double w1 = (double) params.tone * 0.65 + 0.35;
            const double w2 = (1.0 - (double) params.tone) * 0.8 + 0.2;
            mainSignal = (std::sin (mainPhase) * w2 + fmSignal * w1) / (w1 + w2);
        }
        else
        {
            const double dt = oscFreq / sampleRate;
            const double phase = v.oscPhase;

            double osc = 0.0;
            double q1 = 0.7;
            double q2 = 1.2;
            double gain = 1.0;

            if (v.engine == 1) // SQUARE
            {
                osc = squareWave (phase, dt);
                q1 = 0.7; q2 = 1.2; gain = 0.85;
            }
            else if (v.engine == 2) // SAW
            {
                osc = sawWave (phase, dt);
                q1 = 0.7; q2 = 1.2; gain = 1.15;
            }
            else if (v.engine == 3) // PULSE
            {
                osc = pulseWave (phase, dt);
                q1 = 0.7; q2 = 2.2; gain = 0.85;
            }
            else // ACID
            {
                osc = sawWave (phase, dt);
                q1 = 0.9; q2 = 6.5; gain = 0.75;
            }

            double cutoff = std::exp2 ((double) params.tone * 5.0
                                       + (double) params.fm * 6.5 * fmEnv)
                            * std::sqrt (glideFreq / 65.4) * 110.0;

            cutoff = juce::jlimit (40.0, juce::jmin (0.4 * sampleRate, 16000.0), cutoff);
            const double k = std::tan (juce::MathConstants<double>::pi * cutoff / sampleRate);

            // First 2-pole TPT SVF (low-pass output).
            {
                const double denom = 1.0 + (1.0 / q1 + k) * k;
                const double band = ((osc - v.svf1Low) * k + v.svf1Band) / denom;
                const double low = k * band + v.svf1Low;

                v.svf1Band = 2.0 * band - v.svf1Band;
                v.svf1Low = 2.0 * low - v.svf1Low;
                osc = low;
            }

            // Second 2-pole TPT SVF.
            {
                const double denom = 1.0 + (1.0 / q2 + k) * k;
                const double band = ((osc - v.svf2Low) * k + v.svf2Band) / denom;
                const double low = k * band + v.svf2Low;

                v.svf2Band = 2.0 * band - v.svf2Band;
                v.svf2Low = 2.0 * low - v.svf2Low;
                osc = low;
            }

            mainSignal = osc * gain;
        }
    }

    // Layer oscillator (mixed into the main signal before the envelope).
    if (params.layer > 1.0e-4f)
    {
        const double dt = oscFreq / sampleRate;
        double layerSignal = 0.0;

        if (params.layertype == 0) // REESE
        {
            const double inc1 = 1.00812 * dt;
            const double inc2 = 0.99194 * dt;

            layerSignal = (sawWave (v.layerPhase1, inc1) + sawWave (v.layerPhase2, inc2)) * 0.55;

            v.layerPhase1 = wrap01 (v.layerPhase1 + inc1);
            v.layerPhase2 = wrap01 (v.layerPhase2 + inc2);
        }
        else if (params.layertype == 1) // SAW
        {
            layerSignal = sawWave (v.layerPhase1, dt) * 0.8;
            v.layerPhase1 = wrap01 (v.layerPhase1 + dt);
        }
        else if (params.layertype == 2) // SQUARE
        {
            layerSignal = squareWave (v.layerPhase1, dt) * 0.7;
            v.layerPhase1 = wrap01 (v.layerPhase1 + dt);
        }
        else // OCTAVE (triangle at 2x)
        {
            const double inc = 2.0 * dt;
            layerSignal = 1.0 - 4.0 * std::abs (v.layerPhase1 - 0.5);
            v.layerPhase1 = wrap01 (v.layerPhase1 + inc);
        }

        const double lpCoeff = 1.0 - std::exp (-twoPi * 1800.0 / sampleRate);
        v.layerLp1 += (layerSignal - v.layerLp1) * lpCoeff;
        v.layerLp2 += (v.layerLp1 - v.layerLp2) * lpCoeff;

        mainSignal += (double) params.layer * v.layerLp2 * 0.9;
    }

    // Amp envelope: 60 dB decay over the decay time, with a 1 ms attack.
    const double attack = juce::jmin (t / 0.001, 1.0);
    const double ampEnv = std::exp (-6.907755 * t / ((double) params.decay * 0.001)) * attack;

    // Sub oscillator.
    double subSignal = std::sin (v.subPhase) * ampEnv;

    // Noise generator.
    double noiseSignal = 0.0;

    if (noiseEnabled)
    {
        std::uint32_t r = v.rng;
        r ^= r << 13;
        r ^= r >> 17;
        r ^= r << 5;
        v.rng = r;

        const double rnd = (double) r * 4.656612874161595e-10 - 1.0;

        if (params.noisetype == 2) // CLICK
        {
            const double c = 1.0 - std::exp (-twoPi * 1500.0 / sampleRate);
            const double lp1 = v.noiseLp1 + (rnd - v.noiseLp1) * c;
            v.noiseLp1 = lp1;

            const double hp1 = rnd - lp1;
            const double lp2 = v.noiseLp2 + (hp1 - v.noiseLp2) * c;
            v.noiseLp2 = lp2;

            const double hp2 = (hp1 - lp2) * 0.9;
            const double clickEnv = std::exp (-t / 0.006);
            noiseSignal = juce::jmin (1.0, 100.0 * ampEnv) * clickEnv * attack * hp2;
        }
        else if (params.noisetype == 1) // AIR
        {
            const double c = 1.0 - std::exp (-twoPi * 4000.0 / sampleRate);
            const double lp1 = v.noiseLp1 + (rnd - v.noiseLp1) * c;
            v.noiseLp1 = lp1;

            const double hp1 = rnd - lp1;
            const double lp2 = v.noiseLp2 + (hp1 - v.noiseLp2) * c;
            v.noiseLp2 = lp2;

            noiseSignal = (hp1 - lp2) * 0.6;
        }
        else if (params.noisetype == 3) // GRIT
        {
            v.sampleHoldPhase += 16.0 * oscFreq / sampleRate;

            if (v.sampleHoldPhase >= 1.0)
            {
                v.sampleHoldPhase -= std::floor (v.sampleHoldPhase);
                v.sampleHoldValue = rnd;
            }

            noiseSignal = v.sampleHoldValue * 0.55;
        }
        else // WHITE
        {
            noiseSignal = rnd * 0.45;
        }
    }

    // Release ramp.
    if (v.released)
    {
        v.releaseEnv += (float) (-1.0 / (sampleRate * 0.004));

        if (v.releaseEnv <= 0.0f)
        {
            v.active = false;
            return;
        }

        mainSignal *= v.releaseEnv;
        subSignal *= v.releaseEnv;
        noiseSignal *= v.releaseEnv;
    }

    if (ampEnv < 1.0e-4 && t > 0.01)
        v.active = false;

    // Advance phases.
    const double inc = (oscFreq / sampleRate) * twoPi;
    v.phase += inc;
    v.phase2 += inc + inc;
    v.subPhase += inc * v.subRatio;

    if (v.phase > phaseWrap)
        v.phase = std::fmod (v.phase, twoPi);
    if (v.phase2 > phaseWrap)
        v.phase2 = std::fmod (v.phase2, twoPi);
    if (v.subPhase > phaseWrap)
        v.subPhase = std::fmod (v.subPhase, twoPi);

    v.oscPhase = wrap01 (v.oscPhase + oscFreq / sampleRate);

    v.time = t + 1.0 / sampleRate;

    mainOut = (float) (mainSignal * ampEnv * (double) v.velocityGain);
    subOut = (float) subSignal;
    noiseOut = (float) (noiseSignal * ampEnv * (double) v.velocityGain);
}

//==============================================================================
void DonkSynth::AllpassStage::prepare (double sr, double seconds)
{
    const auto n = (std::size_t) juce::jmax (1, (int) (seconds * sr));
    buffer.assign (n, 0.0f);
    writePos = 0;
}

void DonkSynth::AllpassStage::reset()
{
    std::fill (buffer.begin(), buffer.end(), 0.0f);
    writePos = 0;
}

float DonkSynth::AllpassStage::process (float x) noexcept
{
    if (buffer.empty())
        return x;

    const float delayed = buffer[writePos];
    const float y = -0.6f * x + delayed;
    buffer[writePos] = 0.6f * y + x;

    if (++writePos >= buffer.size())
        writePos = 0;

    return y;
}

//==============================================================================
void DonkSynth::renderSample (float& outL, float& outR)
{
    const float noiseLevel = noiseSm.getNextValue();

    float main = 0.0f;
    float sub = 0.0f;
    float noise = 0.0f;

    for (auto& v : voices)
    {
        float vm = 0.0f, vs = 0.0f, vn = 0.0f;
        renderVoice (v, noiseLevel > 0.0f, vm, vs, vn);
        main += vm;
        sub += vs;
        noise += vn;
    }

    const float sat = satSm.getNextValue();
    const float subLevel = subSm.getNextValue();
    const float smash = smashSm.getNextValue();
    const float sideLevel = sidesSm.getNextValue();
    const float volume = volumeSm.getNextValue();

    // Saturate the main oscillator.
    if (sat > 1.0e-4f)
    {
        const float x = main;
        const float drive = std::pow (12.0f, sat);
        const float offset = sat * 0.25f;
        const float prev = satState;
        float avg = 0.0f;

        if (std::abs (x - prev) >= 1.0e-5f)
        {
            const float u1 = x * drive + offset;
            const float u0 = prev * drive + offset;
            const float f1 = std::log1p (std::exp (-2.0f * std::abs (u1))) + std::abs (u1) - (float) ln2;
            const float f0 = std::log1p (std::exp (-2.0f * std::abs (u0))) + std::abs (u0) - (float) ln2;

            avg = (f1 - f0) / ((x - prev) * drive);
        }
        else
        {
            avg = std::tanh ((prev + x) * 0.5f * drive + offset);
        }

        main = ((avg - std::tanh (offset)) / std::sqrt (drive) - x)
               * juce::jmin (sat / 0.1f, 1.0f) + x;
    }

    satState = main;

    // Main + noise through the four 115 Hz high-passes.
    float hp = main + noise * noiseLevel;

    for (auto& f : hp115)
        hp = f.processSample (hp);

    const float mainHP = hp * 1.1f;

    // Sub and mid.
    float mid = sub * 0.8f * subLevel + mainHP;

    // Side source.
    float sideSource = mainHP;

    if (params.drive)
        sideSource = std::tanh (mainHP * 2.8f) * 0.75f;

    for (auto& d : diffuser)
        sideSource = d.process (sideSource);

    sideSource = hp220[0].processSample (sideSource);
    sideSource = hp220[1].processSample (sideSource);

    // Multiband smash input.
    float smashInput = mid;

    if (params.drive)
        smashInput = std::tanh (mid * 2.8f) * 0.75f;

    const float low = lrAll2500.processSample (0, lrLow120.processSample (0, smashInput));
    const float high120 = lrHigh120.processSample (0, smashInput);
    const float midBand = lrLow2500.processSample (0, high120);
    const float highBand = lrHigh2500.processSample (0, high120);

    auto compressBand = [this] (CompressorBand& b, float x) -> float
    {
        const float a = std::abs (x);
        const float coeff = a <= b.env ? b.releaseCoeff : b.attackCoeff;
        b.env = coeff * b.env + (1.0f - coeff) * a;

        float db = -120.0f;

        if (b.env > 0.0f)
            db = juce::jmax (20.0f * std::log10 (b.env), -120.0f);

        float gr = 0.0f;

        if (db <= b.thresholdHigh)
        {
            if (db < b.thresholdLow)
            {
                const float f = (db + 72.0f) / 12.0f;
                const float t = juce::jmin (f, 1.0f);

                gr = (1.0f - 1.0f / b.ratioLow) * (b.thresholdLow - db);
                gr = juce::jmin (gr, b.knee);
                gr *= juce::jmax (t, 0.0f);
            }
        }
        else
        {
            gr = -(1.0f - 1.0f / b.ratioHigh) * (db - b.thresholdHigh);
        }

        float gain = -1.0f;

        if (gr + b.makeupDb > -100.0f)
            gain = std::pow (10.0f, (gr + b.makeupDb) / 20.0f) - 1.0f;

        return gain;
    };

    const float g1 = compressBand (bands[0], low);
    const float g2 = compressBand (bands[1], midBand);
    const float g3 = compressBand (bands[2], highBand);

    band2GainBlend = 1.0f + g2 * smash;

    float smashed;

    if (smash <= 1.0e-4f)
        smashed = low + midBand + highBand;
    else
        smashed = low * (1.0f + g1 * smash)
                  + midBand * band2GainBlend
                  + highBand * (1.0f + g3 * smash);

    const float side = sideSource * band2GainBlend * sideLevel;

    outL = (smashed + side) * volume;
    outR = (smashed - side) * volume;
}

//==============================================================================
void DonkSynth::process (juce::AudioBuffer<float>& buffer,
                         const juce::MidiBuffer& midi,
                         int numSamples)
{
    buffer.clear();

    if (numSamples <= 0)
        return;

    auto* left = buffer.getWritePointer (0, 0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1, 0) : nullptr;

    int sample = 0;

    for (const auto metadata : midi)
    {
        const int pos = juce::jlimit (0, numSamples, metadata.samplePosition);

        for (; sample < pos; ++sample)
        {
            float l = 0.0f, r = 0.0f;
            renderSample (l, r);
            left[sample] = l;
            if (right != nullptr)
                right[sample] = r;
        }

        handleMidi (metadata.getMessage());
    }

    for (; sample < numSamples; ++sample)
    {
        float l = 0.0f, r = 0.0f;
        renderSample (l, r);
        left[sample] = l;
        if (right != nullptr)
            right[sample] = r;
    }
}

} // namespace nrg
