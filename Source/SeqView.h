#pragma once
#include "Widgets.h"
namespace ui
{
constexpr int HEAD = 216, CW = 24, GAP = 8;                      // zaglavlje trake, sirina koraka, razmak izmedju taktova
inline int stepX (int i) { return HEAD + i * CW + (i / 16) * GAP; }
inline int stepAt (int x) { for (int i = 0; i < 64; ++i) if (x >= stepX (i) && x < stepX (i) + CW) return i; return -1; }

// Svih 7 x 64 koraka odjednom
class Grid : public juce::Component
{
  public:
    explicit Grid (Ctx& x); void refresh(); void paint (juce::Graphics&) override; void resized() override;
    void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseUp (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { c.hint = {}; } void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override;
    static constexpr int RH = 28;
  private:
    Ctx& c; int last[lxr::NT], paintVal = -1, dragTr = -1, lenStart = -1, lastHash = 0; juce::OwnedArray<Cell> cells; float mPrev[lxr::NT] {};
};
// Traka sa stupcima za jednu osobinu koraka izabrane trake
class Lane : public juce::Component
{
  public:
    enum { Vel, Prob, Note, Micro, Ratch, Flam, Cond, Skip, COUNT };
    Lane (Ctx& x, int fixed = -1); void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseDrag (const juce::MouseEvent&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { c.hint = {}; } void resized() override; void refresh();
    static const char* name (int); static int get (const lxr::Step&, int); static void put (lxr::Step&, int, int); static void range (int, int& lo, int& hi, int& def); static juce::String text (int, int);
  private:
    int type() const { return fixed >= 0 ? fixed : c.lane; } void edit (const juce::MouseEvent&); Ctx& c; int fixed, hash = 0; juce::OwnedArray<Btn> tabs;
};
class Slots : public juce::Component                              // paterni ili song
{
  public:
    Slots (Ctx& x, bool song) : c (x), isSong (song) {} void paint (juce::Graphics&) override; void mouseDown (const juce::MouseEvent&) override; void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails&) override; void mouseMove (const juce::MouseEvent&) override; void mouseExit (const juce::MouseEvent&) override { c.hint = {}; } void refresh();
    std::function<void()> headClick;
  private:
    Ctx& c; bool isSong; int hash = 0;
};
}
