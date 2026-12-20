#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
#include <array>
#include "Params.h"
#include "GuitarVoice.h"

class StratForgeProcessor : public juce::AudioProcessor
{
public:
    StratForgeProcessor();
    ~StratForgeProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "StratForge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 5.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void applyPreset (int index);

    // MIDI / voices
    void handleMidi (const juce::MidiMessage&);
    void noteOn (int note, float velocity);
    void noteOff (int note);
    void allNotesOff();
    void renderVoices (float* dest, int numSamples);

    // FX
    void processChunk (juce::AudioBuffer<float>& buffer, int start, int len);

    static constexpr int kChunk = 512;
    static constexpr int kNumVoices = 8;

    std::array<std::atomic<float>*, kNumParams> raw {};
    float P[kNumParams] {};            // snapshot of parameter values for this block

    double sr = 44100.0;
    int currentProgram = 0;

    // synth
    std::array<GuitarVoice, kNumVoices> voices;
    juce::Random rng { 12345 };
    StringParams stringParams;
    uint64_t voiceCounter = 0;
    float bendNorm = 0.0f, modWheel = 0.0f;
    bool sustainDown = false;
    juce::AudioBuffer<float> synthBuf;

    // distortion
    juce::dsp::Oversampling<float> oversampling { 1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    Biquad tightHP, dcBlock, toneLP;
    Biquad eqBass, eqMid, eqTreble, eqPresence;
    Biquad cabHP, cabLow, cabMid, cabLP1, cabLP2;
    float driveGainPrev = 1.0f;
    juce::SmoothedValue<float> levelSm, masterSm, delayTimeSm;

    // effects
    juce::dsp::Chorus<float> chorus;
    juce::Reverb reverb;
    std::vector<float> dlyL, dlyR;
    int dlyW = 0;
    float dlyLpL = 0.0f, dlyLpR = 0.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (StratForgeProcessor)
};
