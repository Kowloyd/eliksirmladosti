#include "Widgets.h"
using namespace lxr;

namespace ui
{
juce::Font font (float h, bool bold)
{
   #if JUCE_WINDOWS
    static const juce::String face ("Segoe UI");
   #elif JUCE_MAC
    static const juce::String face ("Helvetica Neue");
   #else
    static const juce::String face (juce::Font::getDefaultSansSerifFontName());
   #endif
    return juce::Font (juce::FontOptions (face, h, bold ? juce::Font::bold : juce::Font::plain));
}
void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title, juce::Colour accent)
{
    auto f = r.toFloat(); g.setGradientFill ({ col::panel2, f.getX(), f.getY(), col::panel, f.getX(), f.getBottom(), false }); g.fillRoundedRectangle (f, 3.f);
    g.setColour (col::edge); g.drawRoundedRectangle (f.reduced (.5f), 3.f, 1.f);
    if (title.isEmpty()) return;
    g.setColour (accent); g.fillRect (r.getX() + 7, r.getY() + 6, 3, 9);
    g.setColour (col::text); g.setFont (font (12.f, true)); g.drawText (title, r.getX() + 15, r.getY() + 2, r.getWidth() - 20, 17, juce::Justification::centredLeft);
}

// ---------------------------------------------------------------- Cell
Cell::Cell (Ctx& x, int p, Style s, juce::String l) : c (x), style (s), label (std::move (l)) { bind (p); }
void Cell::bind (int p)
{
    if (dragging && par) { par->endChangeGesture(); c.p.touched (idx, 0, false); dragging = false; }
    idx = p; par = p >= 0 ? c.p.par (p) : nullptr; setVisible (par != nullptr); lastV = lastM = -1; lastState = -1;
    if (par) { setTitle (juce::String (par->d.name)); setMouseCursor (kind() == Knob ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor); }
    repaint();
}
Cell::Kind Cell::kind() const
{
    switch (par->d.map) { case Map::Choice: case Map::Dest: case Map::LocalDest: return Choice; case Map::Bool: return Toggle; default: return Knob; }
}
bool Cell::locking() const { return c.lockMode && c.step >= 0 && par && par->d.kit; }
float Cell::value() const { float v = par->getValue(); if (locking()) return c.editStep()->getLock (idx + 1, v); return v; }
void Cell::set (float n)
{
    n = juce::jlimit (0.f, 1.f, n); if (par->d.discrete()) n = par->d.norm (par->d.denorm (n));
    if (locking()) { c.editStep()->setLock (idx + 1, n); c.editStep()->on = (uint8_t) 1; }
    else { if (dragging) par->setValueNotifyingHost (n); else { par->beginChangeGesture(); par->setValueNotifyingHost (n); par->endChangeGesture(); } }
    if (dragging) c.p.touched (idx, n, true);
    updateHint(); repaint();
}
void Cell::updateHint()
{
    if (! par) return; juce::String s (par->d.name); s << ":  " << juce::String (textFor (idx, par->d.denorm (value())));
    if (locking()) s << "   [LOCK korak " << (c.step + 1) << "]";
    if (int q = c.p.ccFor (idx); q >= 0) s << "   |  MIDI CC " << q;
    s << (kind() == Knob ? "      vuci gore/dolje, Shift = fino, dupli klik = pocetna vrijednost, desni klik = meni" : "      klik = izbor, tockic = sljedeci, desni klik = meni"); c.hint = s;
}
void Cell::refresh()
{
    if (! par || ! isShowing()) return;
    float v = value(), m = par->d.modulatable() ? (float) c.p.engine.eff[(size_t) idx] : v;
    int st = (locking() ? 1 : 0) + (c.p.learn == idx ? 2 : 0) + (locking() && c.editStep()->getLock (idx + 1, -1) >= 0 ? 4 : 0);
    if (std::abs (v - lastV) > 1e-5f || std::abs (m - lastM) > .003f || st != lastState) { lastV = v; lastM = m; lastState = st; repaint(); }
}
void Cell::knob (juce::Graphics& g, juce::Rectangle<float> r)
{
    float d = juce::jmin (r.getWidth(), r.getHeight()); auto b = r.withSizeKeepingCentre (d, d); auto ce = b.getCentre(); const float a0 = -2.35f, a1 = 2.35f, v = value(), R = d * .5f;
    const bool bip = par->d.lo < 0 && par->d.hi > 0 && par->d.unit != "dB"; const float z = bip ? par->d.norm (0) : 0.f;
    const bool lk = locking() && c.editStep()->getLock (idx + 1, -1) >= 0; const auto ac = lk ? col::cyan : accent;
    juce::Path tr, on; tr.addCentredArc (ce.x, ce.y, R - 1.5f, R - 1.5f, 0, a0, a1, true); g.setColour (col::line); g.strokePath (tr, juce::PathStrokeType (3.f));
    on.addCentredArc (ce.x, ce.y, R - 1.5f, R - 1.5f, 0, a0 + (a1 - a0) * juce::jmin (z, v), a0 + (a1 - a0) * juce::jmax (z, v), true); g.setColour (ac); g.strokePath (on, juce::PathStrokeType (2.4f));
    auto k = b.reduced (d * .13f); g.setGradientFill ({ juce::Colour (0xff4a4e52), k.getX(), k.getY(), juce::Colour (0xff1d1f21), k.getX(), k.getBottom(), false }); g.fillEllipse (k);
    g.setColour (juce::Colour (0xff0c0d0e)); g.drawEllipse (k, 1.f);
    auto t = k.reduced (d * .07f); g.setGradientFill ({ juce::Colour (0xff2a2d30), t.getX(), t.getY(), juce::Colour (0xff383c40), t.getX(), t.getBottom(), false }); g.fillEllipse (t);
    float a = a0 + (a1 - a0) * v; juce::Line<float> l (ce.getPointOnCircumference (R * .28f, a), ce.getPointOnCircumference (R * .70f, a)); g.setColour (col::text); g.drawLine (l, d > 30 ? 2.4f : 1.8f);
    if (par->d.modulatable() && ! locking()) { float m = c.p.engine.eff[(size_t) idx]; if (std::abs (m - v) > .004f) { auto q = ce.getPointOnCircumference (R - 1.5f, a0 + (a1 - a0) * m); g.setColour (col::cyan); g.fillEllipse (q.x - 2.4f, q.y - 2.4f, 4.8f, 4.8f); } }
}
void Cell::paint (juce::Graphics& g)
{
    if (! par) return; auto r = getLocalBounds().toFloat(); const auto txt = juce::String (textFor (idx, par->d.denorm (value()))); const auto lb = label.isNotEmpty() ? label : juce::String (par->d.label);
    const bool lk = locking() && c.editStep()->getLock (idx + 1, -1) >= 0;
    if (c.p.learn == idx) { g.setColour (col::amber.withAlpha (.25f)); g.fillRoundedRectangle (r, 3); }
    auto label1 = [&] (const juce::String& s, juce::Rectangle<float> q, juce::Colour co, float h, bool b = false) { g.setColour (co); g.setFont (font (h, b)); g.drawFittedText (s, q.toNearestInt(), juce::Justification::centred, 1, .65f); };
    const auto kd = kind();
    if (style == Fader)
    {
        float v = value(), w = 7, x = r.getCentreX() - w / 2; auto t = juce::Rectangle<float> (x, 8, w, r.getHeight() - 16); g.setColour (col::line); g.fillRoundedRectangle (t, 3);
        g.setColour (col::faint); for (float db : { 6.f, 0.f, -6.f, -12.f, -24.f, -40.f }) { float y = t.getBottom() - t.getHeight() * par->d.norm (db); g.drawHorizontalLine ((int) y, x - 9, x - 3); g.drawHorizontalLine ((int) y, x + w + 3, x + w + 9); }
        float y = t.getBottom() - t.getHeight() * v; g.setColour ((lk ? col::cyan : accent).withAlpha (.75f)); g.fillRoundedRectangle (t.withTop (y), 3);
        auto h = juce::Rectangle<float> (r.getCentreX() - 14, y - 9, 28, 18); g.setGradientFill ({ juce::Colour (0xffa9adb0), h.getX(), h.getY(), juce::Colour (0xff54585b), h.getX(), h.getBottom(), false }); g.fillRoundedRectangle (h, 2); g.setColour (juce::Colours::black); g.drawRoundedRectangle (h, 2, 1); g.fillRect (h.withSizeKeepingCentre (28, 2)); return;
    }
    if (kd == Knob)
    {
        if (style == Mini) { knob (g, r.reduced (1)); return; }
        auto top = r.removeFromTop (13), bot = r.removeFromBottom (13); label1 (lb, top, hover ? col::text : col::dim, 10.5f, true); knob (g, r.reduced (1)); label1 (txt, bot, lk ? col::cyan : col::text, 10.5f); return;
    }
    if (kd == Toggle)
    {
        bool on = value() > .5f; auto b = r;
        if (style == Auto) { label1 (lb, b.removeFromTop (13), hover ? col::text : col::dim, 10.5f, true); b = b.withSizeKeepingCentre (juce::jmin (36.f, b.getWidth() - 4), 22); } else b = b.reduced (1);
        g.setColour (on ? accent : juce::Colour (0xff2a2d30)); g.fillRoundedRectangle (b, 3); g.setColour (on ? accent.brighter (.4f) : col::edge); g.drawRoundedRectangle (b.reduced (.5f), 3, 1);
        label1 (style == Auto ? (on ? "ON" : "OFF") : lb, b, on ? juce::Colours::black : col::dim, 10.5f, true); return;
    }
    auto b = r; if (style == Auto) { label1 (lb, b.removeFromTop (13), hover ? col::text : col::dim, 10.5f, true); b = b.withSizeKeepingCentre (b.getWidth() - 4, 24); } else b = b.reduced (1);
    g.setColour (col::line); g.fillRoundedRectangle (b, 3); g.setColour (lk ? col::cyan : hover ? col::dim : col::edge); g.drawRoundedRectangle (b.reduced (.5f), 3, 1);
    const bool off = (par->d.map == Map::Dest || par->d.map == Map::LocalDest || par->d.group == "MATRIX") && par->real() < .5f;
    label1 (txt, b.reduced (3, 0), off ? col::faint : lk ? col::cyan : col::amber, 11.f);
}
void Cell::mouseEnter (const juce::MouseEvent&) { hover = true; updateHint(); repaint(); }
void Cell::mouseExit (const juce::MouseEvent&)  { hover = false; if (! dragging) c.hint = {}; repaint(); }
void Cell::mouseDown (const juce::MouseEvent& e)
{
    if (! par) return; if (e.mods.isPopupMenu()) { contextMenu(); return; }
    if (kind() == Toggle) { set (value() > .5f ? 0.f : 1.f); return; }
    if (kind() == Choice) { openMenu(); return; }
    dragV = value(); lastY = e.position.y; dragging = true; if (! locking()) par->beginChangeGesture(); c.p.touched (idx, dragV, true);
}
void Cell::mouseDrag (const juce::MouseEvent& e)
{
    if (! dragging) return; const float range = style == Fader ? (float) getHeight() - 16 : 170.f;
    const float full = e.mods.isShiftDown() ? range * 8 : range;
    dragV = juce::jlimit (0.f, 1.f, dragV + (lastY - e.position.y) / full); lastY = e.position.y; set (dragV);
}
void Cell::mouseUp (const juce::MouseEvent&) { if (dragging) { dragging = false; if (! locking()) par->endChangeGesture(); c.p.touched (idx, dragV, false); } }
void Cell::mouseDoubleClick (const juce::MouseEvent& e) { if (par && kind() == Knob && ! e.mods.isPopupMenu()) { if (locking()) { c.editStep()->clearLock (idx + 1); repaint(); } else { set (par->getDefaultValue()); dragV = value(); } } }
void Cell::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    if (! par || w.deltaY == 0) return; const float s = w.deltaY > 0 ? 1.f : -1.f;
    if (kind() == Choice && par->d.map == Map::Choice) set (value() - s / (par->d.hi - par->d.lo)); else if (kind() == Knob) set (value() + (par->d.map == Map::Int ? s / (par->d.hi - par->d.lo) : s * (e.mods.isShiftDown() ? .002f : .015f)));
}
juce::PopupMenu Cell::destMenu (int cur, int only)
{
    juce::PopupMenu m; m.addItem (1, "Off", true, cur == 0);
    auto fill = [&] (juce::PopupMenu& dst, int a, int b, bool strip)
    {
        juce::String grp; juce::PopupMenu sub; bool subTick = false;
        auto flush = [&] { if (sub.getNumItems()) dst.addSubMenu (grp, sub, true, nullptr, subTick); sub.clear(); subTick = false; };
        for (int i = a; i < b; ++i) { auto& d = defs()[(size_t) i]; if (! d.modulatable()) continue; if (juce::String (d.group) != grp) { flush(); grp = d.group; } juce::String n (d.name); if (strip) n = n.substring ((int) std::strlen (voiceNames[i / VP_N]) + 1); sub.addItem (i + 2, n, true, cur == i + 1); subTick |= cur == i + 1; } flush();
    };
    if (only >= 0) { fill (m, vi (only, 0), vi (only + 1, 0), true); return m; }
    for (int v = 0; v < NV; ++v) { juce::PopupMenu s; fill (s, vi (v, 0), vi (v + 1, 0), true); m.addSubMenu (voiceNames[v], s, true, nullptr, cur > vi (v, 0) && cur <= vi (v + 1, 0)); }
    juce::PopupMenu f; fill (f, G0, L0, false); m.addSubMenu ("FX / Master", f, true, nullptr, cur > G0 && cur <= L0);
    juce::PopupMenu l; for (int i = 0; i < NLFO; ++i) { juce::PopupMenu q; for (int k = 0; k < LP_N; ++k) { int j = li (i, k); if (defs()[(size_t) j].modulatable()) q.addItem (j + 2, juce::String (defs()[(size_t) j].name), true, cur == j + 1); } l.addSubMenu ("LFO " + juce::String (i + 1), q); } m.addSubMenu ("LFO", l);
    return m;
}
void Cell::openMenu()
{
    juce::PopupMenu m; const int cur = (int) std::lround (par->d.denorm (value())); const int voice = idx / VP_N;
    juce::Component::SafePointer<Cell> sp (this); const int bound = idx;
    if (par->d.map == Map::Dest) m = destMenu (cur, -1);
    else if (par->d.map == Map::LocalDest) m = destMenu (cur > 0 ? vi (voice, cur - 1) + 1 : 0, voice);
    else for (int i = 0; i < (int) par->d.choices->size(); ++i) m.addItem (i + 1, juce::String ((*par->d.choices)[(size_t) i]), true, i == cur);
    const bool local = par->d.map == Map::LocalDest;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (getWidth()), [sp, bound, local, voice] (int r) { if (r <= 0 || ! sp || sp->idx != bound) return; float v = (float) (r - 1); if (local && r > 1) v = (float) (r - 1 - vi (voice, 0)); sp->set (sp->par->d.norm (v)); });
}
void Cell::contextMenu()
{
    juce::PopupMenu m; m.addSectionHeader (juce::String (par->d.name)); m.addItem (1, "Vrati na pocetnu vrijednost"); m.addItem (2, c.p.learn == idx ? "Otkazi MIDI learn" : "MIDI learn (pomjeri kontroler)");
    if (int q = c.p.ccFor (idx); q >= 0) m.addItem (3, "Obrisi MIDI CC " + juce::String (q));
    if (par->d.modulatable()) { juce::PopupMenu l; for (int i = 0; i < NLFO; ++i) { int d = (int) c.p.par (li (i, lDest))->real(); l.addItem (10 + i, "LFO " + juce::String (i + 1) + (d > 0 ? "  (sada: " + juce::String (destName (d)) + ")" : juce::String()), true, d == idx + 1); } m.addSubMenu ("Modulisi sa LFO", l); }
    if (par->d.kit && c.step >= 0) { const bool has = c.editStep()->getLock (idx + 1, -1) >= 0; m.addSeparator(); m.addItem (20, "Zakljucaj trenutnu vrijednost na korak " + juce::String (c.step + 1)); if (has) m.addItem (21, "Skini lock sa koraka " + juce::String (c.step + 1)); }
    juce::Component::SafePointer<Cell> sp (this); const int bound = idx;
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this), [sp, bound] (int r)
    {
        if (r <= 0 || ! sp || sp->idx != bound) return; auto& s = *sp; auto& P = s.c.p;
        if (r == 1) s.set (s.par->getDefaultValue()); else if (r == 2) P.learn = P.learn == bound ? -1 : bound; else if (r == 3) P.clearCc (bound);
        else if (r >= 10 && r < 16) { int l = r - 10; P.par (li (l, lDest))->setReal ((float) (bound + 1)); if (std::abs (P.par (li (l, lDepth))->real()) < 1) P.par (li (l, lDepth))->setReal (25); }
        else if (r == 20 && s.c.step >= 0) { s.c.editStep()->setLock (bound + 1, s.par->getValue()); s.c.editStep()->on = (uint8_t) 1; if (s.c.changed) s.c.changed(); }
        else if (r == 21 && s.c.step >= 0) { s.c.editStep()->clearLock (bound + 1); if (s.c.changed) s.c.changed(); }
        s.repaint();
    });
}
// ---------------------------------------------------------------- Btn / Drag
void Btn::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1); const bool on = (lit && lit()) || down; g.setColour (on ? accent : over ? juce::Colour (0xff383c40) : juce::Colour (0xff2a2d30)); g.fillRoundedRectangle (r, 3); g.setColour (on ? accent.brighter (.3f) : col::edge); g.drawRoundedRectangle (r.reduced (.5f), 3, 1);
    g.setColour (on ? juce::Colours::black : col::text); g.setFont (font (fs, true)); g.drawFittedText (dynText ? dynText() : text, getLocalBounds().reduced (3, 0), juce::Justification::centred, 1, .7f);
}
void Drag::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (1); g.setColour (col::line); g.fillRoundedRectangle (r, 3); g.setColour (col::edge); g.drawRoundedRectangle (r.reduced (.5f), 3, 1);
    g.setFont (font (10.5f, true)); g.setColour (col::dim); auto b = getLocalBounds().reduced (5, 0); g.drawText (label, b, juce::Justification::centredLeft); g.setColour (col::amber); g.setFont (font (12.f, true)); g.drawText (enabled && ! enabled() ? juce::String ("-") : fmt ? fmt (get()) : juce::String (get()), b, juce::Justification::centredRight);
}
}
