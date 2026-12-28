#pragma once
#include "Processor.h"
#include <juce_dsp/juce_dsp.h>

struct Theme { const char* name; juce::Colour face, lt, hi, lo, dk, tx, t1, t2, tt, desk, fd, ft, scr, grid, ec, ef, ed, onBg, onTx; };
extern const Theme themes[4];

// Classic raised and sunken edges
void bevel (juce::Graphics&, juce::Rectangle<int>, const Theme&, bool sunken);
void padlock (juce::Graphics&, int x, int y, const Theme&);
int savedColour();   // the color picked last, for new copies
juce::Font uiFont (float size = 14, bool bold = false);

class Look : public juce::LookAndFeel_V4
{
public:
    const Theme* t = &themes[0];
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool, bool, bool, bool, bool, const juce::String&, const juce::String&, const juce::Drawable*, const juce::Colour*) override;
    void getIdealPopupMenuItemSize (const juce::String&, bool, int, int&, int&) override;
    juce::Font getPopupMenuFont() override { return uiFont(); }
    int getPopupMenuBorderSize() override { return 4; }
};

class Main;

// Base for anything tied to a parameter: Ctrl-click (Cmd-click on Mac) locks it
class Control : public juce::Component
{
public:
    Control (Main&, const char* id);
    void mouseDown (const juce::MouseEvent&) final;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    virtual void press (const juce::MouseEvent&) {}
    bool locked() const;
    float value() const;                       // plain value
    float norm() const { return par.getValue(); }
    Main& m; juce::String id; juce::RangedAudioParameter& par; juce::ParameterAttachment att;
    bool ignoring = false;
    // scroll distance, the same way up on every mouse and trackpad
    static float scrolled (const juce::MouseWheelDetails& w) { return (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : w.deltaY) * (w.isReversed ? -1.0f : 1.0f); }
    void scrollChoice (float d);               // moves a list of choices one step at a time
    float scrollSum = 0;
};

class Knob : public Control
{
public:
    Knob (Main& mm, const char* i, juce::String l, bool b = false) : Control (mm, i), label (l), big (b) { setMouseCursor (juce::MouseCursor::UpDownResizeCursor); }
    void paint (juce::Graphics&) override;
    void press (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    juce::String text() const;
private:
    juce::String label; bool big, dragging = false; float at = 0; juce::Point<float> last;
};

// A row of buttons for a choice
class Seg : public Control
{
public:
    Seg (Main& mm, const char* i, juce::StringArray l, std::vector<int> widths) : Control (mm, i), labels (l), w (std::move (widths)) {}
    void paint (juce::Graphics&) override;
    void press (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
private:
    juce::StringArray labels; std::vector<int> w;
};

class Toggle : public Control
{
public:
    Toggle (Main& mm, const char* i, juce::String l) : Control (mm, i), label (l) {}
    void paint (juce::Graphics&) override;
    void press (const juce::MouseEvent&) override;
private:
    juce::String label;
};

// Down while the mouse is down, so a click or an automated "on" does the same thing
class Trigger : public Toggle
{
public:
    using Toggle::Toggle;
    void press (const juce::MouseEvent&) override { down = true; att.beginGesture(); att.setValueAsPartOfGesture (1); }
    void mouseUp (const juce::MouseEvent&) override { if (down) { down = false; att.setValueAsPartOfGesture (0); att.endGesture(); } }
private:
    bool down = false;
};

class Push : public juce::Component
{
public:
    Push (Main& mm, juce::String l) : m (mm), label (l) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); if (onDown) onDown(); }
    void mouseUp (const juce::MouseEvent& e) override { down = false; repaint(); if (onUp) onUp(); if (onClick && getLocalBounds().contains (e.getPosition())) onClick(); }
    std::function<void()> onDown, onUp, onClick;
    Main& m; juce::String label; bool down = false, lit = false, big = false;
};

class Disc : public juce::Component
{
public:
    explicit Disc (Main& mm) : m (mm) { setMouseCursor (juce::MouseCursor::DraggingHandCursor); }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void advance (double dt, float place);
private:
    double angleAt (const juce::MouseEvent& e) const { return std::atan2 (e.position.y - getHeight() / 2.0f, e.position.x - getWidth() / 2.0f); }
    Main& m; double ang = -0.6, last = 0, acc = 0, lastDrawn = 99; bool grabbed = false; float sent = 0, lastPlace = 0;
};

// A sunken text field. Hebrew lines start on the right, English on the left.
class Field : public juce::TextEditor
{
public:
    Field (Main&, juce::String title, bool followsText);
    void colours();
    void put (const juce::String&);            // sets the text without reporting it as typing
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void mark (juce::Range<int>);             // colors the words being said
    juce::Range<int> marked;
private:
    void align();
    Main& m; bool follows;
};

class Scope : public juce::Component { public: explicit Scope (Main& mm) : m (mm) {} void paint (juce::Graphics&) override; Main& m; };

class FilterView : public Control
{
public:
    explicit FilterView (Main&);
    void paint (juce::Graphics&) override;
    void press (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void move (const juce::MouseEvent&);
    juce::RangedAudioParameter& resPar; bool dragging = false;
    juce::dsp::FFT fft { 11 }; std::array<float, 4096> data {}; std::array<float, 1024> level {};
};

class Main : public juce::Component, private juce::Timer
{
public:
    explicit Main (PitProcessor&);
    ~Main() override;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    const Theme& t() const { return themes[p.colour]; }
    void setColour (int);
    void showTab (int);
    void toggleLock (const juce::String& id);
    void openMenu (int);
    void tapTime();
    void refresh();
    juce::String nameOf (const juce::String& id) const { return p.apvts.getParameter (id)->getName (64); }
    static juce::String lockKey();
    static constexpr int W = 600, H = 676;
    PitProcessor& p; juce::String hint;
    Voice view;      // a silent copy of the voice: the filter curve and the syllable names
private:
    void timerCallback() override;
    void readTyped();                          // hands typed text to the plugin once you pause
    juce::String status() const;
    void follow (int syllable);                // moves the highlight
    void mapSyllables();                       // where each syllable sits in "Sounds like"
    std::vector<juce::Range<int>> sylAt;
    void set (const char* id, float plain);
    struct Page : juce::Component { Page (Main& mm) : m (mm) {} void paint (juce::Graphics&) override; Main& m; std::vector<std::pair<juce::Rectangle<int>, juce::String>> labels; };
    template <class C, class... A> C* add (juce::Component& parent, juce::Rectangle<int> r, A&&... a) { auto c = std::make_unique<C> (*this, std::forward<A> (a)...); auto* raw = c.get(); raw->setBounds (r); parent.addAndMakeVisible (raw); kids.push_back (std::move (c)); return raw; }
    Look look; std::vector<std::unique_ptr<juce::Component>> kids; std::array<std::unique_ptr<Page>, 5> pages;
    Disc* disc = nullptr; Scope* scopeV = nullptr; Push* play = nullptr; std::vector<Push*> patchBtns; std::vector<juce::Component*> freeOnly, syncOnly;
    int tab = 0, menuHover = -1, ticks = 0; double lastTime = 0; std::vector<double> taps; bool edited = false; juce::String lastStatus;
    Field *text = nullptr, *says = nullptr; double textAt = 0, saysAt = 0, viewRate = 0; int seenSpelling = -1, lastSylNo = -1; juce::String lastSyl;
};

class PitEditor : public juce::AudioProcessorEditor
{
public:
    explicit PitEditor (PitProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    Main main;
private:
    PitProcessor& p;
};
