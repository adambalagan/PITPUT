// Renders sounds, checks them, saves pictures of the window and loads the finished VST3.
#include "../Source/Editor.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <iostream>
using namespace juce;
static int fails = 0;
static void check (bool ok, const String& what) { std::cout << (ok ? "ok    " : "FAIL  ") << what << std::endl; if (! ok) ++fails; }

struct Head : AudioPlayHead { double b = 120; Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (b); return i; } };

struct Rig
{
    PitProcessor p; double sr; int bs; Head head;
    Rig (double r = 44100, int b = 512) : sr (r), bs (b) { p.setPlayHead (&head); p.enableAllBuses(); p.setRateAndBufferSizeDetails (sr, bs); p.prepareToPlay (sr, bs); }
    void set (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
    float get (const char* id) { return p.value (id); }
    std::vector<float> run (double sec, std::vector<std::pair<double, MidiMessage>> ev = {})
    {
        std::vector<float> out; const int total = (int) (sec * sr);
        for (int at = 0; at < total; at += bs)
        {
            const int n = jmin (bs, total - at); AudioBuffer<float> b (2, n); MidiBuffer m;
            for (auto& [t, msg] : ev) { const int s = (int) (t * sr); if (s >= at && s < at + n) m.addEvent (msg, s - at); }
            p.processBlock (b, m); out.insert (out.end(), b.getReadPointer (0), b.getReadPointer (0) + n);
        }
        return out;
    }
};
static float peak (const std::vector<float>& v, size_t a = 0, size_t b = SIZE_MAX) { float m = 0; for (size_t i = a; i < jmin (b, v.size()); ++i) { if (! std::isfinite (v[i])) return 999; m = jmax (m, std::abs (v[i])); } return m; }
static auto on (int n, int v) { return MidiMessage::noteOn (1, n, (uint8) v); }
static auto off (int n) { return MidiMessage::noteOff (1, n); }
static void wav (const File& f, const std::vector<float>& v, double sr) { f.deleteFile(); AudioBuffer<float> b (1, (int) v.size()); b.copyFrom (0, 0, v.data(), (int) v.size()); WavAudioFormat w; std::unique_ptr<AudioFormatWriter> o (w.createWriterFor (new FileOutputStream (f), sr, 1, 24, {}, 0)); o->writeFromAudioSampleBuffer (b, 0, b.getNumSamples()); }
static void shot (PitEditor& e, const File& f) { f.deleteFile(); PNGImageFormat png; FileOutputStream o (f); png.writeImageToStream (e.createComponentSnapshot (e.getLocalBounds()), o); }

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; const File dir = File::getCurrentWorkingDirectory();
    const String hello = String::fromUTF8 ("\xd7\xa9\xd7\x9c\xd7\x95\xd7\x9d");
    {   // reading
        Rig r; const auto same = r.p.spelling; r.p.setText (r.p.text, true); check (r.p.spelling == same, "Hebrew sentence reads as " + r.p.spelling);
        r.p.setText ("hello world " + hello, true); check (r.p.spelling.startsWith ("huhlOh wUrrld sh") && ! r.p.ownSpelling, "English and Hebrew mixed: " + r.p.spelling);
    }
    auto length = [] (Rig& r, double limit = 12) { double s = 0, last = 0; while (s < limit) { r.run (0.02); s += 0.02; if (r.p.syllable >= 0) last = s; else if (s > last + 0.5) break; } return last; };
    {   Rig r; r.run (0.05); r.p.speak(); auto a = r.run (0.5); const double s = length (r) + 0.5; check (peak (a) > .05f && s > 2 && s < 4, "Speak says the sentence once, " + String (s, 2) + " s");
        r.p.speak(); r.run (0.3); const bool was = r.p.syllable >= 0; r.p.speak(); r.run (0.1); std::cout << "      second press while talking leaves syllable " << r.p.syllable << std::endl; check (was, "Speak works again"); }
    {   Rig r; auto* q = r.p.apvts.getParameter ("play"); q->setValueNotifyingHost (1); auto a = r.run (0.3); q->setValueNotifyingHost (0); check (peak (a) > .05f, "Speak can be automated"); }
    {   double s[3]; for (int m = 0; m < 3; ++m) { Rig r; r.p.setSpelling ("yaldA olAm"); r.set ("mode", (float) m); r.run (0.1, { { 0.0, on (60, 100) } }); s[m] = length (r) + .1; } check (s[0] > s[1] && s[1] > s[2] && s[2] > 0, "all text " + String (s[0], 2) + " s, one word " + String (s[1], 2) + " s, one syllable " + String (s[2], 2) + " s"); }
    {   Rig r; r.set ("gate", 0); r.set ("mode", 1); std::set<int> seen; for (int i = 0; i < 4; ++i) { r.run (0.1, { { 0.0, on (60, 100) }, { 0.05, off (60) } }); seen.insert (r.p.syllable); length (r); } check (seen.size() == 4, "each note moves to the next word"); }
    for (int mode = 1; mode < 3; ++mode)
    {
        Rig r; r.set ("mode", (float) mode); r.p.setSpelling ("shalOm olAm yaldA tovA"); std::vector<int> seen;
        auto hit = [&] { r.run (0.04, { { 0.0, on (60, 100) } }); seen.push_back (r.p.syllable); r.run (0.05, { { 0.0, off (60) } }); };
        hit(); hit(); hit(); r.set ("restart", 1); hit(); hit(); r.set ("restart", 0); hit();      // left on, it restarts only once
        r.run (0.04, { { 0.0, on (60, 100) } }); const int before = r.p.syllable; r.set ("restart", 1); r.run (0.01); const bool goesOn = r.p.syllable == before && before > 0; r.run (0.05, { { 0.0, off (60) } }); hit();
        const auto want = mode == 1 ? std::vector<int> { 0, 2, 4, 0, 2, 4, 0 } : std::vector<int> { 0, 1, 2, 0, 1, 2, 0 };
        String got; for (int s : seen) got << s << " "; check (seen == want && goesOn, String (mode == 1 ? "word" : "syllable") + " mode, Restart goes back to the first one without cutting the sound: " + got);
    }
    {   float e[2]; for (int k = 0; k < 2; ++k) { Rig r; r.set ("mode", 1); r.set ("mix", 100); r.set ("fb", 90); r.set ("time", 100); r.run (0.4, { { 0.0, on (60, 120) }, { 0.3, off (60) } }); r.set ("restart", (float) k); r.run (0.002, { { 0.0, on (60, 1) } }); float s = 0; for (int i = 0; i < 2048; ++i) s += std::abs (r.p.wet[(size_t) ((r.p.scopePos - 1 - i) & 4095)]); e[k] = s; } check (e[0] > 1 && std::abs (e[1] / e[0] - 1) < .1f, "Restart leaves the echo ringing, " + String (e[1] / e[0], 2)); }
    {   Rig r; check (r.get ("gate") > .5f, "Cut on release is on by default"); r.run (0.3, { { 0.0, on (60, 100) } }); r.run (0.1, { { 0.0, off (60) } }); check (r.p.syllable < 0, "Cut on release stops the voice"); }
    {   Rig r; r.set ("mode", 2); r.set ("hold", 1); r.run (3, { { 0.0, on (60, 100) } }); const bool a = r.p.syllable >= 0; r.run (0.1, { { 0.0, off (60) } }); check (a && length (r) < 1, "Hold vowels sings until the note ends"); }
    {   Rig r; r.head.b = 120; r.set ("fit", 3); r.run (0.1, { { 0.0, on (60, 100) } }); const double s = length (r) + .1; check (std::abs (s - 4) < .2, "Fit to 2 bars at 120 BPM takes " + String (s, 2) + " s"); }
    {   Rig r; r.set ("loop", 1); r.run (7, { { 0.0, on (60, 100) } }); const bool a = r.p.syllable >= 0; r.run (0.1, { { 0.0, off (60) } }); const double s = length (r, 9); check (a && s < 5, "Loop repeats while held and ends " + String (s, 2) + " s after release"); }
    {   Rig r; r.run (1, { { 0.0, on (60, 100) } }); const float a = r.p.place; r.set ("crank", -1); auto o = r.run (0.5); const float b = r.p.place; r.set ("crank", 0); check (b < a && peak (o) > .02f, "scratching back moves from frame " + String (a, 0) + " to " + String (b, 0)); }
    // echo timing
    {   Rig r; r.head.b = 120; r.set ("echoSync", 1); r.set ("div", 2); r.set ("feel", 1); r.run (0.05); const float a = r.p.echoSeconds(); r.set ("echoSync", 0); r.set ("time", 400); check (std::abs (a - .375f) < 1e-4 && std::abs (r.p.echoSeconds() - .4f) < 1e-3, "sync 1/8 dotted at 120 BPM is " + String (a * 1000) + " ms, free is " + String (r.p.echoSeconds() * 1000)); }
    {   Rig r; r.set ("echoSync", 1); r.set ("fb", 0); r.set ("mix", 100); r.set ("gate", 1); r.p.setSpelling ("A"); r.run (1); auto a = r.run (1, { { 0.1, on (60, 100) }, { 0.13, off (60) } }); size_t i = (size_t) (0.22 * 44100); while (i < a.size() && std::abs (a[i]) < .02f) ++i; check (std::abs ((double) i / 44100 - 0.35) < 0.03, "echo of a hit at 100 ms lands at " + String ((double) i / 44.1, 0) + " ms (1/8 at 120)"); }
    // stability
    for (double sr : { 44100., 48000., 96000., 192000. }) for (int bs : { 1, 37, 512, 2048 })
    {
        if (bs == 1 && sr > 50000) continue;
        float worst = 0; Rig r (sr, bs); r.set ("vol", 100); r.set ("mix", 100); r.set ("fb", 110); r.set ("res", 100); r.set ("drive", 30); r.set ("time", 60);
        for (int t = 0; t < 3; ++t) for (int s = 0; s < 4; ++s) { r.set ("ftype", (float) t); r.set ("slope", (float) s); worst = jmax (worst, peak (r.run (0.25, { { 0.0, on (48 + 7 * s, 127) }, { 0.2, off (48 + 7 * s) } }))); }
        check (worst < 1.0f, "runaway stays under 0 dB at " + String (sr) + " / " + String (bs) + ": " + String (worst, 3));
    }
    {   float worst = 0; for (int t = 0; t < 3; ++t) for (int s = 0; s < 4; ++s) { Rig r; r.set ("ftype", (float) t); r.set ("slope", (float) s); r.set ("res", 100); r.set ("drive", 30); r.set ("fb", 60); r.set ("time", 200); r.run (1, { { 0.0, on (60, 100) }, { 0.5, off (60) } }); r.run (5); worst = jmax (worst, peak (r.run (.2))); } check (worst < 1e-3f, "echo at 60% dies out in every filter mode, left over " + String (worst, 6)); }
    { String s; bool ok = true; for (int i = 0; i < 18; ++i) { Rig r; r.p.loadPatch (i); const float q = peak (r.run (1.5, { { 0.0, on (60, 100) } })); ok &= q > .05f && q < 1; s << pit::patches()[(size_t) i].name << " " << String (q, 2) << ", "; } check (ok, "patch peaks: " + s); }
    // locks and saving
    {
        Rig r; r.p.loadPatch (0); r.set ("pitch", 77); r.p.setLocked ("pitch", true); r.p.setLocked ("slope", true); r.p.loadPatch (13);
        check (std::abs (r.get ("pitch") - 77) < 1 && r.get ("slope") == 1 && std::abs (r.get ("fb") - 78) < .1f, "locked pitch survives a patch change, unlocked feedback follows");
        r.p.resetSound(); check (std::abs (r.get ("pitch") - 77) < 1, "locked pitch survives Reset");
        r.p.setText (hello, true); r.p.setSpelling ("shalOm");
        MemoryBlock b; r.p.getStateInformation (b); Rig q; q.p.setStateInformation (b.getData(), (int) b.getSize());
        check (q.p.isLocked ("pitch") && q.p.isLocked ("slope") && std::abs (q.get ("pitch") - 77) < 1, "locks and values are saved with the project");
        check (q.p.text == hello && q.p.spelling == "shalOm" && q.p.ownSpelling, "Hebrew text and your own spelling are saved with the project");
        q.p.unlockAll(); q.p.loadPatch (4); check (std::abs (q.get ("pitch") - 236) < 1, "after Unlock all, patches change it again");
    }
    // window
    {
        auto wait = [] (int ms) { MessageManager::getInstance()->runDispatchLoopUntil (ms); };
        {   // highlight
            Rig r; r.p.colour = 0; r.p.setText (hello + " 42 " + hello + " world", true); PitEditor e (r.p); e.setSize (600, 676); wait (100); std::cout << "      " << r.p.spelling << std::endl;
            Field *text = nullptr, *says = nullptr; for (auto* pg : e.main.getChildren()) for (auto* k : pg->getChildren()) if (auto* f = dynamic_cast<Field*> (k)) (text == nullptr ? text : says) = f;
            for (int mode = 0; mode < 3; ++mode)
            {
                r.p.colour = mode == 2 ? 3 : 0; e.main.setColour (r.p.colour); r.set ("mode", (float) mode); r.set ("restart", 1); r.set ("restart", 0); String s; int last = -2;
                for (int i = 0; i < 150; ++i) { MidiBuffer none; r.run (0.03, i % 5 == 0 && (mode > 0 || i == 0) ? std::vector<std::pair<double, MidiMessage>> { { 0.0, on (60, 100) } } : std::vector<std::pair<double, MidiMessage>> {}); wait (20);
                    if (r.p.syllable != last) { last = r.p.syllable; if (last >= 0) s << text->getText().substring (text->marked.getStart(), text->marked.getEnd()) << "=" << says->getText().substring (says->marked.getStart(), says->marked.getEnd()) << " "; if (last == (mode == 1 ? 4 : 3)) shot (e, dir.getChildFile ("mark" + String (mode) + ".png")); } if (mode > 0 && i > 45) break; }
                std::cout << "      mode " << mode << ": " << s << std::endl;
                check (s.contains (hello + (mode == 2 ? "=sha " : "=shalOm ")) && s.contains ("42=") && s.contains ("world=wUrrld"), "highlight follows in mode " + String (mode));
                r.run (0.1, { { 0.0, off (60) } }); r.run (3); wait (60); check (text->marked.isEmpty() && says->marked.isEmpty(), "highlight goes away in silence");
            }
        }
        Rig r; r.p.colour = 0; r.p.loadPatch (13); r.run (1.2, { { 0.0, on (60, 100) } });
        for (int c = 0; c < 5; ++c) { r.p.colour = c % 4; PitEditor e (r.p); e.setSize (600, 676); e.main.showTab (c); wait (150);
            if (c == 3) { r.p.setLocked ("cut", true); r.p.setLocked ("slope", true); r.p.setLocked ("drive", true); }
            if (c == 0) { r.p.setLocked ("pitch", true); r.p.setLocked ("mode", true); r.p.setLocked ("hold", true); }
            e.main.refresh(); shot (e, dir.getChildFile ("win" + String (c) + ".png")); }
        r.p.unlockAll(); r.p.colour = 0; PitEditor e (r.p); e.setSize (600, 676); wait (100);
        auto field = [&] (Point<int> at) { auto* c = e.main.getComponentAt (at); while (c != nullptr && dynamic_cast<TextEditor*> (c) == nullptr) c = c->getParentComponent(); return dynamic_cast<TextEditor*> (c); };
        auto *text = field ({ 300, 430 }), *says = field ({ 200, 520 }); check (text != nullptr && says != nullptr && text != says, "both text boxes are there");
        if (text && says)
        {
            text->setText (hello, true); for (int i = 0; i < 100 && (r.p.text != hello || r.p.reading); ++i) wait (20); wait (60);
            check (r.p.text == hello && says->getText() == r.p.spelling && r.p.spelling.startsWithIgnoreCase ("sh"), "typing Hebrew fills Sounds like with " + says->getText());
            check (text->getText() == hello, "the typed text stays as typed");
            says->setText ("shAlom", true); wait (600); check (r.p.spelling == "shAlom" && r.p.ownSpelling && r.p.text == hello, "typing in Sounds like changes the spelling only");
            r.run (0.02); r.p.setText (hello + " " + hello); r.p.speak(); for (int i = 0; i < 100 && r.p.reading; ++i) wait (20); auto a = r.run (0.4); check (peak (a) > .05f, "Speak pressed while still reading speaks when ready");
        }
        {   auto* b = e.main.getComponentAt (Point<int> (490, 620)); auto* tr = dynamic_cast<Trigger*> (b); check (tr != nullptr, "Restart button is there");
            if (tr) { MouseEvent ev (Desktop::getInstance().getMainMouseSource(), { 10, 10 }, ModifierKeys (ModifierKeys::leftButtonModifier), 1, 0, 0, 0, 0, b, b, Time(), { 10, 10 }, Time(), 1, false); b->mouseDown (ev); const bool d = r.get ("restart") > .5f; b->mouseUp (ev); check (d && r.get ("restart") < .5f, "Restart is on while pressed"); } }
        // a real Ctrl-click on the Mouth knob
        e.main.showTab (1); auto* k = e.main.getComponentAt (Point<int> (65, 430)); auto* c = dynamic_cast<Control*> (k);
        auto click = [&] (int mods) { MouseEvent ev (Desktop::getInstance().getMainMouseSource(), { 40, 30 }, ModifierKeys (mods), 1, 0, 0, 0, 0, k, k, Time(), { 40, 30 }, Time(), 1, false); k->mouseDown (ev); k->mouseUp (ev); };
        const int cmd = ModifierKeys::commandModifier | ModifierKeys::leftButtonModifier;
        click (cmd); const bool a = c != nullptr && r.p.isLocked ("mouth"); click (cmd); check (a && ! r.p.isLocked ("mouth"), "Ctrl-click locks and unlocks Mouth");
        auto wheel = [&] (Point<int> at, float d, int mods) { auto* w = e.main.getComponentAt (at); MouseEvent ev (Desktop::getInstance().getMainMouseSource(), { 20, 20 }, ModifierKeys (mods), 1, 0, 0, 0, 0, w, w, Time(), { 20, 20 }, Time(), 1, false); MouseWheelDetails x {}; x.deltaY = d; w->mouseWheelMove (ev, x); };
        const float f0 = r.get ("mouth"), w0 = r.get ("mode"); wheel ({ 65, 430 }, 0.2f, 0); e.main.showTab (0); wheel ({ 60, 575 }, 0.2f, 0); check (r.get ("mouth") > f0 && r.get ("mode") == w0 + 1, "scroll moves a knob and a button row");
        e.main.showTab (3); const float c0 = r.get ("cut"), q0 = r.get ("res"); wheel ({ 300, 450 }, -0.2f, 0); wheel ({ 300, 450 }, 0.2f, ModifierKeys::shiftModifier); check (r.get ("cut") < c0 && r.get ("res") > q0, "scroll on the graph moves cutoff, Shift + scroll moves resonance");
    }
    if (argc > 1)
    {
        AudioPluginFormatManager fm; fm.addFormat (new VST3PluginFormat()); OwnedArray<PluginDescription> d; fm.getFormat (0)->findAllTypesForFile (d, argv[1]); String err;
        auto plug = d.isEmpty() ? nullptr : fm.createPluginInstance (*d[0], 48000, 256, err); check (plug != nullptr, "built VST3 loads in a host " + err);
        if (plug) { check (d[0]->isInstrument && plug->acceptsMidi(), "host sees an instrument with MIDI, " + String (plug->getParameters().size()) + " parameters"); plug->prepareToPlay (48000, 256); float q = 0; for (int i = 0; i < 100; ++i) { AudioBuffer<float> b (2, 256); b.clear(); MidiBuffer m; if (i == 0) m.addEvent (on (60, 100), 0); plug->processBlock (b, m); q = jmax (q, b.getMagnitude (0, 256)); } check (q > .05f, "host hears it, peak " + String (q, 2)); }
    }
    std::cout << (fails ? String (fails) + " FAILED" : String ("ALL PASSED")) << std::endl; return fails;
}
