#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <cmath>
#include <vector>
#include <cstdint>

//==============================================================================
// Small RBJ biquad (double precision, safe at low frequencies)
struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0; }

    inline float process (float xf) noexcept
    {
        const double x = xf;
        const double y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return (float) y;
    }

    void set (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0;
        a1 = A1 / A0; a2 = A2 / A0;
    }

    static double clampF (double sr, double f) { return juce::jlimit (10.0, sr * 0.45, f); }

    void lowpass (double sr, double f, double q) noexcept
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * clampF (sr, f) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 - c) * 0.5, 1 - c, (1 - c) * 0.5, 1 + al, -2 * c, 1 - al);
    }

    void highpass (double sr, double f, double q) noexcept
    {
        const double w = 2.0 * juce::MathConstants<double>::pi * clampF (sr, f) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set ((1 + c) * 0.5, -(1 + c), (1 + c) * 0.5, 1 + al, -2 * c, 1 - al);
    }

    void peak (double sr, double f, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * juce::MathConstants<double>::pi * clampF (sr, f) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }

    void lowShelf (double sr, double f, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * juce::MathConstants<double>::pi * clampF (sr, f) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double t = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) - (A - 1) * c + t),
             2 * A * ((A - 1) - (A + 1) * c),
             A * ((A + 1) - (A - 1) * c - t),
             (A + 1) + (A - 1) * c + t,
             -2 * ((A - 1) + (A + 1) * c),
             (A + 1) + (A - 1) * c - t);
    }

    void highShelf (double sr, double f, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0);
        const double w = 2.0 * juce::MathConstants<double>::pi * clampF (sr, f) / sr;
        const double c = std::cos (w), al = std::sin (w) / (2.0 * q);
        const double t = 2.0 * std::sqrt (A) * al;
        set (A * ((A + 1) + (A - 1) * c + t),
             -2 * A * ((A - 1) + (A + 1) * c),
             A * ((A + 1) + (A - 1) * c - t),
             (A + 1) - (A - 1) * c + t,
             2 * ((A - 1) - (A + 1) * c),
             (A + 1) - (A - 1) * c - t);
    }
};

//==============================================================================
struct StringParams
{
    float decay = 5.0f;       // seconds (T60 of the fundamental)
    float bright = 0.65f;     // 0..1 string damping
    float pick = 0.5f;        // 0..1 pick hardness
    float pluckPos = 0.18f;   // 0..0.5 where the string is picked
    float pickup = 0.2f;      // 0..0.5 where the pickup sits
    float mute = 0.0f;        // 0..1 palm mute
    float release = 0.25f;    // seconds
};

//==============================================================================
// One plucked string: Karplus-Strong loop with allpass tuning, a one-pole
// damping filter, a pick-position comb on the excitation and a pickup comb
// on the output.
class GuitarVoice
{
public:
    int note = -1;
    bool released = false;
    bool sustainHeld = false;
    uint64_t startedAt = 0;

    void prepare (double sampleRate)
    {
        sr = sampleRate;
        size = (int) (sr / 20.0) + 16;
        buf.assign ((size_t) size, 0.0f);
        scratch.assign ((size_t) size, 0.0f);
        active = false;
    }

    bool isActive() const noexcept { return active; }
    void kill() noexcept { active = false; }
    void release() noexcept { released = true; }

    void start (int midiNote, float velocity01, const StringParams& sp, float bendSemis,
                juce::Random& rng, uint64_t stamp)
    {
        note = midiNote;
        vel = juce::jlimit (0.01f, 1.0f, velocity01);
        baseFreq = 440.0 * std::pow (2.0, (midiNote - 69) / 12.0);
        released = false;
        sustainHeld = false;
        startedAt = stamp;

        updateCoeffs (sp, bendSemis);

        // ---- excitation burst (filtered noise, comb-filtered by pick position)
        const int L = N;
        std::fill (buf.begin(), buf.end(), 0.0f);

        const float hard = juce::jlimit (0.0f, 1.0f, sp.pick * 0.6f + vel * 0.4f);
        const float c = 0.85f * (1.0f - hard);
        float prev = 0.0f;
        for (int i = 0; i < L; ++i)
        {
            const float n = rng.nextFloat() * 2.0f - 1.0f;
            prev = (1.0f - c) * n + c * prev;
            scratch[(size_t) i] = prev;
        }

        const int pp = juce::jlimit (1, L - 1, (int) (sp.pluckPos * (float) L));
        float mean = 0.0f;
        for (int i = 0; i < L; ++i)
        {
            const float e = scratch[(size_t) i] - scratch[(size_t) ((i + L - pp) % L)];
            buf[(size_t) i] = e;
            mean += e;
        }
        mean /= (float) L;

        float peak = 1.0e-6f;
        for (int i = 0; i < L; ++i)
        {
            buf[(size_t) i] -= mean;
            peak = juce::jmax (peak, std::abs (buf[(size_t) i]));
        }

        const float amp = (0.1f + 0.9f * vel) / peak;
        for (int i = 0; i < L; ++i)
            buf[(size_t) i] *= amp;

        writePos = L % size;
        apX = apY = lpState = 0.0f;
        level = 1.0f;
        active = true;
    }

    // Recomputes tuning / decay / damping. Cheap; called every audio segment.
    void updateCoeffs (const StringParams& sp, float bendSemis) noexcept
    {
        double f = baseFreq * std::pow (2.0, (double) bendSemis / 12.0);
        f = juce::jlimit (20.0, sr / 6.0, f);
        const double period = sr / f;

        const double mute = sp.mute;
        const double aD = juce::jlimit (0.0, 0.85, 0.04 + (1.0 - (double) sp.bright) * 0.55 + mute * 0.25);

        double t60 = (double) sp.decay * (1.0 - 0.93 * mute);
        if (released)
            t60 = juce::jmin (t60, (double) sp.release);
        t60 = juce::jmax (t60, 0.01);

        // compensate the damping filter's loss at the fundamental so "Sustain" is honest
        const double w0 = 2.0 * juce::MathConstants<double>::pi * f / sr;
        const double H = (1.0 - aD) / std::sqrt (juce::jmax (1.0e-9, 1.0 - 2.0 * aD * std::cos (w0) + aD * aD));
        double gain = std::pow (0.001, 1.0 / (t60 * f)) / H;
        gain = juce::jlimit (0.0, 0.99995, gain);

        const double D = juce::jmax (4.0, period - aD / (1.0 - aD));
        N = (int) std::floor (D - 0.5);
        const double d = D - (double) N;           // 0.5 .. 1.5
        C = (float) ((1.0 - d) / (1.0 + d));
        a = (float) aD;
        g = (float) gain;
        pickK = juce::jlimit (1, N - 1, (int) (sp.pickup * (float) N + 0.5f));
    }

    inline float tick() noexcept
    {
        int idx = writePos - N;
        if (idx < 0) idx += size;
        const float x = buf[(size_t) idx];

        int k2 = idx + pickK;
        if (k2 >= size) k2 -= size;
        const float out = x - buf[(size_t) k2];      // pickup comb

        const float y = C * x + apX - C * apY;       // allpass fractional delay
        apX = x;
        apY = y;

        lpState = (1.0f - a) * y + a * lpState;      // string damping
        buf[(size_t) writePos] = lpState * g;
        if (++writePos >= size) writePos = 0;

        level = juce::jmax (std::abs (out), level * 0.9998f);
        if (level < 1.0e-5f)
            active = false;

        return out * 0.3f;
    }

private:
    double sr = 44100.0;
    double baseFreq = 440.0;
    int size = 0, N = 100, pickK = 10, writePos = 0;
    float C = 0, a = 0.3f, g = 0.99f;
    float apX = 0, apY = 0, lpState = 0, level = 0, vel = 1.0f;
    bool active = false;
    std::vector<float> buf, scratch;
};
