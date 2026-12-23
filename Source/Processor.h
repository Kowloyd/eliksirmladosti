#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "Engine.h"
#include "Factory.h"
#include "Library.h"

// Jedan parametar iz tabele: normalizovana vrijednost u atomic-u, tekst/opseg iz ParamDef
class XParam final : public juce::RangedAudioParameter
{
  public:
    XParam (int index);
    float getValue() const override { return v.load (std::memory_order_relaxed); }
    void  setValue (float n) override { v.store (juce::jlimit (0.f, 1.f, n), std::memory_order_relaxed); }
    float getDefaultValue() const override { return d.norm (d.def); }
    int   getNumSteps() const override { return d.discrete() ? (int) (d.hi - d.lo) + 1 : juce::AudioProcessor::getDefaultNumParameterSteps(); }
    bool  isDiscrete() const override { return d.discrete(); }
    bool  isBoolean() const override { return d.map == lxr::Map::Bool; }
    juce::String getText (float n, int) const override { return lxr::textFor (idx, d.denorm (n)); }
    float getValueForText (const juce::String&) const override;
    juce::String getLabel() const override { return {}; }
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }
    float real() const { return d.denorm (getValue()); }
    void setReal (float x) { setValueNotifyingHost (d.norm (x)); }
    const int idx; const lxr::ParamDef& d;
  private:
    std::atomic<float> v; juce::NormalisableRange<float> range;
};

class Proc final : public juce::AudioProcessor, private juce::Timer
{
  public:
    Proc(); ~Proc() override;
    const juce::String getName() const override { return "LXR-X"; }
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    void processBlock (juce::AudioBuffer<double>&, juce::MidiBuffer&) override;
    bool supportsDoublePrecisionProcessing() const override { return true; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 4; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    XParam* par (int i) const { return params[(size_t) i]; }
    XParam* par (const juce::String& id) const { int i = lxr::indexOfId (id.toStdString()); return i < 0 ? nullptr : par (i); }
    lxr::Sequencer& seq() { return engine.seq; }
    lxr::Pattern& pattern() { return engine.seq.pat[engine.seq.cur]; }

    // --- kitovi / paterni / projekti
    std::vector<float> kitNorm() const;                       // trenutni kit (sa morfom ako je aktivan)
    void applyKit (const std::vector<float>& norm, const juce::String& name, bool remember = true);
    void loadKitB (const std::vector<float>& norm, const juce::String& name);
    void rememberPattern();
    void reload();                                            // RELOAD: vrati kit i patern na posljednje ucitano
    std::unique_ptr<juce::XmlElement> kitXml (const std::vector<float>&, const juce::String& name, bool exact = false) const;
    std::vector<float> kitFromXml (const juce::XmlElement&) const;
    static std::unique_ptr<juce::XmlElement> patternXml (const lxr::Pattern&);
    static void patternFromXml (const juce::XmlElement&, lxr::Pattern&);
    std::unique_ptr<juce::XmlElement> projectXml() const;
    void projectFromXml (const juce::XmlElement&);

    // --- MIDI learn
    std::atomic<int> learn { -1 }; std::array<std::atomic<int>, 128> cc;
    int ccFor (int param) const { for (int i = 0; i < 128; ++i) if (cc[(size_t) i] == param) return i; return -1; }
    void clearCc (int param) { for (auto& c : cc) if (c == param) c = -1; }
    void touched (int param, float norm, bool down);          // GUI javlja da se knob okrece

    lxr::Engine engine; Library library;
    juce::String kitName { "Nine Warehouse" }, kitBName { "Tar Industrial" };
    float uiScale = 1.f;

  private:
    static BusesProperties buses();
    template <class T> void render (juce::AudioBuffer<T>&, juce::MidiBuffer&);
    void timerCallback() override;
    std::vector<XParam*> params; std::vector<float> norm, kitSnap, savedB; lxr::Pattern patSnap; int patSnapIdx = 0;
    juce::AudioBuffer<float> scratch; int maxBlock = 512;
    std::array<lxr::MidiMsg, 2048> msgs;
    juce::AbstractFifo ccFifo { 512 }; std::array<std::pair<int, float>, 512> ccData; double touchUntil = 0;
    juce::AudioProcessLoadMeasurer load;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Proc)
};
