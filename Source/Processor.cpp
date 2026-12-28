#include "Processor.h"
#include "Editor.h"
#include <BinaryData.h>
using namespace juce;

PitProcessor::PitProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PITPUT", pit::createLayout())
{
    apvts.addParameterListener ("play", this); apvts.addParameterListener ("restart", this);
    colour = savedColour();
    text = String::fromUTF8 ("\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d \xd7\xa2\xd7\x95\xd7\x9c\xd7\x9d, \xd7\x90\xd7\xa0\xd7\x99 \xd7\xa8\xd7\x95\xd7\x91\xd7\x95\xd7\x98 \xd7\xa9\xd7\x9e\xd7\x93\xd7\x91\xd7\xa8 \xd7\xa2\xd7\x91\xd7\xa8\xd7\x99\xd7\xaa");   // hello world, I am a robot that speaks Hebrew
    useSpelling ("shlOm olAm, anI rObot shemedabAr ivrIt");
}
PitProcessor::~PitProcessor() { apvts.removeParameterListener ("play", this); apvts.removeParameterListener ("restart", this); }

bool PitProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == AudioChannelSet::stereo() || l.getMainOutputChannelSet() == AudioChannelSet::mono();
}
void PitProcessor::parameterChanged (const String& id, float v) { if (v > 0.5f) ++(id == "restart" ? restarts : presses); }

float PitProcessor::echoSeconds() const
{
    if (value ("echoSync") > 0.5f)
        return jmin (10.0f, 240.0f / bpm.load() * std::pow (2.0f, value ("div") - 5) * pit::feelMul[(int) value ("feel")]);
    return value ("time") / 1000 * pit::factors[(int) value ("factor")];
}

// ------------------------------------------------------------------ text
PitProcessor::Reader::Reader() { voice.start (44100, BinaryData::hebrew_bin, (size_t) BinaryData::hebrew_binSize, BinaryData::english_bin, (size_t) BinaryData::english_binSize); }
String PitProcessor::Reader::read (const String& s) { const ScopedLock sl (lock); return String::fromUTF8 (voice.read (s.toStdString()).c_str()); }
static StringArray wordsOf (const String& s) { auto w = StringArray::fromTokens (s, " \t\r\n", ""); w.removeEmptyStrings(); return w; }
std::vector<int> PitProcessor::Reader::count (const String& t, const String& spelled)
{
    const auto typed = wordsOf (t); std::vector<int> n;
    if (typed.size() != wordsOf (spelled).size()) for (auto& w : typed) n.push_back (wordsOf (read (w)).size());
    return n;
}

void PitProcessor::useSpelling (const String& s)
{
    spelling = s; ++spellingCount;
    { const SpinLock::ScopedLockType sl (phraseLock); phrase = s.toStdString(); }
    phraseNew = true; saveExtras();
}
void PitProcessor::setSpelling (const String& s) { ++job; reading = false; ownSpelling = true; useSpelling (s); }
void PitProcessor::setText (const String& s, bool now)
{
    text = s; ownSpelling = false; const int id = ++job;
    if (now) { reading = false; const auto result = reader->read (s); wordCounts = reader->count (s, result); useSpelling (result); return; }
    reading = true;      // long texts take up to a second, so the reading happens in the background
    reader->pool.addJob ([weak = WeakReference<PitProcessor> (this), r = &reader.get(), s, id]
    {
        const auto result = r->read (s); const auto counts = r->count (s, result);
        MessageManager::callAsync ([weak, result, counts, id]
        {
            if (weak == nullptr || weak->job != id) return;      // closed, or typed on since
            weak->reading = false; weak->wordCounts = counts; weak->useSpelling (result);
            if (std::exchange (weak->speakAfter, false)) ++weak->presses;
        });
    });
}
void PitProcessor::speak() { if (reading) speakAfter = true; else ++presses; }

void PitProcessor::prepareToPlay (double sr, int block)
{
    mono.setSize (2, jmax (block, 64));
    voice.start (sr); phraseNew = true; held.fill (false); seen = presses; restartsSeen = restarts; fromTheTop = false;
}

// After Restart, the next note begins at the first word. Waiting for the note lets the word being said finish.
void PitProcessor::startOver()
{
    if (! fromTheTop) return;
    if (const SpinLock::ScopedTryLockType tl (phraseLock); tl.isLocked()) { voice.say (phrase); fromTheTop = false; }
}

void PitProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm(); b && *b > 1) bpm = (float) jlimit (20.0, 400.0, *b);

    if (phraseNew)
        if (const SpinLock::ScopedTryLockType tl (phraseLock); tl.isLocked()) { voice.say (phrase); phraseNew = false; }
    if (const int count = restarts; count != restartsSeen) { restartsSeen = count; fromTheTop = true; }

    Voice::Settings s;
    s.pitch = value ("pitch"); s.speed = value ("speed"); s.mouth = value ("mouth"); s.throat = value ("throat"); s.melody = value ("melody"); s.bits = value ("bits"); s.rate = value ("rate");
    s.glide = value ("glide"); s.velo = value ("velo"); s.crank = value ("crank"); s.fitSec = pit::fitBeats[(int) value ("fit")] * 60 / bpm; s.mode = (int) value ("mode");
    s.whisper = value ("whisper") > 0.5f; s.tune = value ("tune") > 0.5f; s.hold = value ("hold") > 0.5f; s.gate = value ("gate") > 0.5f; s.loop = value ("loop") > 0.5f;
    s.echoSec = echoSeconds(); s.fb = value ("fb"); s.mix = value ("mix"); s.cut = value ("cut"); s.res = value ("res"); s.drive = value ("drive"); s.vol = value ("vol");
    s.ftype = (int) value ("ftype"); s.slope = (int) value ("slope");
    voice.set (s);

    if (flush.exchange (false)) voice.stop();
    if (const int count = presses; count != seen) { seen = count; startOver(); voice.press(); }

    if (mono.getNumSamples() < n) mono.setSize (2, n, false, false, true);
    auto* out = mono.getWritePointer (0); auto* wetOut = mono.getWritePointer (1);
    int at = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage(); const int t = jlimit (at, n, meta.samplePosition);
        voice.run (out + at, wetOut + at, t - at); at = t;
        const auto note = (size_t) jlimit (0, 127, m.getNoteNumber());
        if (m.isNoteOn()) { held[note] = true; startOver(); voice.noteOn ((int) note, m.getVelocity()); }
        else if (m.isNoteOff()) { held[note] = false; voice.noteOff ((int) note); }
        else if (m.isAllNotesOff() || m.isAllSoundOff())
        {
            for (size_t i = 0; i < held.size(); ++i) if (std::exchange (held[i], false)) voice.noteOff ((int) i);
            if (m.isAllSoundOff()) voice.stop();
        }
    }
    voice.run (out + at, wetOut + at, n - at);
    midi.clear();

    for (int c = 0; c < buffer.getNumChannels(); ++c) buffer.copyFrom (c, 0, out, n);
    int p = scopePos;
    for (int i = 0; i < n; ++i) { scope[(size_t) p].store (out[i], std::memory_order_relaxed); wet[(size_t) p].store (wetOut[i], std::memory_order_relaxed); p = (p + 1) & 4095; }
    scopePos = p; place = voice.place(); syllable = voice.now();
}

// ------------------------------------------------------------------ patches and locks
static float patchValue (int index, const String& id, const RangedAudioParameter& p)
{
    for (auto& [k, v] : pit::patches()[(size_t) index].v) if (id == k) return p.convertTo0to1 (v);
    return p.getDefaultValue();
}
void PitProcessor::applyPatch (int index)
{
    for (auto* base : getParameters())
        if (auto* p = dynamic_cast<RangedAudioParameter*> (base))
        {
            const auto id = p->getParameterID();
            if (pit::keptByPatches (id) || isLocked (id)) continue;
            const float v = patchValue (index, id, *p);
            if (std::abs (v - p->getValue()) > 1e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (v); p->endChangeGesture(); }
        }
    patch = index; saveExtras();
}
void PitProcessor::loadPatch (int i) { applyPatch (jlimit (0, (int) pit::patches().size() - 1, i)); }
void PitProcessor::resetSound()
{
    for (auto* base : getParameters())
        if (auto* q = dynamic_cast<RangedAudioParameter*> (base))
            if (const auto id = q->getParameterID(); pit::keptByPatches (id) && ! isLocked (id)) { q->beginChangeGesture(); q->setValueNotifyingHost (q->getDefaultValue()); q->endChangeGesture(); }
    applyPatch (0); flush = true;
}
bool PitProcessor::patchEdited() const
{
    for (auto* base : getParameters())
        if (auto* p = dynamic_cast<RangedAudioParameter*> (base))
            if (const auto id = p->getParameterID(); ! pit::keptByPatches (id) && std::abs (patchValue (patch, id, *p) - p->getValue()) > 0.002f) return true;
    return false;
}
void PitProcessor::setLocked (const String& id, bool on) { if (on) locks.insert (id); else locks.erase (id); saveExtras(); }
void PitProcessor::unlockAll() { locks.clear(); saveExtras(); }

// ------------------------------------------------------------------ saving with the project
void PitProcessor::saveExtras()
{
    StringArray l; for (auto& id : locks) l.add (id);
    apvts.state.setProperty ("locks", l.joinIntoString (","), nullptr);
    apvts.state.setProperty ("patch", patch, nullptr);
    apvts.state.setProperty ("text", text, nullptr);
    apvts.state.setProperty ("spelling", spelling, nullptr);
    apvts.state.setProperty ("ownSpelling", ownSpelling, nullptr);
    StringArray n; for (int c : wordCounts) n.add (String (c));
    apvts.state.setProperty ("wordCounts", n.joinIntoString (","), nullptr);
}
void PitProcessor::getStateInformation (MemoryBlock& out)
{
    saveExtras();
    auto st = apvts.copyState(); st.setProperty ("colour", colour, nullptr); st.setProperty ("width", width, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, out);
}
void PitProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    apvts.replaceState (ValueTree::fromXml (*xml));
    patch = jlimit (0, (int) pit::patches().size() - 1, (int) apvts.state.getProperty ("patch", 0));
    colour = apvts.state.getProperty ("colour", 0); width = apvts.state.getProperty ("width", 600);
    locks.clear();
    for (auto& id : StringArray::fromTokens (apvts.state.getProperty ("locks").toString(), ",", "")) if (apvts.getParameter (id) != nullptr) locks.insert (id);
    ++job; reading = false; ownSpelling = apvts.state.getProperty ("ownSpelling", false);
    text = apvts.state.getProperty ("text", text).toString();
    wordCounts.clear(); for (auto& n : StringArray::fromTokens (apvts.state.getProperty ("wordCounts").toString(), ",", "")) if (n.isNotEmpty()) wordCounts.push_back (n.getIntValue());
    useSpelling (apvts.state.getProperty ("spelling", spelling).toString());
    // a saved project must not start talking by itself
    for (auto* id : { "play", "crank", "restart" }) apvts.getParameter (id)->setValueNotifyingHost (0);
}

AudioProcessorEditor* PitProcessor::createEditor() { return new PitEditor (*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PitProcessor(); }
