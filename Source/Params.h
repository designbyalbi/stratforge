#pragma once

// All plugin parameters live here so the DSP and the GUI always agree.
// To add a knob: add an enum entry, an id, and a spec line (same order!).

enum ParamIndex
{
    // String / guitar model
    pDecay = 0, pBright, pPick, pPluckPos, pPickup, pMute, pRelease, pBend,
    // Distortion
    pDrive, pDistType, pBias, pTight, pTone, pLevel,
    // EQ + cabinet
    pBass, pMid, pMidFreq, pTreble, pPresence, pCab,
    // Modulation / time effects
    pChorusMix, pChorusRate, pChorusDepth,
    pDelayTime, pDelayFb, pDelayMix,
    pReverbSize, pReverbDamp, pReverbMix,
    // Output
    pVolume,
    kNumParams
};

inline constexpr const char* kParamIds[kNumParams] =
{
    "decay", "bright", "pick", "pluckPos", "pickup", "mute", "release", "bend",
    "drive", "distType", "bias", "tight", "tone", "level",
    "bass", "mid", "midFreq", "treble", "presence", "cab",
    "chorusMix", "chorusRate", "chorusDepth",
    "delayTime", "delayFb", "delayMix",
    "reverbSize", "reverbDamp", "reverbMix",
    "volume"
};

struct FloatSpec
{
    const char* name;
    float lo, hi, def;
    const char* unit;
    int decimals;
    float skewCentre;   // <= 0 : linear
    float step;         // 0 : continuous
};

// Choice parameters (distType, cab) only use `name`; their items are defined in PluginProcessor.cpp
inline constexpr FloatSpec kSpecs[kNumParams] =
{
    /* pDecay       */ { "Sustain",         0.2f,  15.0f,   5.0f,  " s",  1,   3.0f, 0.0f },
    /* pBright      */ { "Brightness",      0.0f,   1.0f,  0.65f,  "",    2,  -1.0f, 0.0f },
    /* pPick        */ { "Pick Hardness",   0.0f,   1.0f,   0.5f,  "",    2,  -1.0f, 0.0f },
    /* pPluckPos    */ { "Pick Position",  0.05f,  0.5f,  0.18f,  "",    2,  -1.0f, 0.0f },
    /* pPickup      */ { "Pickup Pos",      0.05f, 0.45f,   0.2f,  "",    2,  -1.0f, 0.0f },
    /* pMute        */ { "Palm Mute",       0.0f,   1.0f,   0.0f,  "",    2,  -1.0f, 0.0f },
    /* pRelease     */ { "Release",        0.02f,   2.0f,  0.25f,  " s",  2,   0.3f, 0.0f },
    /* pBend        */ { "Bend Range",      0.0f,  12.0f,   2.0f,  " st", 0,  -1.0f, 1.0f },

    /* pDrive       */ { "Gain",            0.0f,  50.0f,  20.0f,  " dB", 1,  -1.0f, 0.0f },
    /* pDistType    */ { "Dist Type",      0, 0, 0, "", 0, -1.0f, 0.0f },
    /* pBias        */ { "Asymmetry",       0.0f,   1.0f,  0.15f,  "",    2,  -1.0f, 0.0f },
    /* pTight       */ { "Tight",          20.0f, 600.0f, 100.0f,  " Hz", 0, 120.0f, 0.0f },
    /* pTone        */ { "Tone",         1000.0f,12000.0f,6500.0f, " Hz", 0,5000.0f, 0.0f },
    /* pLevel       */ { "Level",         -30.0f,   6.0f,  -8.0f,  " dB", 1,  -1.0f, 0.0f },

    /* pBass        */ { "Bass",          -12.0f,  12.0f,   2.0f,  " dB", 1,  -1.0f, 0.0f },
    /* pMid         */ { "Mid",           -12.0f,  12.0f,   0.0f,  " dB", 1,  -1.0f, 0.0f },
    /* pMidFreq     */ { "Mid Freq",      300.0f,2500.0f, 800.0f,  " Hz", 0, 800.0f, 0.0f },
    /* pTreble      */ { "Treble",        -12.0f,  12.0f,   2.0f,  " dB", 1,  -1.0f, 0.0f },
    /* pPresence    */ { "Presence",      -12.0f,  12.0f,   2.0f,  " dB", 1,  -1.0f, 0.0f },
    /* pCab         */ { "Cabinet",        0, 0, 0, "", 0, -1.0f, 0.0f },

    /* pChorusMix   */ { "Chorus Mix",      0.0f,   1.0f,   0.0f,  "",    2,  -1.0f, 0.0f },
    /* pChorusRate  */ { "Chorus Rate",     0.1f,   5.0f,   0.8f,  " Hz", 2,   1.0f, 0.0f },
    /* pChorusDepth */ { "Chorus Depth",    0.0f,   1.0f,  0.35f,  "",    2,  -1.0f, 0.0f },

    /* pDelayTime   */ { "Delay Time",     20.0f,1000.0f, 380.0f,  " ms", 0, 300.0f, 0.0f },
    /* pDelayFb     */ { "Delay Fdbk",      0.0f,   0.9f,  0.35f,  "",    2,  -1.0f, 0.0f },
    /* pDelayMix    */ { "Delay Mix",       0.0f,   1.0f,   0.0f,  "",    2,  -1.0f, 0.0f },

    /* pReverbSize  */ { "Reverb Size",     0.0f,   1.0f,   0.4f,  "",    2,  -1.0f, 0.0f },
    /* pReverbDamp  */ { "Reverb Damp",     0.0f,   1.0f,   0.5f,  "",    2,  -1.0f, 0.0f },
    /* pReverbMix   */ { "Reverb Mix",      0.0f,   1.0f,  0.12f,  "",    2,  -1.0f, 0.0f },

    /* pVolume      */ { "Master",        -36.0f,   6.0f,   0.0f,  " dB", 1,  -1.0f, 0.0f },
};

inline constexpr bool isChoiceParam (int i) { return i == pDistType || i == pCab; }
