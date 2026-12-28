#pragma once
#include "Voice.h"
#include "Params.h"
#include <set>

class PitProcessor : public juce::AudioProcessor, private juce::AudioProcessorValueTreeState::Listener
{
public:
    PitProcessor();
    ~PitProcessor() override;

    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "PITPUT"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 20; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- used by the window (message thread)
    void loadPatch (int index);
    void resetSound();
    bool patchEdited() const;
    bool isLocked (const juce::String& id) const { return locks.count (id) > 0; }
    void setLocked (const juce::String& id, bool);
    void unlockAll();
    const std::set<juce::String>& lockedIds() const { return locks; }
    float echoSeconds() const;
    void setText (const juce::String&, bool now = false);   // normal text; the spelling follows
    void setSpelling (const juce::String&);                 // the "sounds like" box, typed by hand
    void autoSpelling() { setText (text); }
    void speak();                                           // waits for the reader if it is still busy
    juce::String text, spelling; bool ownSpelling = false, reading = false;
    std::vector<int> wordCounts;                            // spelled words for each typed word ("42" is two), empty when it is one each
    int spellingCount = 0;                                  // goes up whenever the spelling changes

    float value (const char* id) const { return apvts.getRawParameterValue (id)->load(); }

    juce::AudioProcessorValueTreeState apvts;
    int patch = 0, colour = 0, width = 600;
    std::atomic<float> bpm { 120 }, place { 0 };
    std::atomic<int> syllable { -1 };
    std::array<std::atomic<float>, 4096> scope {}, wet {};
    std::atomic<int> scopePos { 0 };

private:
    void parameterChanged (const juce::String&, float) override;
    void applyPatch (int index);
    void saveExtras();
    void useSpelling (const juce::String&);
    // One reader for every copy of the plugin: the vowel model is big and only needed while typing
    struct Reader { Reader(); juce::String read (const juce::String&); std::vector<int> count (const juce::String& text, const juce::String& spelling); juce::CriticalSection lock; Voice voice; juce::ThreadPool pool { 1 }; };
    juce::SharedResourcePointer<Reader> reader;
    int job = 0; bool speakAfter = false;
    Voice voice;
    juce::SpinLock phraseLock; std::string phrase; std::atomic<bool> phraseNew { true }; std::atomic<int> restarts { 0 }; int restartsSeen = 0; bool fromTheTop = false;
    void startOver();
    std::array<bool, 128> held {};
    juce::AudioBuffer<float> mono;
    std::set<juce::String> locks;
    std::atomic<int> presses { 0 }; int seen = 0;
    std::atomic<bool> flush { false };
    JUCE_DECLARE_WEAK_REFERENCEABLE (PitProcessor)
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PitProcessor)
};
