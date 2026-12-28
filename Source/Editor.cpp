#include "Editor.h"
#include <numeric>
using namespace juce;

#define C(x) Colour (0xff000000u | x)
const Theme themes[4] {
    { "Teal",      C(0xc0c0c0), C(0xdfdfdf), C(0xffffff), C(0x808080), C(0x000000), C(0x000000), C(0x000080), C(0x1084d0), C(0xffffff), C(0x008080), C(0xffffff), C(0x000000), C(0x2bff2b), C(0x064f06), C(0xffff00), C(0x008080), C(0xff00ff), C(0xdfdfdf), C(0x000000) },
    { "Hot sauce", C(0xd81414), C(0xf04a3a), C(0xff9a80), C(0x8a0000), C(0x2a0000), C(0xffffff), C(0x000000), C(0x000000), C(0xffe100), C(0xffd800), C(0xffffff), C(0x000000), C(0xffe100), C(0x5a2a00), C(0xffe100), C(0xc22000), C(0xffffff), C(0xffe100), C(0x2a0000) },
    { "Plum",      C(0xb9a6c4), C(0xd3c5db), C(0xf3ebf7), C(0x745f82), C(0x22102e), C(0x22102e), C(0x4a1466), C(0xc25ad8), C(0xffffff), C(0x3d1c55), C(0xffffff), C(0x000000), C(0xff8af0), C(0x4a1f55), C(0xff8af0), C(0x6a2f9a), C(0x7dffea), C(0xe2d8e8), C(0x22102e) },
    { "Night",     C(0x262826), C(0x3a3d3a), C(0x6b706b), C(0x0e0f0e), C(0x000000), C(0x9dff8a), C(0x0a5a1c), C(0x12a034), C(0xeaffea), C(0x050805), C(0x000000), C(0x9dff8a), C(0x2bff2b), C(0x0d3a0d), C(0x2bff2b), C(0x0c6a22), C(0xff3b30), C(0x0a5a1c), C(0xeaffea) },
};
#undef C

Font uiFont (float size, bool bold)
{
   #if JUCE_LINUX
    const char* face = "Liberation Sans";
   #else
    const char* face = "Tahoma";
   #endif
    return Font (FontOptions (face, size + 1.5f, bold ? Font::bold : Font::plain));
}

void bevel (Graphics& g, Rectangle<int> r, const Theme& t, bool sunken)
{
    auto edge = [&] (Colour tl, Colour br)
    {
        g.setColour (tl); g.fillRect (r.getX(), r.getY(), r.getWidth(), 1); g.fillRect (r.getX(), r.getY(), 1, r.getHeight());
        g.setColour (br); g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1); g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight());
        r = r.reduced (1);
    };
    if (sunken) { edge (t.lo, t.hi); edge (t.dk, t.lt); } else { edge (t.hi, t.dk); edge (t.lt, t.lo); }
}
static void button (Graphics& g, Rectangle<int> r, const Theme& t, bool on)
{
    g.setColour (on ? t.onBg : t.face); g.fillRect (r); bevel (g, r, t, on);
    g.setColour (on ? t.onTx : t.tx); g.setFont (uiFont (14, on));
}
static void frame (Graphics& g, Rectangle<int> r, const Theme& t) { g.setColour (t.t1); g.drawRect (r, 2); }

// 11 x 13 pixel padlock with an outline, so it reads on any background
void padlock (Graphics& g, int x, int y, const Theme& t)
{
    g.setColour (Colours::black); g.fillRect (x, y + 5, 11, 8); g.fillRect (x + 1, y + 1, 9, 5); g.fillRect (x + 2, y, 7, 1);
    g.setColour (Colour (0xffffd800)); g.fillRect (x + 1, y + 6, 9, 6); g.fillRect (x + 2, y + 1, 7, 2); g.fillRect (x + 2, y + 2, 2, 4); g.fillRect (x + 7, y + 2, 2, 4);
    g.setColour (t.face); g.fillRect (x + 4, y + 3, 3, 2);
    g.setColour (Colours::black); g.fillRect (x + 5, y + 8, 1, 3);
}

// ------------------------------------------------------------------ menus
void Look::drawPopupMenuBackground (Graphics& g, int w, int h) { g.fillAll (t->face); bevel (g, { 0, 0, w, h }, *t, false); }
void Look::getIdealPopupMenuItemSize (const String& s, bool sep, int, int& w, int& h) { h = sep ? 8 : 25; w = GlyphArrangement::getStringWidthInt (uiFont(), s) + 56; }
void Look::drawPopupMenuItem (Graphics& g, const Rectangle<int>& r, bool sep, bool active, bool hot, bool ticked, bool, const String& text, const String&, const Drawable*, const Colour*)
{
    if (sep) { g.setColour (t->lo); g.fillRect (r.getX() + 3, r.getCentreY(), r.getWidth() - 6, 1); g.setColour (t->hi); g.fillRect (r.getX() + 3, r.getCentreY() + 1, r.getWidth() - 6, 1); return; }
    if (hot && active) { g.setColour (t->t1); g.fillRect (r); }
    g.setColour (active ? (hot ? t->tt : t->tx) : t->lo); g.setFont (uiFont());
    if (ticked) { Path p; const float x = (float) r.getX() + 8, y = (float) r.getCentreY(); p.startNewSubPath (x, y); p.lineTo (x + 4, y + 4); p.lineTo (x + 11, y - 5); g.strokePath (p, PathStrokeType (2)); }
    g.drawText (text, r.withTrimmedLeft (28), Justification::centredLeft);
}

// ------------------------------------------------------------------ controls
Control::Control (Main& mm, const char* i) : m (mm), id (i), par (*mm.p.apvts.getParameter (i)), att (par, [this] (float) { repaint(); }) {}
bool Control::locked() const { return m.p.isLocked (id); }
float Control::value() const { return par.convertFrom0to1 (par.getValue()); }
void Control::mouseDown (const MouseEvent& e)
{
    // isCommandDown is Cmd on a Mac and Ctrl on Windows
    ignoring = e.mods.isCommandDown() || e.mods.isPopupMenu();
    if (e.mods.isCommandDown()) m.toggleLock (id);
    else if (! ignoring) press (e);
}
void Control::mouseEnter (const MouseEvent&) { m.hint = Main::lockKey() + (locked() ? " to unlock " : " to lock ") + m.nameOf (id); m.refresh(); }
void Control::mouseExit (const MouseEvent&) { m.hint = {}; m.refresh(); }

String Knob::text() const
{
    if (id == "time") return pit::msText (m.p.echoSeconds() * 1000);
    if (id == "div") return pit::divNames[(int) value()] + StringArray { "", " D", " T" }[(int) m.p.value ("feel")];
    return par.getCurrentValueAsText();
}
void Knob::paint (Graphics& g)
{
    const auto& t = m.t(); const float cx = (float) getWidth() / 2, r = big ? 36.0f : 22.0f, cy = r + 10;
    g.setColour (t.tx);
    for (int i = 0; i <= 10; ++i) { const float a = degreesToRadians (-135.0f + 27.0f * (float) i), s = std::sin (a), c = -std::cos (a); g.drawLine (cx + s * (r + 4), cy + c * (r + 4), cx + s * (r + 9), cy + c * (r + 9), 1.6f); }
    g.setColour (t.lo); g.fillEllipse (cx - r + 1, cy - r + 1, r * 2 + 2, r * 2 + 2);
    g.setColour (t.dk); g.fillEllipse (cx - r - 1, cy - r - 1, r * 2 + 2, r * 2 + 2);
    g.setGradientFill (ColourGradient (t.hi, cx - r * 0.7f, cy - r * 0.7f, t.lo, cx + r * 0.7f, cy + r * 0.7f, false)); g.fillEllipse (cx - r, cy - r, r * 2, r * 2);
    g.setColour (t.face); g.fillEllipse (cx - r + 2, cy - r + 2, r * 2 - 4, r * 2 - 4);
    const float a = degreesToRadians (-135.0f + 270.0f * norm()), s = std::sin (a), c = -std::cos (a);
    g.setColour (t.tx); g.drawLine (cx + s * r * 0.28f, cy + c * r * 0.28f, cx + s * r * 0.82f, cy + c * r * 0.82f, 3);

    const int y = (int) (cy + r + 9);
    g.setFont (uiFont()); g.drawText (label, 0, y, getWidth(), 17, Justification::centred);
    Rectangle<int> box (getWidth() / 2 - 34, y + 18, 68, 21);
    g.setColour (locked() ? t.t1 : t.fd); g.fillRect (box); bevel (g, box, t, true);
    g.setColour (locked() ? t.tt : t.ft); g.setFont (uiFont (13, locked())); g.drawText (text(), box, Justification::centred);
    if (locked()) padlock (g, (int) (cx + r) - 1, 1, t);
}
void Knob::press (const MouseEvent& e) { at = norm(); last = e.position; dragging = true; att.beginGesture(); }
void Knob::mouseDrag (const MouseEvent& e)
{
    if (! dragging) return;
    at = jlimit (0.0f, 1.0f, at + ((last.y - e.position.y) + (e.position.x - last.x)) / (e.mods.isShiftDown() ? 900.0f : 200.0f)); last = e.position;
    att.setValueAsPartOfGesture (par.convertFrom0to1 (at));
}
void Knob::mouseUp (const MouseEvent&) { if (dragging) { dragging = false; att.endGesture(); } }
void Knob::mouseDoubleClick (const MouseEvent& e) { if (! e.mods.isCommandDown()) att.setValueAsCompleteGesture (par.convertFrom0to1 (par.getDefaultValue())); }
void Control::scrollChoice (float d)
{
    if ((d > 0) != (scrollSum > 0)) scrollSum = 0;
    scrollSum += d;
    if (std::abs (scrollSum) < 0.1f) return;       // a mouse notch is about 0.2, trackpads send many tiny steps
    const int n = par.getNumSteps() - 1, now = roundToInt (value()), next = jlimit (0, n, now + (scrollSum > 0 ? 1 : -1)); scrollSum = 0;
    if (next != now) { att.setValueAsCompleteGesture ((float) next); m.refresh(); }
}
void Knob::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    const float d = scrolled (w);
    if (dragging || d == 0) return;
    if (id == "div") return scrollChoice (d);
    att.setValueAsCompleteGesture (par.convertFrom0to1 (jlimit (0.0f, 1.0f, norm() + d * (e.mods.isShiftDown() ? 0.03f : 0.15f))));
}
void Seg::mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) { scrollChoice (scrolled (w)); }
// over the filter graph: scroll for cutoff, Shift + scroll for resonance
void FilterView::mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& w)
{
    const float d = scrolled (w) * 0.15f; if (dragging || d == 0) return;
    if (! e.mods.isShiftDown()) return att.setValueAsCompleteGesture (par.convertFrom0to1 (jlimit (0.0f, 1.0f, norm() + d)));
    resPar.beginChangeGesture(); resPar.setValueNotifyingHost (jlimit (0.0f, 1.0f, resPar.getValue() + d)); resPar.endChangeGesture();
}

void Seg::paint (Graphics& g)
{
    const auto& t = m.t(); const int sel = (int) value(); int x = 0;
    for (int i = 0; i < labels.size(); ++i)
    {
        Rectangle<int> r (x, 3, w[(size_t) i], getHeight() - 6); button (g, r, t, i == sel);
        g.drawText (labels[i], r, Justification::centred);
        x += r.getWidth() + 3;
    }
    if (locked()) { frame (g, { 0, 1, x - 1, getHeight() - 2 }, t); padlock (g, x + 1, 0, t); }
}
void Seg::press (const MouseEvent& e)
{
    int x = 0;
    for (size_t i = 0; i < w.size(); ++i) { if (e.x >= x && e.x < x + w[i] + 3) { att.setValueAsCompleteGesture ((float) i); m.refresh(); return; } x += w[i] + 3; }
}
void Toggle::paint (Graphics& g)
{
    const auto& t = m.t(); auto r = getLocalBounds(); button (g, r, t, value() > 0.5f);
    g.drawText (label, locked() ? r.withTrimmedLeft (16) : r, Justification::centred);
    if (locked()) { frame (g, r, t); padlock (g, 6, getHeight() / 2 - 7, t); }
}
void Toggle::press (const MouseEvent&) { att.setValueAsCompleteGesture (value() > 0.5f ? 0.0f : 1.0f); m.refresh(); }

void Push::paint (Graphics& g)
{
    button (g, getLocalBounds(), m.t(), down || lit);
    if (big) g.setFont (uiFont (20, true));
    g.drawText (label, getLocalBounds(), Justification::centred);
}

// ------------------------------------------------------------------ the CD
void Disc::paint (Graphics& g)
{
    // drawn pixel by pixel with hard edges, the way a 1995 program would
    const auto& t = m.t(); const int n = getWidth(); const double c = n / 2.0 - 2, k = 140.0 / c, ca = std::cos (-ang), sa = std::sin (-ang);
    static const uint32 rainbow[] { 0xffffff00, 0xff00ff00, 0xff00ffff, 0xff0000ff, 0xffff00ff };
    Image img (Image::ARGB, n, n, true); Image::BitmapData px (img, Image::BitmapData::writeOnly);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i)
        {
            const double x = (i + 0.5 - c) * k, y = (j + 0.5 - c) * k, r = std::hypot (x, y); Colour col;
            if (r > 140) { if (std::hypot (x - 4, y - 4) > 140) continue; col = t.lo; }
            else if (r > 138) col = t.dk;
            else if (r < 21) col = t.desk;
            else if (r < 23) col = Colours::black;
            else if (r < 60 && r > 58) col = Colours::white;
            else
            {
                col = Colour (0xffc6c6c6);
                const double u = x * ca - y * sa, v = x * sa + y * ca;     // turn back into the disc's own frame
                if (r > 60) { double a = radiansToDegrees (std::atan2 (u, -v)); for (int q = 0; q < 2; ++q) { double b = a - 11.5 + 180 * q; while (b < 0) b += 360; while (b >= 360) b -= 360; if (b < 65) col = Colour (rainbow[(int) (b / 13)]); } }
                const double hx = u + 26, hy = v + 126;                    // the handle, 52 units square
                if (hx >= 0 && hx < 52 && hy >= 0 && hy < 52)
                {
                    col = hx > 50 || hy > 50 ? Colours::black : hx < 2 || hy < 2 ? t.hi : hx > 48 || hy > 48 ? t.lo : t.face;
                    if (hx > 11 && hx < 39) for (int q = 0; q < 3; ++q) { if (hy >= 14 + q * 8 && hy < 16 + q * 8) col = t.lo; else if (hy >= 16 + q * 8 && hy < 18 + q * 8) col = t.hi; }
                }
            }
            px.setPixelColour (i, j, col);
        }
    g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImageAt (img, 0, 0); lastDrawn = ang;
}
void Disc::mouseDown (const MouseEvent& e)
{
    if (e.mods.isPopupMenu() || e.mods.isCommandDown()) return;
    grabbed = true; last = angleAt (e); acc = 0; sent = 0.001f;
    auto* p = m.p.apvts.getParameter ("crank"); p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (sent));
}
void Disc::mouseDrag (const MouseEvent& e)
{
    if (! grabbed) return;
    const double a = angleAt (e); double d = a - last; d = std::atan2 (std::sin (d), std::cos (d)); last = a; ang += d; acc += d;
}
void Disc::mouseUp (const MouseEvent&)
{
    if (! grabbed) return;
    grabbed = false; auto* p = m.p.apvts.getParameter ("crank"); p->setValueNotifyingHost (0); p->endChangeGesture();
}
void Disc::advance (double dt, float place)
{
    const double turn = MathConstants<double>::twoPi * 0.5556;   // 33 1/3 rpm
    if (grabbed)
    {
        // forward or backward: the words follow the hand
        sent += (jlimit (-3.0f, 3.0f, (float) (acc / dt / turn)) - sent) * 0.5f; acc = 0;
        if (std::abs (sent) < 0.001f) sent = 0.001f;
        auto* p = m.p.apvts.getParameter ("crank"); p->setValueNotifyingHost (p->convertTo0to1 (sent));
    }
    else if (const float d = place - lastPlace; std::abs (d) < 40) ang += d * 0.01 * turn;      // a frame of speech is 10 ms
    lastPlace = place;
    if (std::abs (ang - lastDrawn) > 0.002) repaint();
}

// ------------------------------------------------------------------ text
Field::Field (Main& mm, String title, bool f) : m (mm), follows (f)
{
    setTitle (title); setMultiLine (true); setReturnKeyStartsNewLine (true); setInputRestrictions (600); setPopupMenuEnabled (true);
    setFont (uiFont (15)); setBorder ({ 3, 3, 3, 3 }); setIndents (4, 3); setScrollbarsShown (true); setEscapeAndReturnKeysConsumed (false);
    colours();
}
void Field::colours()
{
    const auto& t = m.t();
    setColour (backgroundColourId, t.fd); setColour (textColourId, t.ft); setColour (highlightColourId, t.t1); setColour (highlightedTextColourId, t.tt);
    setColour (outlineColourId, Colours::transparentBlack); setColour (focusedOutlineColourId, Colours::transparentBlack); setColour (shadowColourId, Colours::transparentBlack);
    setColour (CaretComponent::caretColourId, t.ft); applyColourToAllText (t.ft); repaint();
}
void Field::put (const String& s) { if (s != getText()) setText (s, false); align(); }
void Field::align()
{
    if (! follows) return;
    bool rtl = false;      // the first letter decides
    for (auto p = getText().getCharPointer(); ! p.isEmpty(); ++p) { if (*p >= 0x590 && *p < 0x700) { rtl = true; break; } if (CharacterFunctions::isLetter (*p)) break; }
    setJustification (rtl ? Justification::topRight : Justification::topLeft);
}
void Field::paint (Graphics& g)
{
    TextEditor::paint (g); if (marked.isEmpty()) return;
    const auto& t = m.t(); g.saveState(); g.reduceClipRegion (getLocalBounds().reduced (3));
    g.setColour (t.fd.getBrightness() < 0.5f ? t.onBg : t.ec);      // behind the letters, which are drawn afterwards
    for (auto& r : getTextBounds (marked)) g.fillRect (r.expanded (1, 0));
    g.restoreState();
}
void Field::mark (Range<int> r)
{
    if (r == marked) return;
    marked = r; repaint(); if (r.isEmpty() || hasKeyboardFocus (true)) return;
    if (auto* v = dynamic_cast<Viewport*> (getChildComponent (0)))      // keep it in view in long texts
    {
        const auto b = getTextBounds (r).getBounds(); const int over = b.getY() < 3 ? b.getY() - 5 : b.getBottom() > getHeight() - 3 ? b.getBottom() - getHeight() + 5 : 0;
        if (over != 0) v->setViewPosition (v->getViewPositionX(), jmax (0, v->getViewPositionY() + over));
    }
}
void Field::paintOverChildren (Graphics& g) { bevel (g, getLocalBounds(), m.t(), true); }

// ------------------------------------------------------------------ screens
void Scope::paint (Graphics& g)
{
    const auto& t = m.t(); auto all = getLocalBounds(); g.fillAll (Colours::black); bevel (g, all, t, true); auto r = all.reduced (3); g.reduceClipRegion (r);
    g.setColour (t.grid); for (int x = r.getX() + 20; x < r.getRight(); x += 20) g.fillRect (x, r.getY(), 1, r.getHeight()); for (int y = r.getCentreY() % 20; y < r.getBottom(); y += 20) g.fillRect (r.getX(), y, r.getWidth(), 1);
    std::array<float, 2048> b; const int pos = m.p.scopePos; float peak = 0;
    for (int i = 0; i < 2048; ++i) { b[(size_t) i] = m.p.scope[(size_t) ((pos + 4096 - 2048 + i) & 4095)].load (std::memory_order_relaxed); peak = jmax (peak, std::abs (b[(size_t) i])); }
    const int span = jmin (1400, (int) (m.p.getSampleRate() > 0 ? m.p.getSampleRate() * 0.014 : 620)); int o = 0;
    if (peak > 0.002f) { while (o < 2047 - span && ! (b[(size_t) o] <= 0 && b[(size_t) o + 1] > 0)) ++o; if (o >= 2047 - span) o = 0; }
    Path p; for (int x = 0; x <= r.getWidth(); x += 2) { const float v = peak > 0.002f ? b[(size_t) (o + x * span / r.getWidth())] : 0; const Point<float> q ((float) (r.getX() + x), (float) r.getCentreY() - v * (float) r.getHeight() * 0.62f); x == 0 ? p.startNewSubPath (q) : p.lineTo (q); }
    g.setColour (t.scr); g.strokePath (p, PathStrokeType (2));
}

static constexpr double fLo = 40, fHi = 16000, dTop = 22, dBot = -36;
FilterView::FilterView (Main& mm) : Control (mm, "cut"), resPar (*mm.p.apvts.getParameter ("res")) { setMouseCursor (MouseCursor::CrosshairCursor); }
void FilterView::paint (Graphics& g)
{
    const auto& t = m.t(); g.fillAll (Colours::black); bevel (g, getLocalBounds(), t, true); auto r = getLocalBounds().reduced (3); g.reduceClipRegion (r);
    const float X = (float) r.getX(), Y = (float) r.getY(), w = (float) r.getWidth(), h = (float) r.getHeight();
    auto fx = [&] (double f) { return X + w * (float) (std::log (f / fLo) / std::log (fHi / fLo)); }; auto fy = [&] (double d) { return Y + h * (float) ((dTop - d) / (dTop - dBot)); };
    g.setColour (t.grid); for (double f : { 50., 100., 200., 500., 1000., 2000., 5000., 10000. }) g.fillRect ((int) fx (f), r.getY(), 1, r.getHeight()); for (double d : { 12., 0., -12., -24. }) g.fillRect (r.getX(), (int) fy (d), r.getWidth(), 1);

    const double sr = m.p.getSampleRate() > 0 ? m.p.getSampleRate() : 44100;
    data.fill (0); const int pos = m.p.scopePos;
    for (int i = 0; i < 2048; ++i) data[(size_t) i] = m.p.wet[(size_t) ((pos + 2048 + i) & 4095)].load (std::memory_order_relaxed) * (0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / 2048));
    fft.performFrequencyOnlyForwardTransform (data.data(), true);
    for (size_t i = 0; i < 1024; ++i) level[i] = jmax (jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (data[i] / 512) + 80) / 80), level[i] * 0.86f);
    g.setColour (t.ef);
    for (float x = 0; x < w; x += 5)
    {
        const int a = (int) (fLo * std::pow (fHi / fLo, x / w) / sr * 2048), b = jmin (1023, (int) (fLo * std::pow (fHi / fLo, (x + 5) / w) / sr * 2048)); float v = 0;
        for (int i = a; i <= b; ++i) v = jmax (v, level[(size_t) i]);
        if (v > 0.01f) g.fillRect (X + x, Y + h - v * h * 0.8f, 4.0f, v * h * 0.8f);
    }
    const int type = (int) m.p.value ("ftype"); const double res = m.p.value ("res"), cut = value();
    const int slope = (int) m.p.value ("slope"); const double low = type == 1 ? 0 : -3;
    Path p; for (float x = 0; x <= w; x += 2) { const Point<float> q (X + x, jmin (Y + h + 8, fy (m.view.filterDb (type, slope, cut, res, fLo * std::pow (fHi / fLo, x / w))))); x == 0 ? p.startNewSubPath (q) : p.lineTo (q); }
    g.setColour (t.ec); g.strokePath (p, PathStrokeType (2.5f));
    p.lineTo (X + w, Y + h + 8); p.lineTo (X, Y + h + 8); p.closeSubPath(); g.setColour (t.ec.withAlpha (0.16f)); g.fillPath (p);
    g.setColour (Colours::white); g.setFont (uiFont (12)); for (auto [f, s] : { std::pair<double, const char*> { 100, "100" }, { 1000, "1k" }, { 10000, "10k" } }) g.drawText (s, (int) fx (f) - 20, r.getBottom() - 17, 40, 15, Justification::centred);

    const int cx = (int) fx (cut), cy = (int) fy (low + (16 - low) * res / 100);
    g.setColour (Colours::white); g.fillRect (cx - 9, cy - 9, 18, 18); g.setColour (Colours::black); g.fillRect (cx - 7, cy - 7, 16, 16); g.setColour (t.ed); g.fillRect (cx - 7, cy - 7, 14, 14);
    const bool lc = locked(), lr = m.p.isLocked ("res");
    if (lc || lr) { padlock (g, r.getRight() - 16, r.getY() + 4, t); g.setColour (Colours::white); g.setFont (uiFont (12)); g.drawText (lc && lr ? "Cutoff, Resonance" : lc ? "Cutoff" : "Resonance", r.getRight() - 150, r.getY() + 4, 129, 14, Justification::centredRight); }
}
void FilterView::press (const MouseEvent& e) { dragging = true; att.beginGesture(); resPar.beginChangeGesture(); move (e); }
void FilterView::move (const MouseEvent& e)
{
    const auto r = getLocalBounds().reduced (3).toDouble(); const double a = m.p.value ("ftype") == 1 ? 0 : -3;
    att.setValueAsPartOfGesture ((float) jlimit (120.0, 12000.0, fLo * std::pow (fHi / fLo, (e.position.x - r.getX()) / r.getWidth())));
    const double d = dTop - (e.position.y - r.getY()) / r.getHeight() * (dTop - dBot);
    resPar.setValueNotifyingHost (resPar.convertTo0to1 ((float) jlimit (0.0, 100.0, (d - a) / (16 - a) * 100)));
}
void FilterView::mouseDrag (const MouseEvent& e) { if (dragging) move (e); }
void FilterView::mouseUp (const MouseEvent&) { if (dragging) { dragging = false; att.endGesture(); resPar.endChangeGesture(); } }
void FilterView::mouseDoubleClick (const MouseEvent& e)
{
    if (e.mods.isCommandDown()) return;
    att.setValueAsCompleteGesture (par.convertFrom0to1 (par.getDefaultValue())); resPar.beginChangeGesture(); resPar.setValueNotifyingHost (resPar.getDefaultValue()); resPar.endChangeGesture();
}

// ------------------------------------------------------------------ the window
static const char* tabNames[] { "Text", "Voice", "Echo", "Filter", "Patches" };
static const Rectangle<int> tabArea[] { { 15, 343, 62, 40 }, { 77, 343, 66, 40 }, { 143, 343, 62, 40 }, { 205, 343, 66, 40 }, { 271, 343, 84, 40 } };
static const char* menuNames[] { "Patches", "Colors", "Locks" };
static const Rectangle<int> menuArea[] { { 5, 31, 72, 26 }, { 77, 31, 62, 26 }, { 139, 31, 60, 26 } };

static PropertiesFile::Options prefs() { PropertiesFile::Options o; o.applicationName = "PITPUT"; o.filenameSuffix = ".settings"; o.folderName = "PITPUT"; o.osxLibrarySubFolder = "Application Support"; return o; }

int savedColour() { return jlimit (0, 3, PropertiesFile (prefs()).getIntValue ("colour", 0)); }

String Main::lockKey()
{
   #if JUCE_MAC
    return "Cmd-click";
   #else
    return "Ctrl-click";
   #endif
}

void Main::Page::paint (Graphics& g)
{
    const auto& t = m.t(); g.fillAll (t.face); bevel (g, getLocalBounds(), t, false);
    g.setColour (t.tx); g.setFont (uiFont()); for (auto& [r, s] : labels) g.drawText (s, r, Justification::centredLeft);
}

Main::Main (PitProcessor& pr) : p (pr)
{
    setSize (W, H); look.t = &t(); setLookAndFeel (&look);
    disc = add<Disc> (*this, { 14, 80, 240, 240 });
    scopeV = add<Scope> (*this, { 264, 71, 321, 92 });
    add<Knob> (*this, { 264, 171, 84, 104 }, "pitch", "Pitch"); add<Knob> (*this, { 356, 171, 84, 104 }, "speed", "Speed");
    add<Toggle> (*this, { 497, 180, 88, 38 }, "loop", "Loop");
    add<Push> (*this, { 497, 224, 88, 38 }, "Reset")->onClick = [this] { p.resetSound(); refresh(); };
    play = add<Push> (*this, { 264, 282, 321, 52 }, "Speak"); play->big = true;
    play->onDown = [this] { readTyped(); p.speak(); };

    for (auto& pg : pages) { pg = std::make_unique<Page> (*this); pg->setBounds (15, 383, 570, 262); addChildComponent (*pg); }
    const std::vector<int> four (4, 44);

    auto& s = *pages[0];
    text = new Field (*this, "Text to say", true); kids.emplace_back (text); text->setBounds (12, 12, 546, 76); s.addAndMakeVisible (text);
    says = new Field (*this, "Sounds like", false); kids.emplace_back (says); says->setBounds (12, 112, 466, 54); s.addAndMakeVisible (says);
    text->put (p.text);
    text->onTextChange = [this] { text->put (text->getText()); textAt = Time::getMillisecondCounterHiRes() + 250; saysAt = 0; };
    says->onTextChange = [this] { saysAt = Time::getMillisecondCounterHiRes() + 400; textAt = 0; };
    s.labels = { { { 14, 91, 460, 18 }, "Sounds like (fix it here, CAPITALS are stressed)" }, { { 14, 219, 46, 38 }, "Fit to" } };
    add<Push> (s, { 484, 120, 74, 38 }, "Auto")->onClick = [this] { textAt = saysAt = 0; p.setText (text->getText()); refresh(); };
    add<Seg> (s, { 14, 172, 312, 44 }, "mode", StringArray { "All text", "Next word", "Next syllable" }, std::vector<int> { 92, 88, 104 });
    add<Toggle> (s, { 330, 176, 100, 36 }, "hold", "Hold vowels"); add<Toggle> (s, { 436, 176, 122, 36 }, "gate", "Cut on release");
    add<Seg> (s, { 64, 216, 320, 44 }, "fit", StringArray { "Off", String::fromUTF8 ("\xc2\xbd bar"), "1 bar", "2 bars", "4 bars" }, std::vector<int> { 46, 58, 58, 60, 60 });
    add<Trigger> (s, { 436, 220, 122, 36 }, "restart", "Restart text");

    auto& v = *pages[1]; int x = 10;
    for (auto [id, name] : { std::pair<const char*, const char*> { "mouth", "Mouth" }, { "throat", "Throat" }, { "melody", "Melody" }, { "bits", "Bits" }, { "rate", "Sample rate" } }) { add<Knob> (v, { x, 12, 84, 104 }, id, name); x += 116; }
    x = 10; for (auto [id, name] : { std::pair<const char*, const char*> { "glide", "Glide" }, { "velo", "Velocity" }, { "vol", "Volume" } }) { add<Knob> (v, { x, 138, 84, 104 }, id, name); x += 116; }
    add<Toggle> (v, { 374, 150, 180, 40 }, "whisper", "Whisper"); add<Toggle> (v, { 374, 198, 180, 40 }, "tune", "In tune with notes");

    auto& e = *pages[2];
    add<Seg> (e, { 14, 11, 140, 44 }, "echoSync", StringArray { "Free", "Sync" }, std::vector<int> { 54, 54 });
    auto* tap = add<Push> (e, { 456, 14, 100, 38 }, "Tap time"); tap->onDown = [this] { tapTime(); };
    auto* time = add<Knob> (e, { 28, 60, 110, 132 }, "time", "Time", true); auto* div = add<Knob> (e, { 28, 60, 110, 132 }, "div", "Time", true);
    add<Knob> (e, { 230, 60, 110, 132 }, "fb", "Feedback", true); add<Knob> (e, { 432, 60, 110, 132 }, "mix", "Echo mix", true);
    auto* fac = add<Seg> (e, { 14, 204, 310, 44 }, "factor", StringArray { String::fromUTF8 ("\xc2\xbc"), String::fromUTF8 ("\xc2\xbd"), String::fromUTF8 ("\xc2\xbe"), "1", "3/2", "2" }, std::vector<int> (6, 46));
    auto* feel = add<Seg> (e, { 14, 204, 290, 44 }, "feel", StringArray { "Straight", "Dotted", "Triplet" }, std::vector<int> (3, 80));
    freeOnly = { tap, time, fac }; syncOnly = { div, feel };

    auto& f = *pages[3];
    add<FilterView> (f, { 12, 12, 546, 134 });
    add<Seg> (f, { 14, 156, 200, 44 }, "ftype", StringArray { "Low", "Band", "High" }, std::vector<int> (3, 59));
    add<Seg> (f, { 14, 204, 205, 44 }, "slope", StringArray { "6", "12", "18", "24" }, four);
    f.labels = { { { 218, 204, 26, 44 }, "dB" } };
    add<Knob> (f, { 268, 152, 84, 104 }, "cut", "Cutoff"); add<Knob> (f, { 368, 152, 84, 104 }, "res", "Resonance"); add<Knob> (f, { 468, 152, 84, 104 }, "drive", "Drive");

    for (int i = 0; i < (int) pit::patches().size(); ++i)
    {
        auto* b = add<Push> (*pages[4], { 12 + i % 3 * 183, 12 + i / 3 * 40, 180, 37 }, pit::patches()[(size_t) i].name);
        b->onClick = [this, i] { p.loadPatch (i); refresh(); }; patchBtns.push_back (b);
    }
    showTab (0); refresh(); startTimerHz (60);
}
Main::~Main() { setLookAndFeel (nullptr); }

void Main::paint (Graphics& g)
{
    const auto& th = t(); g.fillAll (th.face); bevel (g, getLocalBounds(), th, false);
    g.setGradientFill (ColourGradient (th.t1, 3, 0, th.t2, (float) W - 3, 0, false)); g.fillRect (3, 3, W - 6, 26);
    g.setColour (th.tt); g.setFont (uiFont (14, true)); g.drawText ("PITPUT", 11, 3, 300, 26, Justification::centredLeft);
    for (int i = 0; i < 3; ++i)
    {
        Rectangle<int> r (W - 77 + i * 24, 6, 22, 20); g.setColour (th.face); g.fillRect (r); bevel (g, r, th, false); g.setColour (th.tx);
        if (i == 0) g.fillRect (r.getX() + 5, r.getBottom() - 7, 8, 2);
        if (i == 1) { g.drawRect (r.getX() + 5, r.getY() + 4, 11, 10); g.fillRect (r.getX() + 5, r.getY() + 5, 11, 1); }
        if (i == 2) { g.drawLine ((float) r.getX() + 6, (float) r.getY() + 5, (float) r.getX() + 15, (float) r.getY() + 14, 2); g.drawLine ((float) r.getX() + 15, (float) r.getY() + 5, (float) r.getX() + 6, (float) r.getY() + 14, 2); }
    }
    const auto count = (int) p.lockedIds().size();
    for (int i = 0; i < 3; ++i)
    {
        if (menuHover == i) { g.setColour (th.t1); g.fillRect (menuArea[i]); }
        g.setColour (menuHover == i ? th.tt : th.tx); g.setFont (uiFont());
        g.drawText (String (menuNames[i]) + (i == 2 && count > 0 ? " (" + String (count) + ")" : String()), menuArea[i].withWidth (i == 2 ? 76 : menuArea[i].getWidth()).withTrimmedLeft (8), Justification::centredLeft);
    }
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 5; ++i)
    {
        if ((i == tab) != (k == 1)) continue;
        auto r = i == tab ? tabArea[i].expanded (2, 0).withTrimmedBottom (-2) : tabArea[i].withTrimmedTop (4);
        g.setColour (th.face); g.fillRect (r); g.setColour (th.hi); g.fillRect (r.getX(), r.getY() + 2, 1, r.getHeight() - 2); g.fillRect (r.getX() + 2, r.getY(), r.getWidth() - 4, 1); g.fillRect (r.getX() + 1, r.getY() + 1, 1, 1);
        g.setColour (th.dk); g.fillRect (r.getRight() - 1, r.getY() + 2, 1, r.getHeight() - 2); g.setColour (th.lo); g.fillRect (r.getRight() - 2, r.getY() + 1, 1, r.getHeight() - 1);
        g.setColour (th.tx); g.setFont (uiFont (14, i == tab)); g.drawText (tabNames[i], r, Justification::centred);
    }
    auto cell = [&] (Rectangle<int> r, const String& s) { g.setColour (th.lo); g.fillRect (r.getX(), r.getY(), r.getWidth(), 1); g.fillRect (r.getX(), r.getY(), 1, r.getHeight()); g.setColour (th.hi); g.fillRect (r.getX(), r.getBottom() - 1, r.getWidth(), 1); g.fillRect (r.getRight() - 1, r.getY(), 1, r.getHeight()); g.setColour (th.tx); g.setFont (uiFont()); g.drawText (s, r.reduced (8, 0), Justification::centredLeft); };
    cell ({ 5, 649, 390, 23 }, hint.isNotEmpty() ? hint : "Patch: " + String (pit::patches()[(size_t) p.patch].name) + (edited ? " (edited)" : ""));
    cell ({ 398, 649, 197, 23 }, status());
}
String Main::status() const
{
    if (tab == 2 && p.value ("echoSync") > 0.5f) return String (roundToInt (p.echoSeconds() * 1000)) + " ms at " + String (roundToInt (p.bpm.load())) + " BPM";
    if (lastSyl.isNotEmpty()) return "Saying: " + lastSyl;
    return p.reading ? "Reading..." : p.ownSpelling ? "Your own spelling" : "Ready";
}
void Main::mouseMove (const MouseEvent& e) { int h = -1; for (int i = 0; i < 3; ++i) if (menuArea[i].contains (e.getPosition())) h = i; if (h != menuHover) { menuHover = h; repaint (0, 28, W, 32); } }
void Main::mouseDown (const MouseEvent& e)
{
    for (int i = 0; i < 5; ++i) if (tabArea[i].contains (e.getPosition())) return showTab (i);
    for (int i = 0; i < 3; ++i) if (menuArea[i].contains (e.getPosition())) return openMenu (i);
}
void Main::showTab (int i) { tab = i; for (int k = 0; k < 5; ++k) pages[(size_t) k]->setVisible (k == i); refresh(); }

void Main::openMenu (int which)
{
    PopupMenu menu; const auto ids = std::vector<String> (p.lockedIds().begin(), p.lockedIds().end());
    if (which == 0) for (int i = 0; i < (int) pit::patches().size(); ++i) { if (i == 9) menu.addColumnBreak(); menu.addItem (i + 1, pit::patches()[(size_t) i].name, true, i == p.patch); }
    if (which == 1) for (int i = 0; i < 4; ++i) menu.addItem (i + 1, themes[i].name, true, i == p.colour);
    if (which == 2)
    {
        if (ids.empty()) menu.addItem (900, lockKey() + " a control to lock it", false);
        for (int i = 0; i < (int) ids.size(); ++i) menu.addItem (i + 1, nameOf (ids[(size_t) i]), true, true);
        menu.addSeparator(); menu.addItem (901, "Unlock all", ! ids.empty());
    }
    menuHover = which; repaint();
    menu.setLookAndFeel (&look);
    menu.showMenuAsync (PopupMenu::Options().withParentComponent (this).withTargetScreenArea (localAreaToGlobal (menuArea[which])),
        [safe = SafePointer<Main> (this), which, ids] (int r)
        {
            if (safe == nullptr) return;
            safe->menuHover = -1;
            if (r > 0 && which == 0) safe->p.loadPatch (r - 1);
            if (r > 0 && which == 1) safe->setColour (r - 1);
            if (r > 0 && which == 2) { if (r == 901) safe->p.unlockAll(); else if (r <= (int) ids.size()) safe->p.setLocked (ids[(size_t) r - 1], false); }
            safe->refresh();
        });
}
void Main::setColour (int c)
{
    p.colour = c; look.t = &t(); text->colours(); says->colours();
    PropertiesFile f (prefs()); f.setValue ("colour", c); f.saveIfNeeded();   // new copies open in your last color
    refresh();
}
void Main::toggleLock (const String& id) { p.setLocked (id, ! p.isLocked (id)); hint = nameOf (id) + (p.isLocked (id) ? " is locked. Patches won't change it." : " is unlocked."); refresh(); }
void Main::set (const char* id, float v) { auto* q = p.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); }
void Main::tapTime()
{
    const double now = Time::getMillisecondCounterHiRes(); if (! taps.empty() && now - taps.back() > 2000) taps.clear();
    taps.push_back (now); if (taps.size() > 6) taps.erase (taps.begin());
    if (taps.size() > 1) { set ("factor", 3); set ("time", (float) jlimit (30.0, 1500.0, (now - taps.front()) / (double) (taps.size() - 1))); }
}
void Main::refresh()
{
    const bool sync = p.value ("echoSync") > 0.5f;
    for (auto* c : freeOnly) c->setVisible (! sync);
    for (auto* c : syncOnly) c->setVisible (sync);
    edited = p.patchEdited(); for (int i = 0; i < (int) patchBtns.size(); ++i) patchBtns[(size_t) i]->lit = i == p.patch;
    lastStatus = status();
    repaint();
}
// The voice names its syllables in order. Spelling can hold signs it skips, so letters are matched one by one.
void Main::mapSyllables()
{
    sylAt.clear(); const auto s = p.spelling.toLowerCase(); int at = 0;
    for (int i = 0; i < 2000; ++i)
    {
        const auto syl = String::fromUTF8 (view.syllable (i).c_str()).toLowerCase(); if (syl.isEmpty()) break;
        int from = -1, k = at;
        for (int c = 0; c < syl.length() && k >= 0; ++c) { k = s.indexOfChar (k, syl[c]); if (k >= 0) { if (from < 0) from = k; ++k; } }
        if (k < 0) { sylAt.push_back ({}); continue; }
        sylAt.push_back ({ from, k }); at = k;
    }
}
static std::vector<Range<int>> wordRanges (const String& s)
{
    std::vector<Range<int>> w; int from = -1, i = 0;
    for (auto c = s.getCharPointer(); ; ++c, ++i)
    {
        const bool gap = c.isEmpty() || c.isWhitespace();
        if (! gap && from < 0) from = i;
        if (gap && from >= 0) { w.push_back ({ from, i }); from = -1; }
        if (c.isEmpty()) return w;
    }
}
void Main::follow (int syl)
{
    Range<int> spelled, typed;
    if (syl >= 0 && syl < (int) sylAt.size() && ! sylAt[(size_t) syl].isEmpty() && textAt == 0 && saysAt == 0)
    {
        spelled = sylAt[(size_t) syl]; const auto words = wordRanges (p.spelling), source = wordRanges (p.text);
        int n = 0; while (n < (int) words.size() && words[(size_t) n].getEnd() <= spelled.getStart()) ++n;
        // one typed word can be several spoken ones, like a number
        if (p.wordCounts.empty()) { if (words.size() == source.size()) typed = source[(size_t) n]; }
        else if (p.wordCounts.size() == source.size() && std::accumulate (p.wordCounts.begin(), p.wordCounts.end(), 0) == (int) words.size())
            for (int i = 0, sum = 0; i < (int) source.size(); ++i) if ((sum += p.wordCounts[(size_t) i]) > n) { typed = source[(size_t) i]; break; }
        if (p.value ("mode") < 1.5f && n < (int) words.size()) spelled = words[(size_t) n];
    }
    says->mark (spelled); text->mark (typed);
}
void Main::readTyped()
{
    if (textAt > 0) { textAt = 0; p.setText (text->getText()); }
    if (saysAt > 0) { saysAt = 0; p.setSpelling (says->getText()); seenSpelling = p.spellingCount; view.say (p.spelling.toStdString()); mapSyllables(); }
}
void Main::timerCallback()
{
    const double ms = Time::getMillisecondCounterHiRes(), now = ms / 1000, dt = jlimit (0.004, 0.1, now - lastTime); lastTime = now;
    const double sr = p.getSampleRate() > 0 ? p.getSampleRate() : 44100;
    if (sr != viewRate) { viewRate = sr; view.start (sr); view.say (p.spelling.toStdString()); mapSyllables(); }
    if ((textAt > 0 && ms > textAt) || (saysAt > 0 && ms > saysAt)) { readTyped(); refresh(); }
    if (seenSpelling != p.spellingCount)          // the reader finished, or a project was opened
    {
        seenSpelling = p.spellingCount; view.say (p.spelling.toStdString()); mapSyllables();
        if (saysAt == 0) says->put (p.spelling);
        if (textAt == 0) text->put (p.text);
        refresh();
    }
    disc->advance (dt, p.place); scopeV->repaint();
    if (tab == 3) pages[3]->getChildComponent (0)->repaint();
    const int syl = p.syllable; if (syl != lastSylNo) { lastSylNo = syl; lastSyl = syl < 0 ? String() : String::fromUTF8 (view.syllable (syl).c_str()); }
    follow (syl);
    if (const auto s = status(); s != lastStatus) { lastStatus = s; repaint (398, 649, 197, 23); }
    if (const bool on = syl >= 0; on != play->lit) { play->lit = on; play->repaint(); }
    if (++ticks % 12 == 0 && (p.patchEdited() != edited || (p.value ("echoSync") > 0.5f) == freeOnly[0]->isVisible())) refresh();
}

PitEditor::PitEditor (PitProcessor& pr) : AudioProcessorEditor (pr), main (pr), p (pr)
{
    addAndMakeVisible (main); setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) Main::W / Main::H); setResizeLimits (420, 473, 1200, 1352);
    const int w = jlimit (420, 1200, p.width); setSize (w, roundToInt (w * (double) Main::H / Main::W));
}
void PitEditor::resized() { main.setTransform (AffineTransform::scale ((float) getWidth() / Main::W, (float) getHeight() / Main::H)); p.width = getWidth(); }
