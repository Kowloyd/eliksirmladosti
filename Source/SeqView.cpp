#include "SeqView.h"
using namespace lxr;
namespace ui
{
static int stepHash (const Step& s) { int h = s.on | (s.vel << 1); for (int k : { (int) s.note, (int) s.prob, (int) s.micro, (int) s.flam, (int) s.ratch, (int) s.cond, (int) s.skip, s.numLocks() }) h = h * 31 + k; return h; }

Grid::Grid (Ctx& x) : c (x)
{
    for (auto& l : last) l = -2;
    for (int t = 0; t < NT; ++t) { addAndMakeVisible (cells.add (new Cell (c, gi (gTMute1 + t), Cell::Slim, "M"))); addAndMakeVisible (cells.add (new Cell (c, gi (gNote1 + t), Cell::Mini))); }
}
void Grid::resized() { for (int t = 0; t < NT; ++t) { cells[t * 2]->setBounds (88, t * RH + 3, 24, RH - 6); cells[t * 2 + 1]->setBounds (188, t * RH + 2, 24, RH - 4); } }
void Grid::refresh()
{
    auto& P = c.p.pattern(); int h = c.p.seq().cur * 7 + c.track * 131 + c.step * 977;
    for (auto& t : P.t) { h = h * 31 + t.len * 64 + t.speed; for (auto& s : t.s) h = h * 33 + stepHash (s); }
    if (h != lastHash) { lastHash = h; repaint(); for (int t = 0; t < NT; ++t) last[t] = c.p.seq().playStep[t]; }
    else for (int t = 0; t < NT; ++t) { int s = c.p.seq().playStep[t]; if (s != last[t]) { for (int k : { s, last[t] }) if (k >= 0) repaint (stepX (k), t * RH, CW, RH); last[t] = s; } }
    for (int t = 0; t < NT; ++t) { float m = c.p.engine.meter[juce::jmin (t, NV - 1)]; if (std::abs (m - mPrev[t]) > .02f) { mPrev[t] = m; repaint (0, t * RH, 10, RH); } }
    for (auto* q : cells) q->refresh();
}
void Grid::paint (juce::Graphics& g)
{
    auto& P = c.p.pattern(); auto clip = g.getClipBounds();
    for (int t = 0; t < NT; ++t)
    {
        const int y = t * RH; if (! clip.intersects (juce::Rectangle<int> (0, y, getWidth(), RH))) continue; auto& T = P.t[t]; const bool sel = t == c.track;
        if (clip.getX() < HEAD)
        {
            g.setColour (sel ? juce::Colour (0xff3a2a24) : col::panel2); g.fillRoundedRectangle (0, (float) y + 1, HEAD - 4, RH - 2, 3);
            g.setColour (col::led.withAlpha (juce::jlimit (.12f, 1.f, .12f + mPrev[t] * 1.6f))); g.fillEllipse (4, (float) y + RH / 2.f - 3, 6, 6);
            g.setColour (sel ? col::led.brighter (.3f) : col::text); g.setFont (font (11.5f, true)); g.drawFittedText (trackNames[t], 14, y, 72, RH, juce::Justification::centredLeft, 1, .7f);
            g.setColour (col::line); g.fillRoundedRectangle (115, (float) y + 4, 30, RH - 8, 2); g.fillRoundedRectangle (148, (float) y + 4, 37, RH - 8, 2);
            g.setColour (col::amber); g.setFont (font (11.5f, true)); g.drawText (juce::String ((int) T.len), 115, y, 30, RH, juce::Justification::centred); g.setColour (T.speed == 5 ? col::dim : col::amber); g.setFont (font (10.5f)); g.drawText (juce::String (chSpeed[std::min<size_t> (T.speed, 11)]), 148, y, 37, RH, juce::Justification::centred);
        }
        for (int i = 0; i < NSTEP; ++i)
        {
            juce::Rectangle<int> q (stepX (i), y, CW, RH); if (! clip.intersects (q)) continue; auto r = q.toFloat().reduced (1.5f, 2.f); auto& s = T.s[i]; const bool in = i < T.len, play = c.p.seq().playStep[t] == i;
            g.setColour (in ? ((i / 4) % 2 ? juce::Colour (0xff2b2e32) : juce::Colour (0xff363a3f)) : juce::Colour (0xff17191b)); g.fillRoundedRectangle (r, 2.5f);
            if (s.on)
            {
                float v = s.vel / 127.f; auto co = col::led.interpolatedWith (col::amber, juce::jlimit (0.f, 1.f, (v - .75f) * 4)).withMultipliedBrightness (.45f + .55f * v).withMultipliedAlpha (in ? 1.f : .25f);
                g.setColour (co.withMultipliedAlpha (.28f)); g.fillRoundedRectangle (r, 2.5f); g.setColour (co); g.fillRoundedRectangle (r.withTop (r.getBottom() - r.getHeight() * s.prob * .01f), 2.5f);
                g.setColour (juce::Colours::black.withAlpha (.8f)); g.setFont (font (10.f, true));
                if (s.ratch > 1) { const int n = s.ratch; for (int k = 0; k < n; ++k) g.fillRect (r.getX() + 3 + k * (r.getWidth() - 6) / n, r.getBottom() - 6, juce::jmax (1.f, (r.getWidth() - 6) / n - 1.2f), 3.f); }
                if (s.cond) g.drawText (s.cond == 10 ? "1" : s.cond == 11 ? "F" : s.cond == 12 ? "!F" : juce::String (chCond[s.cond]), r.toNearestInt().withHeight (13), juce::Justification::centred);
                if (s.flam) g.fillRect (r.getX() + 2, r.getY() + 7, 2.f, 8.f);
                if (s.micro) { g.setColour (juce::Colours::white); g.fillRect (r.getCentreX() - 1 + s.micro * r.getWidth() * .055f, r.getY(), 2.f, 4.f); }
            }
            if (s.numLocks()) { g.setColour (col::cyan); g.fillEllipse (r.getRight() - 6, r.getY() + 1.5f, 4.5f, 4.5f); }
            if (s.skip) { g.setColour (col::dim); g.drawLine (r.getX() + 4, r.getY() + 4, r.getRight() - 4, r.getBottom() - 4, 1.4f); }
            if (play) { g.setColour (juce::Colours::white.withAlpha (s.on ? .55f : .28f)); g.fillRoundedRectangle (r, 2.5f); }
            if (sel && c.step == i) { g.setColour (col::cyan); g.drawRoundedRectangle (r, 2.5f, 1.8f); }
        }
    }
}
void Grid::mouseDown (const juce::MouseEvent& e)
{
    int t = juce::jlimit (0, NT - 1, e.y / RH), i = stepAt (e.x); auto& T = c.p.pattern().t[t]; paintVal = -1; dragTr = t; lenStart = -1;
    if (e.x < HEAD)
    {
        if (e.x >= 113 && e.x < 147) { lenStart = T.len; return; }
        if (e.x >= 147 && e.x < 187) { juce::PopupMenu m; for (int k = 0; k < (int) chSpeed.size(); ++k) m.addItem (k + 1, juce::String (chSpeed[(size_t) k]), true, k == T.speed); int pi = c.p.seq().cur; auto* P = &c.p; m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (148, t * RH, 37, RH))), [P, pi, t] (int r) { if (r > 0) P->seq().pat[pi].t[t].speed = (uint8_t) (r - 1); }); return; }
        c.setTrack (t); if (e.x < 88 && ! e.mods.isPopupMenu()) c.p.engine.trig[t] = 105; return;
    }
    if (i < 0) return; c.track = t; c.voice = juce::jmin (t, NV - 1); c.step = i;
    if (e.mods.isAltDown()) { T.len = (uint8_t) (i + 1); }
    else if (! e.mods.isPopupMenu() && ! e.mods.isShiftDown() && ! c.lockMode) { paintVal = T.s[i].on ? 0 : 1; T.s[i].on = (uint8_t) paintVal; if (paintVal && i >= T.len) T.len = (uint8_t) ((i / 16 + 1) * 16); }   // korak van trake: produzi je do kraja tog takta
    if (c.changed) c.changed();
}
void Grid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragTr < 0) return; auto& T = c.p.pattern().t[dragTr];
    if (lenStart >= 0) { T.len = (uint8_t) juce::jlimit (1, NSTEP, lenStart - e.getDistanceFromDragStartY() / 5 + e.getDistanceFromDragStartX() / 10); return; }
    int i = stepAt (e.x); if (i >= 0 && paintVal >= 0) T.s[i].on = (uint8_t) paintVal;
}
void Grid::mouseUp (const juce::MouseEvent&) { dragTr = -1; }
void Grid::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w)
{
    int t = e.y / RH, i = stepAt (e.x); if (t < 0 || t >= NT || w.deltaY == 0) return; auto& T = c.p.pattern().t[t]; const int d = w.deltaY > 0 ? 1 : -1;
    if (i >= 0) { if (T.s[i].on) T.s[i].vel = (uint8_t) juce::jlimit (1, 127, T.s[i].vel + d * 6); } else if (e.x >= 113 && e.x < 147) T.len = (uint8_t) juce::jlimit (1, NSTEP, T.len + d);
}
void Grid::mouseMove (const juce::MouseEvent& e)
{
    int t = e.y / RH, i = stepAt (e.x); if (t < 0 || t >= NT) return; auto& T = c.p.pattern().t[t];
    if (i >= 0) { auto& s = T.s[i]; c.hint = juce::String (trackNames[t]) + "  korak " + juce::String (i + 1); for (int k = 0; k < Lane::Skip; ++k) c.hint << "   " << Lane::name (k) << " " << Lane::text (k, Lane::get (s, k)); for (auto& l : s.lock) if (int d = l.dest) c.hint << "   LOCK " << juce::String (destName (d)); c.hint << "      klik = ukljuci, desni klik/Shift = izaberi, tockic = velocity, Alt+klik = zadnji korak trake"; }
    else c.hint = e.x < 88 ? "Klik = izaberi traku i odsviraj zvuk" : e.x < 147 ? "Duzina trake 1-64 (vuci) - razlicite duzine = poliritam" : e.x < 187 ? "Brzina trake" : "";
}
// ---------------------------------------------------------------- Lane
const char* Lane::name (int t) { static const char* n[] { "VELOCITY", "PROB", "NOTE", "MICRO", "RATCHET", "FLAM", "COND", "SKIP" }; return n[t]; }
int Lane::get (const Step& s, int t) { switch (t) { case Vel: return s.vel; case Prob: return s.prob; case Note: return s.note; case Micro: return s.micro; case Ratch: return s.ratch; case Flam: return s.flam; case Cond: return s.cond; default: return s.skip; } }
void Lane::put (Step& s, int t, int v) { switch (t) { case Vel: s.vel = (uint8_t) v; break; case Prob: s.prob = (uint8_t) v; break; case Note: s.note = (uint8_t) v; break; case Micro: s.micro = (int8_t) v; break; case Ratch: s.ratch = (uint8_t) v; break; case Flam: s.flam = (uint8_t) v; break; case Cond: s.cond = (uint8_t) v; break; default: s.skip = (uint8_t) v; } }
void Lane::range (int t, int& lo, int& hi, int& d) { static const int r[][3] { { 1, 127, 100 }, { 0, 100, 100 }, { 36, 84, 60 }, { -7, 7, 0 }, { 1, 8, 1 }, { 0, 60, 0 }, { 0, 12, 0 }, { 0, 1, 0 } }; lo = r[t][0]; hi = r[t][1]; d = r[t][2]; }
juce::String Lane::text (int t, int v)
{
    switch (t) { case Prob: return juce::String (v) + "%"; case Note: return v == 60 ? juce::String ("0") : (v > 60 ? "+" : "") + juce::String (v - 60); case Micro: return v == 0 ? juce::String ("0") : (v > 0 ? "+" : "") + juce::String (v) + "/8"; case Ratch: return "x" + juce::String (v); case Flam: return v ? juce::String (v) + "ms" : juce::String ("-"); case Cond: return v == 0 ? juce::String ("-") : juce::String (chCond[(size_t) juce::jlimit (0, 12, v)]); case Skip: return v ? "SKIP" : "-"; default: return juce::String (v); }
}
Lane::Lane (Ctx& x, int f) : c (x), fixed (f) { if (f < 0) for (int i = 0; i < COUNT; ++i) { auto* b = tabs.add (new Btn (name (i), [this, i] { c.lane = i; repaint(); }, "Koju osobinu koraka crtas u ovoj traci", &c)); b->lit = [this, i] { return c.lane == i; }; b->accent = col::amber; addAndMakeVisible (b); } }
void Lane::resized() { int w = (HEAD - 4) / 4; for (int i = 0; i < tabs.size(); ++i) tabs[i]->setBounds ((i % 4) * w, i / 4 * getHeight() / 2, w, getHeight() / 2); }
void Lane::refresh() { int h = type() + c.track * 9 + c.step * 700 + c.p.seq().cur * 99; auto& T = c.p.pattern().t[c.track]; h = h * 31 + T.len; for (auto& s : T.s) h = h * 33 + get (s, type()) * 2 + s.on; if (h != hash) { hash = h; repaint(); } for (auto* t : tabs) t->refresh(); }
void Lane::paint (juce::Graphics& g)
{
    const int t = type(); int lo, hi, d; range (t, lo, hi, d); auto& T = c.p.pattern().t[c.track]; const float H = (float) getHeight() - 14;
    if (fixed >= 0) { g.setColour (col::panel2); g.fillRoundedRectangle (0, 0, HEAD - 4, (float) getHeight(), 3); g.setColour (col::text); g.setFont (font (13, true)); g.drawText (name (t), 10, 0, HEAD - 20, getHeight(), juce::Justification::centredLeft); }
    for (int i = 0; i < NSTEP; ++i)
    {
        auto& s = T.s[i]; int v = get (s, t); juce::Rectangle<float> r ((float) stepX (i) + 1.5f, 0, CW - 3, H); const bool in = i < T.len;
        g.setColour (in ? juce::Colour (0xff1f2224) : juce::Colour (0xff151719)); g.fillRoundedRectangle (r, 2);
        auto co = (s.on ? col::amber : col::faint).withMultipliedAlpha (in ? 1.f : .3f); g.setColour (co); const bool bip = t == Note || t == Micro; float n = (float) (v - lo) / (float) (hi - lo), z = bip ? .5f : 0.f; float y0 = H * (1 - juce::jmax (n, z)), y1 = H * (1 - juce::jmin (n, z)); g.fillRect (r.getX() + 2, y0, r.getWidth() - 4, juce::jmax (2.f, y1 - y0));
        if (i == c.step) { g.setColour (col::cyan); g.drawRoundedRectangle (r.reduced (.5f), 2, 1.2f); }
        g.setColour (v != d ? col::text : col::faint); g.setFont (font (9.5f)); g.drawFittedText (text (t, v), juce::Rectangle<int> (stepX (i) - 1, (int) H, CW + 2, 14), juce::Justification::centred, 1, .6f);
    }
}
void Lane::edit (const juce::MouseEvent& e)
{
    int i = stepAt (e.x); if (i < 0) return; const int t = type(); int lo, hi, d; range (t, lo, hi, d); auto& s = c.p.pattern().t[c.track].s[i]; int v = e.mods.isPopupMenu() ? d : t == Skip ? (e.mouseWasDraggedSinceMouseDown() ? (int) s.skip : 1 - s.skip) : juce::roundToInt ((float) lo + (float) (hi - lo) * juce::jlimit (0.f, 1.f, 1.f - (float) e.y / ((float) getHeight() - 14)));
    put (s, t, v); c.step = i; c.hint = juce::String (trackNames[c.track]) + "  korak " + juce::String (i + 1) + "   " + name (t) + " " + text (t, v); repaint();
}
void Lane::mouseDown (const juce::MouseEvent& e) { edit (e); if (c.changed) c.changed(); }
void Lane::mouseDrag (const juce::MouseEvent& e) { edit (e); }
void Lane::mouseMove (const juce::MouseEvent& e) { int i = stepAt (e.x); if (i >= 0) c.hint = juce::String (trackNames[c.track]) + "  korak " + juce::String (i + 1) + "   " + name (type()) + " " + text (type(), get (c.p.pattern().t[c.track].s[i], type())) + "      vuci preko koraka da nacrtas, desni klik = pocetna vrijednost"; }
// ---------------------------------------------------------------- Slots
void Slots::refresh() { auto& s = c.p.seq(); int h = s.cur * 65 + s.queued + s.songPos * 4099 + c.p.engine.playing * 7; if (isSong) for (auto& q : s.song) h = h * 31 + q; else for (int i = 0; i < NPAT; ++i) h = h * 3 + s.pat[i].empty(); if (h != hash) { hash = h; repaint(); } }
void Slots::paint (juce::Graphics& g)
{
    auto& s = c.p.seq(); const bool songOn = c.p.par (gi (gSong))->getValue() > .5f;
    g.setColour (col::panel2); g.fillRoundedRectangle (0, 1, HEAD - 4, (float) getHeight() - 2, 3); g.setColour (col::text); g.setFont (font (11.5f, true)); g.drawText (isSong ? "SONG  (redoslijed paterna)" : "PATTERN " + juce::String (s.cur + 1) + (s.queued >= 0 ? "  >  " + juce::String (s.queued + 1) : juce::String()) + "   FABRICKI...", 10, 0, HEAD - 16, getHeight(), juce::Justification::centredLeft);
    bool dead = false;
    for (int i = 0; i < 64; ++i)
    {
        juce::Rectangle<float> r ((float) stepX (i) + 1, 1, CW - 2, (float) getHeight() - 2); juce::String t; juce::Colour b (0xff202326), f = col::faint;
        if (isSong) { int v = s.song[i]; t = v >= 0 ? juce::String (v + 1) : v == SONG_END ? "END" : "LOOP"; if (dead) t = {}; else { f = v >= 0 ? col::text : col::amber; b = v >= 0 ? juce::Colour (0xff33373b) : b; } if (songOn && c.p.engine.playing && s.songPos == i && ! dead) { b = col::led; f = juce::Colours::black; } if (v < 0) dead = true; }
        else { t = juce::String (i + 1); if (! s.pat[i].empty()) { b = juce::Colour (0xff3b3f44); f = col::text; } if (s.queued == i) { b = col::amber; f = juce::Colours::black; } if (s.cur == i) { b = col::led; f = juce::Colours::black; } }
        g.setColour (b); g.fillRoundedRectangle (r, 2); g.setColour (f); g.setFont (font (10.5f, true)); g.drawFittedText (t, r.toNearestInt(), juce::Justification::centred, 1, .6f);
    }
}
void Slots::mouseDown (const juce::MouseEvent& e)
{
    int i = stepAt (e.x); auto& s = c.p.seq(); if (i < 0) { if (headClick) headClick(); return; }
    if (! isSong) { s.queued = i; if (c.changed) c.changed(); return; }
    juce::PopupMenu m; m.addItem (1000, "END"); m.addItem (1001, "LOOP"); m.addSeparator(); m.addItem (1002, "Umetni slot"); m.addItem (1003, "Obrisi slot"); m.addSeparator();
    for (int b = 0; b < 4; ++b) { juce::PopupMenu q; for (int k = 0; k < 16; ++k) q.addItem (b * 16 + k + 1, "Pattern " + juce::String (b * 16 + k + 1) + (s.pat[b * 16 + k].empty() ? "  (prazan)" : ""), true, s.song[i] == b * 16 + k); m.addSubMenu (juce::String (b * 16 + 1) + "-" + juce::String (b * 16 + 16), q); }
    auto* P = &c.p; m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (stepX (i), 0, CW, getHeight()))), [P, i] (int r) { if (r <= 0) return; auto& S = P->seq().song; if (r == 1002) { for (int k = NSONG - 1; k > i; --k) S[k] = (int16_t) S[k - 1]; } else if (r == 1003) { for (int k = i; k < NSONG - 1; ++k) S[k] = (int16_t) S[k + 1]; S[NSONG - 1] = (int16_t) SONG_END; } else S[i] = (int16_t) (r == 1000 ? SONG_END : r == 1001 ? SONG_LOOP : r - 1); });
}
void Slots::mouseWheelMove (const juce::MouseEvent& e, const juce::MouseWheelDetails& w) { int i = stepAt (e.x); if (! isSong || i < 0 || w.deltaY == 0) return; auto& q = c.p.seq().song[i]; q = (int16_t) juce::jlimit (-2, NPAT - 1, q + (w.deltaY > 0 ? 1 : -1)); }
void Slots::mouseMove (const juce::MouseEvent& e) { c.hint = stepAt (e.x) < 0 ? (isSong ? "" : "Klik = ucitaj fabricki patern u ovaj slot") : isSong ? "Klik = izaberi patern / END / LOOP za ovo mjesto u pjesmi; tockic = brzo mijenjanje. Ukljuci SONG gore da svira redom." : "Klik = predji na patern (ako svira, mijenja se na kraju tekuceg)"; }
}
