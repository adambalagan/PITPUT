#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <vector>

// Every parameter and all 18 patches live here. To add a patch, copy a line in patches().
namespace pit
{
using APVTS = juce::AudioProcessorValueTreeState;

inline const juce::StringArray divNames  { "1/32", "1/16", "1/8", "1/4", "1/2", "1/1" };
inline const float factors[]  = { 0.25f, 0.5f, 0.75f, 1.0f, 1.5f, 2.0f };
inline const float feelMul[]  = { 1.0f, 1.5f, 2.0f / 3.0f };
inline const float fitBeats[] = { 0, 2, 4, 8, 16 };

inline juce::String hzText (float v)
{
    return v < 10 ? juce::String (v, 1) + " Hz" : v < 1000 ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000, 1) + " kHz";
}
inline juce::String pcText (float v) { return juce::String (juce::roundToInt (v)) + "%"; }
inline juce::String msText (float v) { return juce::String (juce::roundToInt (v)) + " ms"; }
inline juce::String dbText (float v) { return juce::String (v, 1) + " dB"; }

inline APVTS::ParameterLayout createLayout()
{
    APVTS::ParameterLayout l;
    using namespace juce;
    auto num = [&l] (const char* id, const char* name, float lo, float hi, float def, bool log, String (*text) (float))
    {
        auto range = log ? NormalisableRange<float> (lo, hi,
                               [] (float a, float b, float n) { return a * std::pow (b / a, n); },
                               [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); })
                         : NormalisableRange<float> (lo, hi);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def,
                   AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })));
    };
    auto pick = [&l] (const char* id, const char* name, StringArray s, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, s, def)); };
    auto flag = [&l] (const char* id, const char* name, bool on) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, on)); };

    flag ("play", "Speak", false);
    num ("crank", "Scratch", -3, 3, 0, false, [] (float v) { return String (v, 2) + "x"; });
    num ("pitch", "Pitch", 30, 600, 118, true, hzText);
    num ("speed", "Speed", 0.2f, 4, 1, true, [] (float v) { return String (v, 2) + "x"; });
    num ("mouth", "Mouth", 50, 200, 100, true, pcText);
    num ("throat", "Throat", 50, 200, 100, true, pcText);
    num ("melody", "Melody", 0, 250, 100, false, pcText);
    num ("bits", "Bits", 1, 12, 5, false, [] (float v) { return String (v, 1) + " bit"; });
    num ("rate", "Sample rate", 3000, 44100, 22050, true, hzText);
    num ("glide", "Glide", 0, 600, 30, false, msText);
    num ("velo", "Velocity", 0, 100, 60, false, pcText);
    pick ("mode", "What each note says", { "All text", "Next word", "Next syllable" }, 0);
    flag ("restart", "Restart text", false);
    pick ("fit", "Fit to", { "Off", "1/2 bar", "1 bar", "2 bars", "4 bars" }, 0);
    flag ("whisper", "Whisper", false);
    flag ("tune", "In tune", false);
    flag ("hold", "Hold vowels", false);
    flag ("gate", "Cut on release", true);
    flag ("loop", "Loop", false);
    pick ("echoSync", "Echo timing", { "Free", "Sync" }, 0);
    num ("time", "Echo time (free)", 30, 1500, 375, true, msText);
    pick ("factor", "Echo factor", { "1/4", "1/2", "3/4", "1", "3/2", "2" }, 3);
    pick ("div", "Echo time (sync)", divNames, 2);
    pick ("feel", "Echo feel", { "Straight", "Dotted", "Triplet" }, 0);
    num ("fb", "Echo feedback", 0, 110, 60, false, pcText);
    num ("mix", "Echo mix", 0, 100, 20, false, pcText);
    pick ("ftype", "Filter type", { "Low", "Band", "High" }, 0);
    pick ("slope", "Filter slope", { "6 dB", "12 dB", "18 dB", "24 dB" }, 1);
    num ("cut", "Filter cutoff", 120, 12000, 2200, true, hzText);
    num ("res", "Filter resonance", 0, 100, 20, false, pcText);
    num ("drive", "Filter drive", 0, 30, 0, false, dbText);
    num ("vol", "Volume", 0, 100, 80, false, pcText);
    return l;
}

// A patch never touches these: how you play it, and the levels you set for your mix.
inline bool keptByPatches (const juce::String& id)
{
    static const juce::StringArray kept { "play", "crank", "restart", "mode", "fit", "hold", "gate", "loop", "tune", "vol", "mix", "velo" };
    return kept.contains (id);
}

struct Patch { const char* name; std::vector<std::pair<const char*, float>> v; };

inline const std::vector<Patch>& patches()
{
    static const std::vector<Patch> p {
        { "Sam",          {} },
        { "Elf",          { { "mouth", 125 }, { "throat", 86 } } },
        { "Little robot", { { "speed", 0.78f }, { "pitch", 126 }, { "mouth", 148 }, { "throat", 148 } } },
        { "Stuffy guy",   { { "speed", 0.88f }, { "pitch", 105 }, { "mouth", 82 }, { "throat", 86 } } },
        { "Old lady",     { { "speed", 0.88f }, { "pitch", 236 }, { "mouth", 113 }, { "throat", 113 } } },
        { "Alien",        { { "speed", 0.72f }, { "mouth", 156 }, { "throat", 117 } } },
        { "Monotone",     { { "melody", 0 }, { "pitch", 98 }, { "bits", 4 } } },
        { "Giant",        { { "speed", 0.6f }, { "pitch", 48 }, { "mouth", 74 }, { "throat", 72 }, { "time", 500 }, { "cut", 900 } } },
        { "Helium",       { { "speed", 1.35f }, { "pitch", 330 }, { "mouth", 140 }, { "throat", 138 }, { "melody", 130 } } },
        { "Newsflash",    { { "speed", 1.6f }, { "pitch", 140 }, { "melody", 160 }, { "bits", 7 } } },
        { "Whisper",      { { "whisper", 1 }, { "speed", 0.85f }, { "bits", 8 }, { "time", 430 }, { "fb", 70 }, { "cut", 3200 } } },
        { "Drunk",        { { "speed", 0.55f }, { "pitch", 92 }, { "melody", 250 }, { "glide", 400 }, { "mouth", 88 } } },
        { "Broken toy",   { { "speed", 1.15f }, { "pitch", 210 }, { "bits", 2 }, { "rate", 6500 }, { "mouth", 120 } } },
        { "Selecta",      { { "pitch", 88 }, { "melody", 60 }, { "speed", 0.9f }, { "echoSync", 1 }, { "div", 2 }, { "feel", 1 }, { "fb", 78 }, { "cut", 1500 }, { "slope", 2 }, { "drive", 10 } } },
        { "Tin can",      { { "mouth", 175 }, { "throat", 135 }, { "rate", 9000 }, { "bits", 4 }, { "pitch", 130 }, { "ftype", 1 }, { "cut", 1800 }, { "res", 35 } } },
        { "Machine",      { { "pitch", 55 }, { "melody", 0 }, { "speed", 0.8f }, { "bits", 3 }, { "rate", 14000 }, { "drive", 14 } } },
        { "Baby",         { { "pitch", 390 }, { "mouth", 150 }, { "throat", 150 }, { "speed", 0.75f }, { "melody", 200 } } },
        { "Modem",        { { "pitch", 480 }, { "melody", 0 }, { "speed", 2.6f }, { "bits", 1 }, { "rate", 11000 }, { "ftype", 2 }, { "cut", 1400 }, { "time", 160 } } },
    };
    return p;
}
} // namespace pit
