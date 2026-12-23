// Testira plugin sloj i GUI: stanje, kitovi, poklapanje kontrola, snimci ekrana. ./gui_test <folder>
#include "../Source/Editor.h"
#include <iostream>
#include <dlfcn.h>
#include <clocale>
#include <set>
namespace juce::detail { bool dispatchNextMessageOnSystemQueue (bool); }   // Linux: rucno pokretanje petlje poruka
static void dispatch (int ms) { auto e = juce::Time::getMillisecondCounter() + (juce::uint32) ms; while (juce::Time::getMillisecondCounter() < e) if (! juce::detail::dispatchNextMessageOnSystemQueue (true)) juce::Thread::sleep (1); }
using namespace lxr;
static int fails = 0; 
#define CHECK(c, m) do { if (! (c)) { ++fails; std::cout << "FAIL " #c "  " << m << "\n"; } } while (0)
static void shot (juce::Component& c, const juce::File& f) { auto i = c.createComponentSnapshot (c.getLocalBounds()); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (i, o); }
static void collect (juce::Component& c, std::vector<ui::Cell*>& v) { for (auto* k : c.getChildren()) { if (auto* q = dynamic_cast<ui::Cell*> (k)) if (q->param() >= 0) v.push_back (q); collect (*k, v); } }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    // Xvfb nema window manager, pa neki _NET atomi ne postoje - ignorisi te X greske
    if (auto* lib = dlopen ("libX11.so.6", RTLD_NOW)) if (auto f = (void* (*) (int (*) (void*, void*))) dlsym (lib, "XSetErrorHandler")) f ([] (void*, void*) { return 0; });
    juce::File dir (argc > 1 ? juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]) : juce::File::getCurrentWorkingDirectory());
    setlocale (LC_ALL, "de_DE.UTF-8"); { double t = std::atof ("0.5"); std::cout << "locale zarez aktivan: " << (t != 0.5) << "\n"; }
    Proc p; p.setPlayConfigDetails (0, 2, 48000, 512); p.prepareToPlay (48000, 512); juce::AudioBuffer<float> b (2, 512); juce::MidiBuffer m; float pk = 0;
    auto run = [&] (int n) { pk = 0; for (int i = 0; i < n; ++i) { b.clear(); p.processBlock (b, m); m.clear(); pk = std::max (pk, b.getMagnitude (0, 512)); } };
    int np = 0; for (auto* q : p.getParameters()) { ++np; float n = q->getValue(); auto t = q->getText (n, 64); float back = q->getValueForText (t); auto* x = static_cast<XParam*> (q); if (std::abs (back - n) > .03f) { CHECK (false, x->d.id << " tekst '" << t << "' " << n << " -> " << back); } } std::cout << "parametara: " << np << "\n";
    // stanje: sacuvaj, izmijeni sve, vrati, uporedi
    p.par ("lfo2_dest")->setReal ((float) indexOfId ("v3_fiFreq") + 1); p.par ("v2_meDest")->setReal ((float) fiRes + 1); p.pattern().t[2].s[7].setLock (indexOfId ("v3_dsFold") + 1, .4f); p.pattern().t[2].s[7].micro = (int8_t) -3; p.cc[20] = indexOfId ("v1_fiFreq"); p.seq().song[0] = (int16_t) 4; p.seq().song[1] = (int16_t) SONG_LOOP;
    juce::MemoryBlock st; p.getStateInformation (st); std::vector<float> v0; for (auto* q : p.getParameters()) v0.push_back (q->getValue());
    juce::Random r (3); for (auto* q : p.getParameters()) q->setValueNotifyingHost (r.nextFloat()); p.pattern() = Pattern(); p.cc[20] = -1; p.seq().song[0] = (int16_t) 0; p.setStateInformation (st.getData(), (int) st.getSize());
    for (size_t i = 0; i < v0.size(); ++i) CHECK (std::abs (v0[i] - p.getParameters()[(int) i]->getValue()) < 1e-4f, "stanje " << static_cast<XParam*> (p.getParameters()[(int) i])->d.id);
    CHECK (p.pattern().t[2].s[7].numLocks() == 1 && p.pattern().t[2].s[7].micro == -3, "korak"); CHECK (p.cc[20] == indexOfId ("v1_fiFreq"), "cc"); CHECK (p.seq().song[0] == 4 && p.seq().song[1] == SONG_LOOP, "song"); std::cout << "stanje: " << st.getSize() << " B\n";
    { juce::MemoryBlock s2; p.getStateInformation (s2); CHECK (s2 == st, "stanje nije identicno poslije ucitavanja"); }
    p.setStateInformation ("smece", 5);
    p.par ("lfo2_dest")->setReal (0); p.par ("v2_meDest")->setReal (0);
    // kit XML u krug
    { auto n = p.kitNorm(); auto x = p.kitXml (n, "t"); auto n2 = p.kitFromXml (*x); double d = 0; for (int i = 0; i < TOTAL; ++i) if (defs()[(size_t) i].exists && defs()[(size_t) i].kit) d = std::max (d, (double) std::abs (n[(size_t) i] - n2[(size_t) i])); CHECK (d < 1e-3, "kit xml " << d); }
    // MIDI nota + learn
    p.par ("play")->setReal (0); run (200); m.addEvent (juce::MidiMessage::noteOn (10, 36, (juce::uint8) 120), 10); run (40); CHECK (pk > .1f, "MIDI nota tiho " << pk);
    p.learn = indexOfId ("v1_fiRes"); m.addEvent (juce::MidiMessage::controllerEvent (1, 74, 64), 0); run (1); CHECK (p.cc[74] == indexOfId ("v1_fiRes") && p.learn == -1, "learn"); dispatch (120); CHECK (std::abs (p.par ("v1_fiRes")->getValue() - 64 / 127.f) < .01f, "cc vrijednost"); p.par ("v1_fiRes")->setReal (0);
    // double
    { juce::AudioBuffer<double> d (2, 512); m.addEvent (juce::MidiMessage::noteOn (10, 38, (juce::uint8) 120), 0); p.processBlock (d, m); m.clear(); CHECK (d.getMagnitude (0, 512) > .01, "double"); }
    // GUI
    Editor e (p); e.panel.setScale (1.f); e.addToDesktop (0); e.setVisible (true); p.par ("play")->setReal (1); p.seq().queued = 3; auto pump = [&] (int n) { for (int i = 0; i < n; ++i) { run (3); dispatch (20); } };
    const char* nm[] { "drum1", "drum2", "drum3", "snare", "clap", "hihat" }; int total = 0;
    for (int v = 0; v < NV; ++v)
    {
        e.panel.c.setVoice (v); pump (6); if (v == 0 || v == 3 || v == 5) shot (e, dir.getChildFile (juce::String ("gui_") + nm[v] + ".png"));
        std::vector<ui::Cell*> cs; collect (e.panel, cs); std::vector<juce::Rectangle<int>> rs; std::set<int> have; total = 0;
        for (auto* q : cs) { have.insert (q->param()); if (! q->isShowing()) continue; ++total; rs.push_back (e.panel.getLocalArea (q, q->getLocalBounds())); CHECK (e.panel.getLocalBounds().contains (rs.back()), "van ekrana " << defs()[(size_t) q->param()].id); }
        for (size_t i = 0; i < rs.size(); ++i) for (size_t j = i + 1; j < rs.size(); ++j) CHECK (! rs[i].intersects (rs[j]), "preklapanje glas " << v << " " << rs[i].toString() << " / " << rs[j].toString());
        for (int q = 0; q < VP_N; ++q) if (defs()[(size_t) vi (v, q)].exists) CHECK (have.count (vi (v, q)), "nema kontrole " << defs()[(size_t) vi (v, q)].id);
        for (int i = G0; i < TOTAL; ++i) if (defs()[(size_t) i].exists && i != gi (gPlay) && i != gi (gFill)) CHECK (have.count (i), "nema kontrole " << defs()[(size_t) i].id);
    }
    std::cout << "kontrola vidljivih odjednom: " << total << "\n";
    // --- misem: knob, prekidac, lock mod, korak, dupli klik
    auto ev = [&] (juce::Component& k, juce::Point<float> at, juce::Point<float> down, juce::ModifierKeys md, bool drag, int clicks = 1) { return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, md, 0, 0, 0, 0, 0, &k, &k, juce::Time(), down, juce::Time(), clicks, drag); };
    const auto L = juce::ModifierKeys (juce::ModifierKeys::leftButtonModifier); auto find = [&] (const char* id) { std::vector<ui::Cell*> cs; collect (e.panel, cs); for (auto* q : cs) if (q->isShowing() && q->param() == indexOfId (id)) return q; return (ui::Cell*) nullptr; };
    auto drag = [&] (ui::Cell* k, float dy) { juce::Point<float> a (20, 40); k->mouseDown (ev (*k, a, a, L, false)); for (int i = 1; i <= 10; ++i) k->mouseDrag (ev (*k, a.translated (0, -dy * (float) i / 10), a, L, true)); k->mouseUp (ev (*k, a.translated (0, -dy), a, L, true)); };
    p.par ("play")->setReal (0); pump (2); e.panel.c.setVoice (1); pump (1);
    { auto* k = find ("v2_fiRes"); CHECK (k != nullptr, "knob"); auto* q = p.par ("v2_fiRes"); q->setReal (0); drag (k, 85); CHECK (std::abs (q->getValue() - .5f) < .02f, "vucenje " << q->getValue()); k->mouseDoubleClick (ev (*k, { 20, 40 }, { 20, 40 }, L, false, 2)); CHECK (q->getValue() == q->getDefaultValue(), "dupli klik"); }
    { auto* k = find ("fxRngOn"); float a = p.par ("fxRngOn")->getValue(); k->mouseDown (ev (*k, { 5, 5 }, { 5, 5 }, L, false)); k->mouseUp (ev (*k, { 5, 5 }, { 5, 5 }, L, false)); CHECK (a != p.par ("fxRngOn")->getValue(), "prekidac"); }
    { ui::Grid* g = nullptr; for (auto* k : e.panel.getChildren()) if (auto* z = dynamic_cast<ui::Grid*> (k)) g = z; juce::Point<float> a ((float) ui::stepX (37) + 5, 1 * 28 + 10); auto& st = p.pattern().t[1].s[37]; bool was = st.on != 0; g->mouseDown (ev (*g, a, a, L, false)); g->mouseUp (ev (*g, a, a, L, false)); CHECK ((st.on != 0) != was && e.panel.c.step == 37, "korak klik");
      e.panel.c.lockMode = true; float base = p.par ("v2_fiFreq")->getValue(); drag (find ("v2_fiFreq"), -60); CHECK (p.par ("v2_fiFreq")->getValue() == base, "lock ne smije mijenjati parametar"); CHECK (st.numLocks() == 1 && st.getLock (indexOfId ("v2_fiFreq") + 1, 9) < base, "lock upisan"); pump (3); shot (e, dir.getChildFile ("gui_lock.png")); e.panel.c.lockMode = false; }
    { p.par ("play")->setReal (1); p.engine.recArm = 1; auto& T = p.pattern().t[0]; T.s[0].on = (juce::uint8) 1; for (auto& s : T.s) for (auto& l : s.lock) l.dest = (juce::int16) 0; p.touched (indexOfId ("v1_fiRes"), .7f, true); run (300); p.touched (indexOfId ("v1_fiRes"), .7f, false); p.engine.recArm = 0; int n = 0; for (auto& s : T.s) n += s.numLocks(); CHECK (n > 0, "snimanje pokreta knoba"); }
    { auto s = p.library.save (Library::Kits, "__test", "T", *p.kitXml (p.kitNorm(), "__test")); CHECK (s.existsAsFile(), "snimanje kita"); auto n = p.kitNorm(); auto y = Library::load (s); CHECK (y && std::abs (p.kitFromXml (*y)[(size_t) indexOfId ("v1_o1Coarse")] - n[(size_t) indexOfId ("v1_o1Coarse")]) < 1e-4, "ucitavanje kita"); s.deleteFile(); }
    { auto nk = p.kitName; p.par ("v1_peAmt")->setReal (-10); p.reload(); CHECK (std::abs (p.par ("v1_peAmt")->real() + 10) > 1, "reload"); }
    e.panel.showView (1); pump (4); shot (e, dir.getChildFile ("gui_mod.png")); e.panel.showView (2); pump (4); shot (e, dir.getChildFile ("gui_seq.png")); e.panel.showView (0); e.panel.browser.open (Library::Kits); pump (4); shot (e, dir.getChildFile ("gui_browser.png")); e.panel.browser.setVisible (false);
    e.panel.setScale (.5f); pump (2); shot (e, dir.getChildFile ("gui_50.png"));
    auto t = juce::Time::getMillisecondCounterHiRes(); e.panel.setScale (1.f); for (int i = 0; i < 10; ++i) e.createComponentSnapshot (e.getLocalBounds()); std::cout << "puno crtanje: " << (juce::Time::getMillisecondCounterHiRes() - t) / 10 << " ms\n";
    std::cout << (fails ? "NEUSPJEH " : "SVE OK ") << fails << "\n"; return fails != 0;
}
