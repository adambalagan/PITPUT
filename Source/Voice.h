#pragma once
#include <memory>
#include <string>
#include <cstddef>

// The PITPUT voice: reads text, speaks it, and adds the filtered echo.
// Each object has its own memory, so use one object from one thread at a time.
class Voice
{
public:
    Voice();
    ~Voice();

    // hebrew = vowel model, english = dictionary. Only read() needs them; pass nothing to an object that only speaks.
    bool start (double sampleRate, const void* hebrew = nullptr, size_t hebrewSize = 0, const void* english = nullptr, size_t englishSize = 0);
    bool ok() const;

    std::string read (const std::string& text);        // normal text to "sounds like" spelling
    void say (const std::string& spelling);            // the phrase that notes play
    std::string syllable (int index);

    void noteOn (int note, int velocity);
    void noteOff (int note);
    void press();                                      // the Speak button
    void stop();
    float place();                                     // position in the phrase, in 10 ms frames
    int now();                                         // syllable being said, -1 when silent
    double filterDb (int type, int slope, double cut, double res, double hz);

    struct Settings
    {
        float pitch, speed, mouth, throat, melody, bits, rate, glide, velo, crank, fitSec;
        int mode; bool whisper, tune, hold, gate, loop;
        float echoSec, fb, mix, cut, res, drive, vol; int ftype, slope;
    };
    void set (const Settings&);

    static constexpr int maxBlock = 1024;
    void run (float* out, float* wet, int n);          // any n; wet is the filtered echo alone, for the graph

private:
    struct Impl; std::unique_ptr<Impl> d;
};
