#pragma once
#include "SeqView.h"
#include <complex>

// Crta talas/filter/envelope izabranog glasa
class Display : public juce::Component
{
  public:
    enum Mode { EnvD, FiltD, ScopeD, LfoD }; Display (ui::Ctx& x, Mode m, int l = 0) : c (x), mode (m), lfo (l) { setInterceptsMouseClicks (false, false); }
    void paint (juce::Graphics&) override; void refresh();
  private: ui::Ctx& c; Mode mode; int lfo; float sum = -1;
};

// Prozor biblioteke (kitovi / paterni / projekti)
class Browser : public juce::Component, private juce::ListBoxModel
{
  public:
    explicit Browser (ui::Ctx&); void open (Library::Kind); void paint (juce::Graphics&) override; void resized() override; void visibilityChanged() override {}
    void saveAsPrompt(); void quickSave();
    std::function<void()> onClose;
  private:
    int getNumRows() override { return (int) shown.size(); } void paintListBoxItem (int, juce::Graphics&, int, int, bool) override; void listBoxItemDoubleClicked (int, const juce::MouseEvent&) override { load (false); }
    void refill(); void load (bool asB); const Library::Item* sel() const; std::unique_ptr<juce::XmlElement> currentXml(); std::unique_ptr<juce::XmlElement> itemXml (const Library::Item&); void ask (const juce::String& title, const juce::String& name, const juce::String& cat, std::function<void (juce::String, juce::String)>); void info (const juce::String&);
    ui::Ctx& c; Library::Kind kind = Library::Kits; std::vector<Library::Item> all, shown; juce::ListBox list; juce::TextEditor search; juce::ComboBox cat; juce::OwnedArray<ui::Btn> btns; std::unique_ptr<juce::FileChooser> chooser; std::unique_ptr<juce::AlertWindow> dlg; juce::String msg;
};

class Panel : public juce::Component        // cijeli GUI u fiksnoj rezoluciji 1800 x 1150
{
  public:
    explicit Panel (Proc&); void paint (juce::Graphics&) override; void resized() override; void refresh(); void rebuildVoice();
    static constexpr int W = 1800, H = 1150; ui::Ctx c; std::function<void (float)> setScale; void showView (int);   // 0 = glavni, 1 = MOD, 2 = SEQ
    Browser browser;
  private:
    struct Section { juce::Rectangle<int> r; juce::String title; };
    ui::Cell* cell (juce::Rectangle<int>, int param, ui::Cell::Style = ui::Cell::Auto, juce::String label = {}, juce::Component* parent = nullptr);
    ui::Btn* btn (juce::Rectangle<int>, juce::String, std::function<void()>, juce::String hint = {}, juce::Component* parent = nullptr);
    void buildTop(); void buildMixer(); void buildPerform(); void buildRight(); void buildSeq(); void buildModView(); void buildSeqView(); void nextKit (int); void patternMenu();
    Proc& p; juce::OwnedArray<ui::Cell> cells; juce::OwnedArray<ui::Btn> btns; juce::OwnedArray<ui::Drag> drags; juce::OwnedArray<Display> displays; juce::OwnedArray<ui::Cell> voiceCells; std::vector<Section> voiceSec, fixedSec;
    ui::Grid grid; ui::Lane lane; ui::Slots pats, song; juce::OwnedArray<ui::Lane> lanes; juce::Component modView, seqView, synth; juce::Image back;
    std::vector<float> voiceClip; int clipEng = 0; lxr::Track trkClip; lxr::Pattern patClip; lxr::Step stepClip; int eHits = 5, eRot = 0; juce::Random rnd; float mL = 0, mR = 0; int midiLed = 0; juce::String lastHint; int lastVoice = -1;
};

class Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
  public: explicit Editor (Proc&); ~Editor() override { stopTimer(); } void resized() override; void paint (juce::Graphics& g) override { g.fillAll (ui::col::bg); } Panel panel;
  private: void timerCallback() override { panel.refresh(); } Proc& p;
};
