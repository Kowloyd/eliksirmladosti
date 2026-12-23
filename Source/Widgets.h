#pragma once
#include "Processor.h"

namespace ui
{
namespace col
{
    const juce::Colour bg (0xff111214), panel (0xff1b1d20), panel2 (0xff232629), edge (0xff34383c), line (0xff0a0b0c),
                       text (0xffe6e4de), dim (0xff9a9c9c), faint (0xff5c6063), led (0xffff4a26), amber (0xffffa03a), cyan (0xff4fd0e0), green (0xff6fd46a);
}
juce::Font font (float h, bool bold = false);

// Zajednicko stanje GUI-ja
struct Ctx
{
    Proc& p; int voice = 0, track = 0, step = -1, lane = 0; bool lockMode = false;
    juce::String hint; std::function<void()> changed;            // promjena izbora -> osvjezi sve
    lxr::Step* editStep() { return step >= 0 ? &p.pattern().t[track].s[step] : nullptr; }
    void setVoice (int v) { voice = v; track = v; if (changed) changed(); }
    void setTrack (int t) { track = t; voice = juce::jmin (t, lxr::NV - 1); if (changed) changed(); }
};

// Univerzalna kontrola vezana za jedan parametar: knob / izbor / prekidac / fader
class Cell : public juce::Component
{
  public:
    enum Style { Auto, Mini, Fader, Slim };                      // Mini = bez natpisa, Slim = mali prekidac
    Cell (Ctx&, int param = -1, Style = Auto, juce::String label = {});
    void bind (int param);
    int  param() const { return idx; }
    void refresh();                                              // poziva timer editora
    juce::Colour accent = col::led;
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    void mouseEnter (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    static juce::PopupMenu destMenu (int current, int onlyVoice); // hijerarhijski izbor odredista; rezultat = dest+1
  private:
    enum Kind { Knob, Choice, Toggle };
    Kind kind() const;
    float value() const;                                         // uzima u obzir lock mod
    bool locking() const;
    void set (float norm);
    void openMenu(); void contextMenu(); void knob (juce::Graphics&, juce::Rectangle<float>); void updateHint();
    Ctx& c; int idx = -1; Style style; juce::String label; XParam* par = nullptr;
    float dragV = 0, lastY = 0, lastV = -1, lastM = -1; int lastState = -1; bool dragging = false, hover = false;
};

class Btn : public juce::Component
{
  public:
    Btn (juce::String t, std::function<void()> f, juce::String hint = {}, Ctx* c = nullptr) : text (std::move (t)), help (std::move (hint)), click (std::move (f)), ctx (c) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    juce::String text, help; std::function<void()> click; std::function<bool()> lit; std::function<juce::String()> dynText; juce::Colour accent = col::led; bool momentary = false; std::function<void (bool)> hold; float fs = 11.f;
    void refresh() { bool l = lit && lit(); auto t = dynText ? dynText() : text; if (l != was || t != shown) { was = l; shown = t; repaint(); } }
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); if (hold) hold (true); }
    void mouseUp (const juce::MouseEvent& e) override { down = false; repaint(); if (hold) hold (false); if (click && getLocalBounds().contains (e.getPosition())) click(); }
    void mouseEnter (const juce::MouseEvent&) override { over = true; if (ctx) ctx->hint = help; repaint(); }
    void mouseExit (const juce::MouseEvent&) override { over = false; if (ctx) ctx->hint = {}; repaint(); }
  private:
    Ctx* ctx; bool down = false, over = false, was = false; juce::String shown;
};

// Broj koji se vuce misem (nije host parametar): duzina trake, euclid...
class Drag : public juce::Component
{
  public:
    Drag (juce::String l, int a, int b, std::function<int()> g, std::function<void (int)> s) : label (std::move (l)), lo (a), hi (b), get (std::move (g)), set (std::move (s)) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override { start = get(); }
    void mouseDrag (const juce::MouseEvent& e) override { put (start - e.getDistanceFromDragStartY() / 6 + e.getDistanceFromDragStartX() / 12); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { put (get() + (w.deltaY > 0 ? 1 : -1)); }
    std::function<juce::String (int)> fmt; std::function<bool()> enabled;
    void refresh() { if (get() != last) { last = get(); repaint(); } }
  private:
    void put (int v) { if (enabled && ! enabled()) return; v = juce::jlimit (lo, hi, v); if (v != get()) { set (v); repaint(); } }
    juce::String label; int lo, hi, start = 0, last = -999; std::function<int()> get; std::function<void (int)> set;
};
void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title, juce::Colour accent = col::led);
}
