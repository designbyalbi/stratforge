#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
// Factory presets. Anything not listed falls back to the parameter default.
namespace
{
    struct Preset
    {
        juce::String name;
        std::vector<std::pair<juce::String, float>> values;
    };

    const std::vector<Preset>& presets()
    {
        static const std::vector<Preset> list =
        {
            { "Crunch (Default)", {} },

            { "Clean Sparkle", {
                { "decay", 6.0f }, { "bright", 0.8f }, { "pickup", 0.3f },
                { "drive", 3.0f }, { "distType", 0 }, { "bias", 0.0f }, { "tight", 40.0f },
                { "tone", 10000.0f }, { "level", -2.0f },
                { "bass", 0.0f }, { "mid", -1.0f }, { "treble", 3.0f }, { "presence", 3.0f }, { "cab", 1 },
                { "chorusMix", 0.35f }, { "chorusRate", 0.6f }, { "chorusDepth", 0.4f },
                { "reverbMix", 0.2f }, { "reverbSize", 0.5f } } },

            { "Classic Rock", {
                { "drive", 30.0f }, { "distType", 1 }, { "bias", 0.3f }, { "tight", 110.0f },
                { "tone", 5500.0f }, { "level", -9.0f },
                { "bass", 3.0f }, { "mid", 3.0f }, { "midFreq", 750.0f }, { "treble", 1.0f }, { "presence", 1.0f },
                { "cab", 3 }, { "reverbMix", 0.1f } } },

            { "Blues Lead", {
                { "decay", 9.0f }, { "bright", 0.55f }, { "pickup", 0.3f },
                { "drive", 28.0f }, { "distType", 1 }, { "bias", 0.35f }, { "tight", 140.0f },
                { "tone", 6000.0f }, { "level", -9.0f },
                { "mid", 4.0f }, { "midFreq", 900.0f }, { "cab", 2 },
                { "delayTime", 420.0f }, { "delayFb", 0.3f }, { "delayMix", 0.2f },
                { "reverbMix", 0.2f } } },

            { "Hard Rock", {
                { "drive", 38.0f }, { "distType", 2 }, { "bias", 0.15f }, { "tight", 150.0f },
                { "tone", 5500.0f }, { "level", -11.0f },
                { "bass", 3.0f }, { "mid", -2.0f }, { "treble", 3.0f }, { "presence", 2.0f },
                { "cab", 3 }, { "reverbMix", 0.08f } } },

            { "Metal", {
                { "decay", 8.0f }, { "pick", 0.8f }, { "pluckPos", 0.12f }, { "pickup", 0.1f },
                { "drive", 46.0f }, { "distType", 3 }, { "bias", 0.05f }, { "tight", 260.0f },
                { "tone", 5500.0f }, { "level", -12.0f },
                { "bass", 4.0f }, { "mid", -6.0f }, { "midFreq", 650.0f }, { "treble", 4.0f }, { "presence", 3.0f },
                { "cab", 3 }, { "reverbMix", 0.08f } } },

            { "Palm-Muted Chug", {
                { "mute", 0.8f }, { "decay", 6.0f }, { "pick", 0.85f }, { "pluckPos", 0.12f }, { "pickup", 0.1f },
                { "drive", 44.0f }, { "distType", 3 }, { "bias", 0.05f }, { "tight", 280.0f },
                { "tone", 5200.0f }, { "level", -12.0f },
                { "bass", 3.0f }, { "mid", -4.0f }, { "treble", 3.0f }, { "presence", 2.0f },
                { "cab", 3 }, { "reverbMix", 0.05f } } },

            { "Fuzz Face", {
                { "decay", 7.0f }, { "pickup", 0.35f },
                { "drive", 36.0f }, { "distType", 4 }, { "bias", 0.5f }, { "tight", 50.0f },
                { "tone", 4500.0f }, { "level", -10.0f },
                { "bass", 2.0f }, { "cab", 1 }, { "reverbMix", 0.15f } } },

            { "Ambient Shimmer", {
                { "decay", 12.0f }, { "release", 0.8f },
                { "drive", 8.0f }, { "distType", 0 }, { "tight", 80.0f }, { "tone", 7500.0f }, { "level", -5.0f },
                { "cab", 2 },
                { "chorusMix", 0.5f },
                { "delayTime", 520.0f }, { "delayFb", 0.55f }, { "delayMix", 0.35f },
                { "reverbSize", 0.8f }, { "reverbDamp", 0.4f }, { "reverbMix", 0.4f } } },
        };
        return list;
    }

    // Distortion transfer curves (input is already pre-gained)
    inline float shapeCore (int type, float x) noexcept
    {
        switch (type)
        {
            case 0:  return std::tanh (x);                                          // Overdrive
            case 1:  return x >= 0.0f ? x / (1.0f + x) : x / (1.0f - 0.7f * x);     // Tube (asymmetric, soft)
            case 2:  { const float c = juce::jlimit (-1.0f, 1.0f, x);               // Distortion (smooth hard clip)
                       return 1.5f * (c - c * c * c / 3.0f); }
            case 3:  return std::tanh (3.0f * std::tanh (x));                       // Metal (two stages)
            default: return x >= 0.0f ? 1.0f - std::exp (-x)                        // Fuzz
                                      : -(1.0f - std::exp (0.6f * x));
        }
    }
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout StratForgeProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& s = kSpecs[i];
        const juce::ParameterID pid { kParamIds[i], 1 };

        if (i == pDistType)
        {
            layout.add (std::make_unique<juce::AudioParameterChoice> (
                pid, s.name, juce::StringArray { "Overdrive", "Tube", "Distortion", "Metal", "Fuzz" }, 0));
            continue;
        }
        if (i == pCab)
        {
            layout.add (std::make_unique<juce::AudioParameterChoice> (
                pid, s.name, juce::StringArray { "Off", "1x12 Combo", "2x12", "4x12 Stack" }, 2));
            continue;
        }

        juce::NormalisableRange<float> range (s.lo, s.hi, s.step);
        if (s.skewCentre > 0.0f)
            range.setSkewForCentre (s.skewCentre);

        const juce::String unit (s.unit);
        const int dec = s.decimals;
        auto attrs = juce::AudioParameterFloatAttributes()
                        .withStringFromValueFunction ([unit, dec] (float v, int) { return juce::String (v, dec) + unit; });

        layout.add (std::make_unique<juce::AudioParameterFloat> (pid, s.name, range, s.def, attrs));
    }
    return layout;
}

StratForgeProcessor::StratForgeProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (kParamIds[i]);
}

bool StratForgeProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

//==============================================================================
void StratForgeProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    for (auto& v : voices) v.prepare (sr);

    synthBuf.setSize (1, juce::jmax (samplesPerBlock, kChunk));

    oversampling.initProcessing ((size_t) kChunk);
    oversampling.reset();
    setLatencySamples ((int) std::ceil (oversampling.getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sr, (juce::uint32) kChunk, 2 };
    chorus.prepare (spec);
    chorus.reset();

    reverb.setSampleRate (sr);
    reverb.reset();

    const int dlySize = (int) (1.5 * sr) + 8;
    dlyL.assign ((size_t) dlySize, 0.0f);
    dlyR.assign ((size_t) dlySize, 0.0f);
    dlyW = 0;
    dlyLpL = dlyLpR = 0.0f;

    for (auto* b : { &tightHP, &dcBlock, &toneLP, &eqBass, &eqMid, &eqTreble, &eqPresence,
                     &cabHP, &cabLow, &cabMid, &cabLP1, &cabLP2 })
        b->reset();

    for (int i = 0; i < kNumParams; ++i)
        P[i] = raw[(size_t) i]->load();

    levelSm.reset (sr, 0.02);
    levelSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (P[pLevel], -100.0f));
    masterSm.reset (sr, 0.02);
    masterSm.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (P[pVolume], -100.0f));
    delayTimeSm.reset (sr, 0.2);
    delayTimeSm.setCurrentAndTargetValue ((float) (P[pDelayTime] * 0.001 * sr));
    driveGainPrev = juce::Decibels::decibelsToGain (P[pDrive]);

    bendNorm = 0.0f;
    sustainDown = false;
}

//==============================================================================
// MIDI handling
void StratForgeProcessor::noteOn (int note, float velocity)
{
    GuitarVoice* v = nullptr;

    for (auto& x : voices)
        if (x.isActive() && x.note == note) { v = &x; break; }          // re-pick same string

    if (v == nullptr)
        for (auto& x : voices)
            if (! x.isActive()) { v = &x; break; }

    if (v == nullptr)                                                    // steal: released first, then oldest
    {
        uint64_t best = std::numeric_limits<uint64_t>::max();
        for (auto& x : voices)
        {
            const uint64_t score = x.startedAt + (x.released ? 0ull : 1000000000000ull);
            if (score < best) { best = score; v = &x; }
        }
    }

    const float bendSemis = bendNorm * P[pBend];
    v->start (note, velocity, stringParams, bendSemis, rng, ++voiceCounter);
}

void StratForgeProcessor::noteOff (int note)
{
    for (auto& v : voices)
        if (v.isActive() && v.note == note && ! v.released)
        {
            if (sustainDown) v.sustainHeld = true;
            else             v.release();
        }
}

void StratForgeProcessor::allNotesOff()
{
    for (auto& v : voices) v.kill();
}

void StratForgeProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())            noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())      noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())   bendNorm = (float) (m.getPitchWheelValue() - 8192) / 8192.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) allNotesOff();
    else if (m.isController())
    {
        const int cc = m.getControllerNumber();
        if (cc == 1)             // mod wheel -> extra palm mute
            modWheel = (float) m.getControllerValue() / 127.0f;
        else if (cc == 64)       // sustain pedal
        {
            const bool down = m.getControllerValue() >= 64;
            if (sustainDown && ! down)
                for (auto& v : voices)
                    if (v.isActive() && v.sustainHeld) { v.sustainHeld = false; v.release(); }
            sustainDown = down;
        }
    }
}

void StratForgeProcessor::renderVoices (float* dest, int numSamples)
{
    const float bendSemis = bendNorm * P[pBend];

    for (auto& v : voices)
    {
        if (! v.isActive()) continue;
        v.updateCoeffs (stringParams, bendSemis);
        for (int i = 0; i < numSamples; ++i)
        {
            dest[i] += v.tick();
            if (! v.isActive()) break;
        }
    }
}

//==============================================================================
void StratForgeProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    for (int i = 0; i < kNumParams; ++i)
        P[i] = raw[(size_t) i]->load();

    stringParams.decay    = P[pDecay];
    stringParams.bright   = P[pBright];
    stringParams.pick     = P[pPick];
    stringParams.pluckPos = P[pPluckPos];
    stringParams.pickup   = P[pPickup];
    stringParams.mute     = juce::jmax (P[pMute], modWheel);
    stringParams.release  = P[pRelease];

    if (synthBuf.getNumSamples() < n)
        synthBuf.setSize (1, n, false, false, true);
    synthBuf.clear (0, 0, n);
    float* mono = synthBuf.getWritePointer (0);

    // ---- sample-accurate MIDI -> string synth
    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, n, meta.samplePosition);
        if (evPos > pos)
        {
            renderVoices (mono + pos, evPos - pos);
            pos = evPos;
        }
        handleMidi (meta.getMessage());
    }
    if (pos < n)
        renderVoices (mono + pos, n - pos);

    // ---- amp, cab and effects in chunks
    for (int start = 0; start < n; start += kChunk)
        processChunk (buffer, start, juce::jmin (kChunk, n - start));
}

void StratForgeProcessor::processChunk (juce::AudioBuffer<float>& buffer, int start, int len)
{
    float* mono = synthBuf.getWritePointer (0) + start;

    // 1) "Tight" high-pass in front of the distortion (keeps low strings from turning to mud)
    tightHP.highpass (sr, P[pTight], 0.707);
    for (int i = 0; i < len; ++i)
        mono[i] = tightHP.process (mono[i]);

    // 2) distortion at 4x oversampling
    {
        float* chans[1] = { mono };
        juce::dsp::AudioBlock<float> blk (chans, 1, (size_t) len);
        auto up = oversampling.processSamplesUp (blk);
        float* u = up.getChannelPointer (0);
        const int upN = (int) up.getNumSamples();

        const int type = juce::jlimit (0, 4, (int) std::lround (P[pDistType]));
        const float g1 = juce::Decibels::decibelsToGain (P[pDrive]);
        const float inc = (g1 - driveGainPrev) / (float) upN;
        float gain = driveGainPrev;

        const float off = P[pBias] * 0.7f;
        const float dcOff = shapeCore (type, off);

        for (int i = 0; i < upN; ++i)
        {
            gain += inc;
            u[i] = shapeCore (type, u[i] * gain + off) - dcOff;
        }
        driveGainPrev = g1;

        oversampling.processSamplesDown (blk);
    }

    // 3) post filters: DC block, tone, EQ, cabinet
    dcBlock.highpass (sr, 25.0, 0.707);
    toneLP.lowpass (sr, P[pTone], 0.707);
    eqBass.lowShelf (sr, 110.0, 0.7, P[pBass]);
    eqMid.peak (sr, P[pMidFreq], 0.8, P[pMid]);
    eqTreble.highShelf (sr, 2800.0, 0.7, P[pTreble]);
    eqPresence.highShelf (sr, 5500.0, 0.7, P[pPresence]);

    const int cab = juce::jlimit (0, 3, (int) std::lround (P[pCab]));
    switch (cab)
    {
        case 1: cabHP.highpass (sr, 90.0, 0.7); cabLow.peak (sr, 130.0, 1.1, 3.0);
                cabMid.peak (sr, 2200.0, 1.2, 5.0); cabLP1.lowpass (sr, 5800.0, 0.7); cabLP2.lowpass (sr, 7500.0, 0.6); break;
        case 2: cabHP.highpass (sr, 80.0, 0.7); cabLow.peak (sr, 110.0, 1.1, 4.0);
                cabMid.peak (sr, 2600.0, 1.0, 4.0); cabLP1.lowpass (sr, 5200.0, 0.7); cabLP2.lowpass (sr, 7000.0, 0.6); break;
        case 3: cabHP.highpass (sr, 70.0, 0.7); cabLow.peak (sr, 100.0, 1.1, 5.0);
                cabMid.peak (sr, 3000.0, 0.9, 3.0); cabLP1.lowpass (sr, 4600.0, 0.8); cabLP2.lowpass (sr, 6500.0, 0.6); break;
        default: break;
    }

    levelSm.setTargetValue (juce::Decibels::decibelsToGain (P[pLevel], -100.0f));

    for (int i = 0; i < len; ++i)
    {
        float x = mono[i];
        x = dcBlock.process (x);
        x = toneLP.process (x);
        x *= levelSm.getNextValue();
        x = eqBass.process (x);
        x = eqMid.process (x);
        x = eqTreble.process (x);
        x = eqPresence.process (x);
        if (cab > 0)
        {
            x = cabHP.process (x);
            x = cabLow.process (x);
            x = cabMid.process (x);
            x = cabLP1.process (x);
            x = cabLP2.process (x);
        }
        mono[i] = x;
    }

    // 4) mono -> stereo
    buffer.copyFrom (0, start, mono, len);
    buffer.copyFrom (1, start, mono, len);
    float* L = buffer.getWritePointer (0) + start;
    float* R = buffer.getWritePointer (1) + start;

    // 5) chorus
    if (P[pChorusMix] > 0.001f)
    {
        chorus.setRate (P[pChorusRate]);
        chorus.setDepth (P[pChorusDepth]);
        chorus.setCentreDelay (8.0f);
        chorus.setFeedback (0.0f);
        chorus.setMix (P[pChorusMix]);

        juce::dsp::AudioBlock<float> full (buffer);
        auto sub = full.getSubBlock ((size_t) start, (size_t) len);
        juce::dsp::ProcessContextReplacing<float> ctx (sub);
        chorus.process (ctx);
    }

    // 6) ping-pong delay
    {
        const int size = (int) dlyL.size();
        const float fb = juce::jlimit (0.0f, 0.9f, P[pDelayFb]);
        const float mix = P[pDelayMix] * 0.8f;
        delayTimeSm.setTargetValue ((float) (P[pDelayTime] * 0.001 * sr));

        for (int i = 0; i < len; ++i)
        {
            const float t = juce::jmax (1.0f, delayTimeSm.getNextValue());
            float rp = (float) dlyW - t;
            if (rp < 0.0f) rp += (float) size;
            const int i0 = juce::jlimit (0, size - 1, (int) rp);
            const float fr = rp - (float) i0;
            const int i1 = (i0 + 1 >= size) ? 0 : i0 + 1;

            const float dl = dlyL[(size_t) i0] + fr * (dlyL[(size_t) i1] - dlyL[(size_t) i0]);
            const float dr = dlyR[(size_t) i0] + fr * (dlyR[(size_t) i1] - dlyR[(size_t) i0]);

            dlyLpL += 0.45f * (dl - dlyLpL);      // each repeat gets a bit darker
            dlyLpR += 0.45f * (dr - dlyLpR);

            const float in = 0.5f * (L[i] + R[i]);
            dlyL[(size_t) dlyW] = in + dlyLpR * fb;
            dlyR[(size_t) dlyW] = dlyLpL * fb;
            if (++dlyW >= size) dlyW = 0;

            L[i] += mix * dl;
            R[i] += mix * dr;
        }
    }

    // 7) reverb
    {
        juce::Reverb::Parameters rp;
        rp.roomSize = P[pReverbSize];
        rp.damping = P[pReverbDamp];
        rp.wetLevel = P[pReverbMix] * 0.3f;
        rp.dryLevel = 0.5f;
        rp.width = 1.0f;
        rp.freezeMode = 0.0f;
        reverb.setParameters (rp);
        reverb.processStereo (L, R, len);
    }

    // 8) master + safety clip
    masterSm.setTargetValue (juce::Decibels::decibelsToGain (P[pVolume], -100.0f));
    for (int i = 0; i < len; ++i)
    {
        const float m = masterSm.getNextValue();
        L[i] = juce::jlimit (-1.0f, 1.0f, L[i] * m);
        R[i] = juce::jlimit (-1.0f, 1.0f, R[i] * m);
    }
}

//==============================================================================
int StratForgeProcessor::getNumPrograms() { return (int) presets().size(); }

const juce::String StratForgeProcessor::getProgramName (int index)
{
    if (index >= 0 && index < getNumPrograms()) return presets()[(size_t) index].name;
    return {};
}

void StratForgeProcessor::applyPreset (int index)
{
    // reset everything (except master volume / bend range) to defaults...
    for (int i = 0; i < kNumParams; ++i)
    {
        if (i == pVolume || i == pBend) continue;
        if (auto* p = apvts.getParameter (kParamIds[i]))
            p->setValueNotifyingHost (p->getDefaultValue());
    }
    // ...then apply the preset's overrides
    for (const auto& kv : presets()[(size_t) index].values)
        if (auto* p = apvts.getParameter (kv.first))
            p->setValueNotifyingHost (p->convertTo0to1 (kv.second));
}

void StratForgeProcessor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    applyPreset (index);
}

//==============================================================================
void StratForgeProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void StratForgeProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* StratForgeProcessor::createEditor()
{
    return new StratForgeEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new StratForgeProcessor();
}
