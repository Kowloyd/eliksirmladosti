#include "Editor.h"
using namespace lxr; using namespace ui;
using R = juce::Rectangle<int>;

// =================================================================== Display
void Display::refresh()
{
    if (! isShowing()) return; if (mode == ScopeD || mode == LfoD) { repaint(); return; }
    float s = (float) c.voice * 1000; for (int p : { (int) aeMode, (int) aeAtt, (int) aeDec, (int) aeDec2, (int) aeSus, (int) aeRel, (int) aeCurve, (int) aeRpt, (int) peAtt, (int) peDec, (int) peCurve, (int) peAmt, (int) meAtt, (int) meDec, (int) meSus, (int) meCurve, (int) fiType, (int) fiFreq, (int) fiRes }) s = s * 1.37f + c.p.engine.eff[(size_t) vi (c.voice, p)] * 17.f; if (s != sum) { sum = s; repaint(); }
}
void Display::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat(); g.setColour (juce::Colour (0xff0b0c0d)); g.fillRoundedRectangle (b, 3); g.setColour (col::edge); g.drawRoundedRectangle (b.reduced (.5f), 3, 1); auto r = b.reduced (6, 7); const int N = (int) r.getWidth();
    auto V = [&] (int p) { auto& d = defs()[(size_t) vi (c.voice, p)]; return d.exists ? d.denorm (c.p.engine.eff[(size_t) vi (c.voice, p)]) : 0.f; };
    auto cap = [&] (const juce::String& s, juce::Colour co, int x) { g.setColour (co); g.setFont (font (10, true)); g.drawText (s, x, 3, 90, 12, juce::Justification::centredLeft); };
    if (mode == EnvD)
    {
        EnvP a { V (aeAtt), V (aeDec), V (aeSus) * .01f, V (aeRel), V (aeCurve) * .01f, (int) V (aeRpt), V (aeMode) > .5f }, o = a, q { V (peAtt), V (peDec), 0, 1, V (peCurve) * .01f, 0, false }, m { V (meAtt), V (meDec), V (meSus) * .01f, V (meRel), V (meCurve) * .01f, 0, a.adsr };
        o.dec = V (aeDec2); const bool hat = c.voice == 5; float T = juce::jmax (40.f, a.att + a.dec * 1.15f); if (hat) T = juce::jmax (T, o.att + o.dec * 1.1f);
        auto draw = [&] (const EnvP& e, juce::Colour co, float k, bool fill) { juce::Path w; Env v; v.on = v.gate = true; for (int i = 0; i <= N; ++i) { v.t = T * i / N; float y = v.t >= e.att + e.dec && ! e.adsr ? 0 : v.eval (e); float yy = r.getBottom() - r.getHeight() * y * k; if (i) w.lineTo (r.getX() + i, yy); else w.startNewSubPath (r.getX(), yy); } if (fill) { auto f = w; f.lineTo (r.getBottomRight()); f.lineTo (r.getBottomLeft()); g.setColour (co.withAlpha (.18f)); g.fillPath (f); } g.setColour (co); g.strokePath (w, juce::PathStrokeType (1.6f)); };
        draw (m, col::green.withAlpha (.7f), .8f, false); draw (q, col::cyan, juce::jlimit (.15f, 1.f, std::abs (V (peAmt)) / 48.f), false); if (hat) draw (o, col::amber, 1, false); draw (a, col::led, 1, true);
        cap ("AMP", col::led, 134); cap ("PITCH", col::cyan, 164); cap ("MOD", col::green, 204); if (hat) cap ("OPEN", col::amber, 236); g.setColour (col::dim); g.setFont (font (10)); g.drawText (T >= 1000 ? juce::String (T / 1000, 2) + " s" : juce::String ((int) T) + " ms", b.toNearestInt().reduced (8, 18), juce::Justification::topRight);
    }
    else if (mode == FiltD)
    {
        const int t = (int) V (fiType); const float fc = V (fiFreq), res = V (fiRes) * .01f, k = t == 6 ? juce::jmax (.05f, 1.6f * (1 - res) * (1 - res)) : 2 * std::pow (1 - res, 1.4f) + .035f; juce::Path w; g.setColour (col::edge); for (float f : { 100.f, 1000.f, 10000.f }) g.drawVerticalLine ((int) (r.getX() + r.getWidth() * std::log (f / 20) / std::log (1000.f)), r.getY(), r.getBottom());
        for (int i = 0; i <= N; ++i) { float x = 20 * std::pow (1000.f, (float) i / N) / fc; std::complex<float> s (0, x), d = s * s + k * s + 1.f, h; switch (t) { case 1: h = s * s / d; break; case 2: h = s / d; break; case 3: h = k * s / d; break; case 4: h = (s * s + 1.f) / d; break; case 5: h = 1.f + res * 6.f * k * s / d; break; default: h = 1.f / d; } float db = 20 * std::log10 (std::abs (h) + 1e-5f), y = juce::jlimit (r.getY(), r.getBottom(), r.getBottom() - r.getHeight() * (db + 36) / 60); if (i) w.lineTo (r.getX() + i, y); else w.startNewSubPath (r.getX(), y); }
        auto f = w; f.lineTo (r.getBottomRight()); f.lineTo (r.getBottomLeft()); g.setColour (col::amber.withAlpha (.15f)); g.fillPath (f); g.setColour (col::amber); g.strokePath (w, juce::PathStrokeType (1.6f)); cap ("FILTER", col::amber, 8);
    }
    else if (mode == ScopeD)
    {
        auto& e = c.p.engine; int w0 = e.scopeW, st = 0; for (int i = 1; i < 300; ++i) if (e.scope[(w0 + i) & 1023] <= 0 && e.scope[(w0 + i + 1) & 1023] > 0) { st = i; break; } juce::Path w; for (int i = 0; i <= N; ++i) { float v = e.scope[(w0 + st + i * 700 / juce::jmax (1, N)) & 1023]; float y = juce::jlimit (r.getY(), r.getBottom(), r.getCentreY() - v * r.getHeight() * .5f); if (i) w.lineTo (r.getX() + i, y); else w.startNewSubPath (r.getX(), y); }
        g.setColour (col::edge); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight()); g.setColour (col::green); g.strokePath (w, juce::PathStrokeType (1.4f)); cap ("SCOPE", col::green, 8);
    }
    else
    {
        auto P = [&] (int q) { return c.p.par (li (lfo, q))->real(); }; Lfo l; l.rng.s = 77777u + (uint32_t) lfo; l.held = l.rng.bi(); juce::Path w; for (int i = 0; i <= N; ++i) { float v = l.tick (1, (float) N, 2.0 / N, (int) P (lWave), P (lPhase) / 360.f, false, 0, 0, 0, 0); float y = r.getCentreY() - v * r.getHeight() * .45f; if (i) w.lineTo (r.getX() + i, y); else w.startNewSubPath (r.getX(), y); }
        g.setColour (col::edge); g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight()); g.setColour (col::cyan.withAlpha (.8f)); g.strokePath (w, juce::PathStrokeType (1.4f)); float v = c.p.engine.lfoOut[lfo]; g.setColour (col::led); g.fillRect (r.getRight() - 4, juce::jmin (r.getCentreY(), r.getCentreY() - v * r.getHeight() * .45f), 4.f, juce::jmax (1.5f, std::abs (v) * r.getHeight() * .45f));
    }
}

// =================================================================== Browser
Browser::Browser (Ctx& x) : c (x)
{
    addAndMakeVisible (list); list.setModel (this); list.setRowHeight (26); list.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0f1011));
    addAndMakeVisible (search); search.setTextToShowWhenEmpty ("Trazi...", col::faint); search.onTextChange = [this] { refill(); }; addAndMakeVisible (cat); cat.onChange = [this] { refill(); };
    auto add = [this] (juce::String t, std::function<void()> f) { auto* b = btns.add (new Btn (std::move (t), std::move (f))); addAndMakeVisible (b); return b; };
    const char* k[] { "KITOVI", "PATERNI", "PROJEKTI" }; for (int i = 0; i < 3; ++i) add (k[i], [this, i] { open ((Library::Kind) i); })->lit = [this, i] { return kind == (Library::Kind) i; };
    add ("UCITAJ", [this] { load (false); }); add ("UCITAJ KAO KIT B", [this] { load (true); }); add ("SACUVAJ", [this] { quickSave(); }); add ("SACUVAJ KAO...", [this] { saveAsPrompt(); });
    add ("PREIMENUJ", [this] { auto* s = sel(); if (! s || s->factory >= 0) return info ("Fabricki presetovi se ne mogu mijenjati - koristi DUPLIRAJ."); auto it = *s; ask ("Preimenuj", it.name, it.category, [this, it] (juce::String n, juce::String ca) { auto x = Library::load (it.file); if (! x) return info ("Fajl ne moze da se procita."); if (n != it.name && Library::fileFor (kind, n).existsAsFile()) return info ("Ime vec postoji."); if (c.p.library.save (kind, n, ca, *x) == juce::File()) return info ("Snimanje nije uspjelo."); if (Library::fileFor (kind, n) != it.file) it.file.deleteFile(); open (kind); }); });
    add ("DUPLIRAJ", [this] { auto* s = sel(); if (! s) return; auto x = itemXml (*s); if (! x) return; juce::String n = s->name + " kopija"; for (int i = 2; Library::fileFor (kind, n).existsAsFile(); ++i) n = s->name + " kopija " + juce::String (i); info (c.p.library.save (kind, n, s->factory >= 0 ? "User" : s->category, *x) == juce::File() ? "Snimanje nije uspjelo." : "Duplirano: " + n); refill(); });
    add ("OBRISI", [this] { auto* s = sel(); if (! s || s->factory >= 0) return info ("Fabricki presetovi se ne mogu obrisati."); auto f = s->file; juce::Component::SafePointer<Browser> sp (this); juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Obrisi", "Premjestiti \"" + s->name + "\" u korpu za otpatke?", "Obrisi", "Otkazi", this, juce::ModalCallbackFunction::create ([sp, f] (int r) { if (r && sp) { sp->info (f.moveToTrash() ? "Premjesteno u korpu." : "Brisanje nije uspjelo."); sp->refill(); } })); });
    add ("UVEZI...", [this] { chooser = std::make_unique<juce::FileChooser> ("Uvezi", juce::File(), "*" + Library::ext (kind)); chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& f) { auto x = f.getResult().existsAsFile() ? Library::load (f.getResult()) : nullptr; if (! x) return; if (! x->hasTagName (kind == Library::Kits ? "LXRXKit" : kind == Library::Patterns ? "LXRXPattern" : "LXRXProject")) return info ("Nije odgovarajuci fajl."); auto n = f.getResult().getFileNameWithoutExtension(), b = n; for (int i = 2; Library::fileFor (kind, n).existsAsFile(); ++i) n = b + " " + juce::String (i); info (c.p.library.save (kind, n, x->getStringAttribute ("category", "User"), *x) == juce::File() ? "Uvoz nije uspio." : "Uvezeno: " + n); refill(); }); });
    add ("IZVEZI...", [this] { auto* s = sel(); if (! s) return; auto x = std::shared_ptr<juce::XmlElement> (itemXml (*s).release()); if (! x) return; auto e = Library::ext (kind); chooser = std::make_unique<juce::FileChooser> ("Izvezi", juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile (s->name + e), "*" + e); chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this, x, e] (const juce::FileChooser& f) { if (f.getResult() == juce::File()) return; info (x->writeTo (f.getResult().withFileExtension (e)) ? "Izvezeno." : "Izvoz nije uspio."); }); });
    add ("ZATVORI", [this] { setVisible (false); if (onClose) onClose(); });
}
void Browser::info (const juce::String& s) { msg = s; repaint(); }
void Browser::open (Library::Kind k) { kind = k; msg = {}; all = c.p.library.list (k); juce::StringArray cs; for (auto& i : all) cs.addIfNotAlreadyThere (i.category); cs.sort (true); cat.clear (juce::dontSendNotification); cat.addItem ("Sve kategorije", 1); for (int i = 0; i < cs.size(); ++i) cat.addItem (cs[i], i + 2); cat.setSelectedId (1, juce::dontSendNotification); refill(); setVisible (true); toFront (true); for (auto* b : btns) b->refresh(); repaint(); }
void Browser::refill() { all = c.p.library.list (kind); shown.clear(); for (auto& i : all) if ((search.isEmpty() || i.name.containsIgnoreCase (search.getText()) || i.category.containsIgnoreCase (search.getText())) && (cat.getSelectedId() <= 1 || cat.getText() == i.category)) shown.push_back (i); list.deselectAllRows(); list.updateContent(); list.repaint(); }
const Library::Item* Browser::sel() const { int r = list.getSelectedRow(); return r >= 0 && r < (int) shown.size() ? &shown[(size_t) r] : nullptr; }
std::unique_ptr<juce::XmlElement> Browser::currentXml() { return kind == Library::Kits ? c.p.kitXml (c.p.kitNorm(), c.p.kitName) : kind == Library::Patterns ? Proc::patternXml (c.p.pattern()) : c.p.projectXml(); }
std::unique_ptr<juce::XmlElement> Browser::itemXml (const Library::Item& i)
{
    if (i.factory < 0) return Library::load (i.file); if (kind == Library::Kits) { std::vector<float> n ((size_t) TOTAL, 0.f); kitToNorm (factoryKits[(size_t) i.factory], n.data()); return c.p.kitXml (n, i.name); }
    auto t = std::make_unique<Pattern>(); loadFactoryPattern (factoryPatterns[(size_t) i.factory], *t); return Proc::patternXml (*t);
}
void Browser::load (bool asB)
{
    auto* s = sel(); if (! s) return info ("Prvo izaberi stavku."); auto x = itemXml (*s); if (! x) return info ("Fajl je ostecen ili ne moze da se procita.");
    if (kind == Library::Kits) { if (! x->hasTagName ("LXRXKit")) return info ("Nije kit fajl."); auto n = c.p.kitFromXml (*x); if (asB) c.p.loadKitB (n, s->name); else c.p.applyKit (n, s->name); }
    else if (kind == Library::Patterns) { if (! x->hasTagName ("LXRXPattern")) return info ("Nije patern fajl."); Proc::patternFromXml (*x, c.p.pattern()); c.p.rememberPattern(); }
    else { if (! x->hasTagName ("LXRXProject")) return info ("Nije projekat."); c.p.projectFromXml (*x); }
    info ("Ucitano: " + s->name + (asB && kind == Library::Kits ? "  (kit B za morf)" : "")); if (c.changed) c.changed();
}
void Browser::ask (const juce::String& t, const juce::String& n, const juce::String& ca, std::function<void (juce::String, juce::String)> f)
{
    dlg = std::make_unique<juce::AlertWindow> (t, "", juce::MessageBoxIconType::NoIcon, this); dlg->addTextEditor ("n", n, "Ime:"); dlg->addTextEditor ("c", ca, "Kategorija:"); dlg->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); dlg->addButton ("Otkazi", 0, juce::KeyPress (juce::KeyPress::escapeKey)); juce::Component::SafePointer<Browser> sp (this);
    dlg->enterModalState (true, juce::ModalCallbackFunction::create ([sp, f] (int r) { if (! sp || ! sp->dlg) return; auto a = sp->dlg->getTextEditorContents ("n").trim(), b = sp->dlg->getTextEditorContents ("c").trim(); sp->dlg->setVisible (false); if (r && a.isNotEmpty()) f (a, b.isEmpty() ? juce::String ("User") : b); }));
}
void Browser::saveAsPrompt()
{
    ask ("Sacuvaj kao", kind == Library::Patterns ? "Pattern " + juce::String (c.p.seq().cur + 1) : c.p.kitName, "User", [this] (juce::String n, juce::String ca)
    {
        auto go = [this, n, ca] { auto x = currentXml(); if (c.p.library.save (kind, n, ca, *x) == juce::File()) return info ("Snimanje nije uspjelo - provjeri folder Dokumenti/LXR-X."); if (kind == Library::Kits) c.p.kitName = n; info ("Sacuvano: " + n); refill(); };
        if (! Library::fileFor (kind, n).existsAsFile()) return go();
        juce::Component::SafePointer<Browser> sp (this);      // izvan lambde: MSVC pogresno tumaci 'this' u init-capture
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Postoji", "\"" + n + "\" vec postoji. Zamijeniti?", "Zamijeni", "Otkazi", this, juce::ModalCallbackFunction::create ([sp, go] (int r) { if (r && sp) go(); }));
    });
}
void Browser::quickSave()          // snima preko ucitanog korisnickog kita / izabrane korisnicke stavke; inace pita za ime
{
    auto* s = sel(); juce::String n = kind == Library::Kits ? c.p.kitName : s && s->factory < 0 ? s->name : juce::String(); auto f = n.isEmpty() ? juce::File() : Library::fileFor (kind, n);
    if (! f.existsAsFile()) return saveAsPrompt(); auto x = currentXml(); auto old = Library::load (f); info (c.p.library.save (kind, n, old ? old->getStringAttribute ("category", "User") : "User", *x) == juce::File() ? "Snimanje nije uspjelo." : "Sacuvano: " + n); refill();
}
void Browser::paint (juce::Graphics& g)
{
    g.setColour (juce::Colour (0xf51a1c1f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 6); g.setColour (col::led); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (1), 6, 2); g.setColour (col::dim); g.setFont (font (13)); g.drawText (msg.isEmpty() ? "Folder: " + Library::dir (kind).getFullPathName() : msg, 20, getHeight() - 30, getWidth() - 40, 22, juce::Justification::centredLeft);
}
void Browser::resized()
{
    auto r = getLocalBounds().reduced (18); auto top = r.removeFromTop (32); for (int i = 0; i < 3; ++i) btns[i]->setBounds (top.removeFromLeft (120).reduced (2)); top.removeFromLeft (12); cat.setBounds (top.removeFromRight (190).reduced (2)); search.setBounds (top.reduced (2)); r.removeFromTop (8); r.removeFromBottom (22); auto side = r.removeFromRight (190); side.removeFromLeft (10); for (int i = 3; i < btns.size(); ++i) btns[i]->setBounds (side.removeFromTop (36).reduced (0, 3)); list.setBounds (r);
}
void Browser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool s)
{
    if (row >= (int) shown.size()) return; auto& i = shown[(size_t) row]; if (s) g.fillAll (col::led.withAlpha (.35f)); else if (row & 1) g.fillAll (juce::Colour (0xff151719)); g.setFont (font (14, true)); g.setColour (col::text); g.drawText (i.name, 12, 0, w - 260, h, juce::Justification::centredLeft); g.setFont (font (12)); g.setColour (col::dim); g.drawText (i.category, w - 240, 0, 130, h, juce::Justification::centredLeft); g.setColour (i.factory >= 0 ? col::faint : col::green); g.drawText (i.factory >= 0 ? "fabricki" : "korisnicki", w - 100, 0, 90, h, juce::Justification::centredLeft);
}

// =================================================================== Panel
constexpr int TOPH = 64, MY = 68, MH = 686, CX = 380, CWD = 846, RX = 1232, RW = 560;

Panel::Panel (Proc& x) : c { x }, browser (c), p (x), grid (c), lane (c), pats (c, false), song (c, true)
{
    c.p.seq(); addAndMakeVisible (synth); buildTop(); buildMixer(); buildPerform(); buildRight(); buildSeq(); buildModView(); buildSeqView();
    addChildComponent (browser); browser.setBounds (430, 110, 940, 620);
    c.changed = [this] { if (lastVoice != c.voice) rebuildVoice(); grid.repaint(); lane.repaint(); for (auto* l : lanes) l->repaint(); for (auto* q : voiceCells) q->repaint(); repaint (CX, MY, CWD, 24); };
    setSize (W, H); rebuildVoice();
}
Cell* Panel::cell (R r, int prm, Cell::Style s, juce::String l, juce::Component* par) { auto* q = cells.add (new Cell (c, prm, s, std::move (l))); q->setBounds (r); (par ? par : this)->addAndMakeVisible (q); return q; }
Btn* Panel::btn (R r, juce::String t, std::function<void()> f, juce::String h, juce::Component* par) { auto* b = btns.add (new Btn (std::move (t), std::move (f), std::move (h), &c)); b->setBounds (r); (par ? par : this)->addAndMakeVisible (b); return b; }

void Panel::nextKit (int d)
{
    auto k = p.library.list (Library::Kits); if (k.empty()) return; int cur = 0; for (int i = 0; i < (int) k.size(); ++i) if (k[(size_t) i].name == p.kitName) cur = i; cur = (cur + d + (int) k.size()) % (int) k.size(); auto& it = k[(size_t) cur]; std::vector<float> n ((size_t) TOTAL, 0.f);
    if (it.factory >= 0) kitToNorm (factoryKits[(size_t) it.factory], n.data()); else { auto q = Library::load (it.file); if (! q) return; n = p.kitFromXml (*q); } p.applyKit (n, it.name);
}
void Panel::buildTop()
{
    int x = 214; auto T = [&] (int w) { R r (x, 8, w, 48); x += w + 4; return r; };
    auto tog = [this] (int g) { auto* q = p.par (gi (g)); q->beginChangeGesture(); q->setValueNotifyingHost (q->getValue() > .5f ? 0.f : 1.f); q->endChangeGesture(); };
    auto* b = btn (T (58), "PLAY", [this, tog] { tog (gPlay); if (p.par (gi (gPlay))->getValue() < .5f) p.engine.stopReq = 1; }, "Pokreni/zaustavi sekvencer. U DAW-u (CLOCK = Host) sekvencer prati transport projekta."); b->lit = [this] { return p.engine.playing != 0; }; b->accent = col::green; b->fs = 13;
    b = btn (T (54), "STOP", [this] { p.par (gi (gPlay))->setValueNotifyingHost (0); p.engine.stopReq = 1; }, "Zaustavi sekvencer"); b->fs = 13;
    b = btn (T (50), "REC", [this] { p.engine.recArm = p.engine.recArm ? 0 : 1; }, "Snimanje: MIDI note, padovi i okretanje knobova idu u patern"); b->lit = [this] { return p.engine.recArm != 0; }; b->fs = 13;
    x += 6; for (int g : { (int) gTempo, (int) gSwing }) { cell ({ x, 1, 56, 62 }, gi (g)); x += 58; } cell ({ x, 8, 82, 46 }, gi (gSync)); x += 84; for (int g : { (int) gRecQ, (int) gSong }) { cell ({ x, 8, 54, 46 }, gi (g)); x += 55; }
    x += 10; btn ({ x, 18, 26, 30 }, "<", [this] { nextKit (-1); }, "Prethodni kit"); auto* k = btn ({ x + 28, 12, 210, 42 }, "", [this] { browser.open (Library::Kits); }, "Kit - klik otvara biblioteku"); k->dynText = [this] { return "KIT:  " + p.kitName; }; k->fs = 14; btn ({ x + 240, 18, 26, 30 }, ">", [this] { nextKit (1); }, "Sljedeci kit"); x += 274;
    btn ({ x, 12, 76, 42 }, "BIBLIOTEKA", [this] { browser.isVisible() ? browser.setVisible (false) : browser.open (Library::Kits); }, "Kitovi, paterni i projekti: trazi, sacuvaj, preimenuj, uvezi, izvezi"); x += 79;
    btn ({ x, 12, 70, 42 }, "SACUVAJ", [this] { browser.open (Library::Kits); browser.quickSave(); }, "Sacuvaj trenutni kit"); x += 73; btn ({ x, 12, 66, 42 }, "RELOAD", [this] { p.reload(); }, "Vrati kit i patern na posljednje ucitano stanje"); x += 76;
    b = btn ({ x, 12, 72, 42 }, "MOD VIEW", [this] { showView (modView.isVisible() ? 0 : 1); }, "Uvecan prikaz: 6 LFO + matrica"); b->lit = [this] { return modView.isVisible(); }; x += 75; b = btn ({ x, 12, 72, 42 }, "SEQ VIEW", [this] { showView (seqView.isVisible() ? 0 : 2); }, "Uvecan prikaz: svih 8 osobina koraka za izabranu traku odjednom"); b->lit = [this] { return seqView.isVisible(); }; x += 82;
    b = btn ({ x, 12, 54, 42 }, "", [this, x] { juce::PopupMenu m; for (int s : { 50, 60, 75, 100, 125, 150 }) m.addItem (s, juce::String (s) + "%", true, std::abs (p.uiScale * 100 - (float) s) < 1); m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (R (x, 12, 54, 42))), [this] (int r) { if (r > 0 && setScale) setScale ((float) r / 100); }); }, "Velicina prozora"); b->dynText = [this] { return juce::String (juce::roundToInt (p.uiScale * 100)) + "%"; };
    cell ({ 1644, 1, 58, 62 }, gi (gMaster));
}
void Panel::buildMixer()
{
    for (int v = 0; v < NV; ++v)
    {
        const int x = 10 + v * 61, w = 58; auto* b = btn ({ x, MY + 4, w, 26 }, voiceNames[v], [this, v] { c.setVoice (v); }, "Izaberi glas za uredjivanje", &synth); b->lit = [this, v] { return c.voice == v; }; b->fs = 11;
        int y = MY + 34; for (int q : { (int) o1Coarse, (int) aeDec, (int) fiFreq, (int) dsAmt }) { static const char* n[] { "TUNE", "DECAY", "CUTOFF", "DRIVE" }; int k = q == o1Coarse ? 0 : q == aeDec ? 1 : q == fiFreq ? 2 : 3; cell ({ x + 2, y, w - 4, 63 }, vi (v, q), Cell::Auto, n[k], &synth); y += 66; }
        cell ({ x + 2, y, w - 4, 60 }, vi (v, mxPan), Cell::Auto, {}, &synth); y += 63; auto* f = cell ({ x + 4, y, w - 8, 186 }, vi (v, mxVol), Cell::Fader, {}, &synth); f->accent = col::led; y += 188; cell ({ x + 2, y, 27, 23 }, vi (v, mxMute), Cell::Slim, {}, &synth); cell ({ x + 30, y, 27, 23 }, vi (v, mxSolo), Cell::Slim, {}, &synth)->accent = col::amber;
    }
    // MORF
    const int y = MY + 582; fixedSec.push_back ({ { 8, y, 368, 104 }, "MORPH   KIT A > KIT B" }); cell ({ 14, y + 20, 72, 80 }, gi (gMorph), Cell::Auto, "A > B", &synth)->accent = col::cyan;
    auto* b = btn ({ 92, y + 22, 276, 26 }, "", [this] { std::vector<Library::Item> k = p.library.list (Library::Kits); juce::PopupMenu m; for (int i = 0; i < (int) k.size(); ++i) m.addItem (i + 1, k[(size_t) i].name); m.showMenuAsync (juce::PopupMenu::Options(), [this, k] (int r) { if (r <= 0) return; auto& it = k[(size_t) r - 1]; std::vector<float> n ((size_t) TOTAL, 0.f); if (it.factory >= 0) kitToNorm (factoryKits[(size_t) it.factory], n.data()); else { auto q = Library::load (it.file); if (! q) return; n = p.kitFromXml (*q); } p.loadKitB (n, it.name); }); }, "Izaberi kit u koji se pretapa", &synth); b->dynText = [this] { return "KIT B:  " + p.kitBName; };
    btn ({ 92, y + 50, 136, 22 }, "TRENUTNI KIT > B", [this] { p.loadKitB (p.kitNorm(), p.kitName + "*"); }, "Kopiraj trenutni zvuk u B, pa mijenjaj A i pretapaj izmedju njih", &synth); btn ({ 230, y + 50, 138, 22 }, "UPISI MORF U A", [this] { auto n = p.kitNorm(); p.applyKit (n, p.kitName, false); p.par (gi (gMorph))->setReal (0); }, "Trenutna mjesavina postaje novi kit A", &synth);
    for (int i = 0; i < 7; ++i) cell ({ 92 + i * 39, y + 75, 38, 23 }, gi (gScope1 + i), Cell::Slim, {}, &synth)->accent = col::cyan;
}
void Panel::rebuildVoice()
{
    lastVoice = c.voice; voiceSec.clear(); int used = 0; const int v = c.voice;
    using L = std::vector<std::pair<const char*, std::vector<int>>>;
    static const std::vector<L> rows {
        { { "OSC 1", { o1Wave, o1Coarse, o1Fine, o1PW, o1Phase, o1Level } }, { "OSC 2", { o2Wave, o2Coarse, o2Fine, o2PW, o2Phase, o2Level } }, { "FM  2 > 1", { fmMode, fmAmt, fmRatio, fmFb } } },
        { { "OSC 3  FM > 1", { o3Wave, o3Coarse, o3Fine, o3Amt } }, { "NOISE", { nzType, nzRate, nzColor, nzLevel, nzDecay } }, { "TRANSIENT", { trWave, trLevel, trFreq, trDecay } }, { "VELOCITY MOD", { vlAmt, vlDest } } },
        { { "PITCH EG", { peAtt, peDec, peCurve, peAmt, peVel, peFm } }, { "AMP EG", { aeMode, aeAtt, aeDec, aeDec2, aeSus, aeRel, aeCurve, aeRpt, aeGate, aeVel } } },
        { { "FILTER", { fiType, fiFreq, fiRes, fiDrive, fiEnv, fiVel, fiKey, fiRoute } }, { "MOD EG", { meAtt, meDec, meSus, meRel, meCurve, meAmt, meDest } } },
        { { "VOICE FX", { dsType, dsAmt, dsFold, dsBits, dsRate, shAtt, shSus } }, { "OUTPUT", { mxVol, mxPan, mxWidth, mxOut } } } };
    int y = MY + 28; const int rh = 94;
    for (auto& row : rows)
    {
        int n = 0, secs = 0; for (auto& s : row) { int k = 0; for (int q : s.second) k += p.par (vi (v, q)) != nullptr; n += k; secs += k > 0; }
        const float cw = juce::jmin (74.f, ((float) CWD - (float) (secs - 1) * 5 - (float) secs * 8) / (float) n); const float slack = ((float) CWD - (float) (secs - 1) * 5 - (float) secs * 8 - cw * (float) n) / (float) secs; float x = CX;
        for (auto& s : row)
        {
            std::vector<int> ps; for (int q : s.second) if (p.par (vi (v, q))) ps.push_back (vi (v, q)); if (ps.empty()) continue; const float w = 8 + cw * (float) ps.size() + slack; const char* t = s.first; if (v == 3 && std::strncmp (t, "FM", 2) == 0) t = "2 : 1";
            voiceSec.push_back ({ { (int) x, y, (int) w, rh - 3 }, t }); float qx = x + 4 + slack / 2;
            for (int q : ps) { if (used >= voiceCells.size()) synth.addAndMakeVisible (voiceCells.add (new Cell (c))); auto* z = voiceCells[used++]; z->bind (q); z->setBounds ((int) qx + 1, y + 18, (int) cw - 2, rh - 23); qx += cw; } x += w + 5;
        }
        y += rh;
    }
    for (int i = used; i < voiceCells.size(); ++i) voiceCells[i]->bind (-1); repaint();
}
void Panel::buildPerform()
{
    // jezicci glasova + alati
    for (int v = 0; v < NV; ++v) { auto* b = btn ({ CX + v * 88, MY + 1, 86, 25 }, voiceNames[v], [this, v] { c.setVoice (v); }, "Izaberi glas za uredjivanje", &synth); b->lit = [this, v] { return c.voice == v; }; b->fs = 12; }
    int x = CX + 540; auto V = [&] (const char* t, std::function<void()> f, const char* h) { btn ({ x, MY + 1, 74, 25 }, t, std::move (f), h, &synth); x += 76; };
    V ("COPY", [this] { voiceClip.assign ((size_t) VP_N, -1.f); clipEng = c.voice; for (int q = 0; q < VP_N; ++q) if (auto* a = p.par (vi (c.voice, q))) voiceClip[(size_t) q] = a->getValue(); }, "Kopiraj zvuk glasa");
    V ("PASTE", [this] { for (int q = 0; q < (int) voiceClip.size(); ++q) if (auto* a = p.par (vi (c.voice, q))) if (a->d.kit && voiceClip[(size_t) q] >= 0) a->setValueNotifyingHost (voiceClip[(size_t) q]); }, "Nalijepi zvuk na izabrani glas (prenose se zajednicki parametri)");
    V ("INIT", [this] { for (int q = 0; q < VP_N; ++q) if (auto* a = p.par (vi (c.voice, q))) if (a->d.kit) a->setValueNotifyingHost (a->getDefaultValue()); }, "Vrati glas na pocetni zvuk");
    V ("RANDOM", [this] { for (int q = 0; q < VP_N; ++q) if (auto* a = p.par (vi (c.voice, q))) { const auto& gp = a->d.group; if (! a->d.kit || gp == "OUTPUT" || gp == "VELOCITY" || q == meDest || q == aeMode || q == aeAtt || q == aeRpt) continue; if (a->d.discrete()) { if (rnd.nextFloat() < .35f) a->setValueNotifyingHost (a->d.norm ((float) rnd.nextInt ((int) a->d.hi + 1))); } else if (rnd.nextFloat() < .6f) a->setValueNotifyingHost (juce::jlimit (0.f, 1.f, a->getValue() + (rnd.nextFloat() - .5f) * .5f)); } }, "Slucajna varijacija zvuka izabranog glasa");
    const int dy = MY + 502; for (int i = 0; i < 3; ++i) { auto* d = displays.add (new Display (c, i == 0 ? Display::EnvD : i == 1 ? Display::FiltD : Display::ScopeD)); d->setBounds (CX + i * 283, dy, 280, 88); synth.addAndMakeVisible (d); }
    const int y = MY + 594; fixedSec.push_back ({ { CX, y, CWD, 92 }, "PERFORM" }); static const char* pn[] { "D1", "D2", "D3", "SN", "CL", "CH", "OH" };
    for (int t = 0; t < NT; ++t) { auto* b = btn ({ CX + 6 + t * 49, y + 21, 48, 64 }, pn[t], {}, "Pad: klik = udarac; uz ukljucen ROLL drzi za roll. Uz REC se snima u patern.", &synth); b->fs = 15; b->accent = col::amber; b->hold = [this, t] (bool d) { if (d) { p.engine.trig[t] = 110; c.setTrack (t); } p.engine.held[t] = d ? 100 : 0; }; }
    x = CX + 356; for (int g : { (int) gRoll, (int) gRepeat }) { cell ({ x, y + 20, 56, 66 }, gi (g), Cell::Auto, {}, &synth); x += 57; } cell ({ x, y + 20, 48, 66 }, gi (gRatchet), Cell::Auto, {}, &synth); x += 50;
    auto* f = btn ({ x, y + 21, 48, 31 }, "FILL", {}, "Drzi za slucajni fill (i korake sa uslovom Fill)", &synth); f->hold = [this] (bool d) { p.par (gi (gFill))->setValueNotifyingHost (d ? 1.f : 0.f); }; f->accent = col::amber; btn ({ x, y + 54, 48, 31 }, "VARY", [this] { Rng r; r.s = (uint32_t) rnd.nextInt() | 1u; varyPattern (p.pattern(), -1, r); }, "Slucajna varijacija cijelog paterna (RELOAD vraca original)", &synth); x += 52;
    for (int i = 0; i < 4; ++i) { cell ({ x, y + 20, 54, 66 }, gi (gMacro1 + i), Cell::Auto, {}, &synth)->accent = col::green; x += 55; }
}
void Panel::buildRight()
{
    // LFO tabela: nazivi kolona jednom, sve kontrole vidljive
    static const int cw[] { 40, 54, 62, 40, 40, 40, 40, 40, 48, 124 }; fixedSec.push_back ({ { RX, MY, RW, 238 }, "" }); int y = MY + 24;
    for (int l = 0; l < NLFO; ++l) { int x = RX + 26; for (int q = 0; q < LP_N; ++q) { auto* z = cell ({ x, y, cw[q] - 2, 33 }, li (l, q), Cell::Mini, {}, &synth); z->accent = col::cyan; x += cw[q]; } y += 35; }
    // matrica 12 slotova u 2 kolone
    y = MY + 242; fixedSec.push_back ({ { RX, y, RW, 174 }, "MOD MATRIX   IZVOR > ODREDISTE" });
    for (int m = 0; m < NMX; ++m) { int x = RX + 22 + (m / 6) * 278, yy = y + 21 + (m % 6) * 25; cell ({ x, yy, 78, 23 }, mi (m, mSrc), Cell::Mini, {}, &synth); cell ({ x + 80, yy, 134, 23 }, mi (m, mDst), Cell::Mini, {}, &synth); cell ({ x + 216, yy, 34, 24 }, mi (m, mAmt), Cell::Mini, {}, &synth)->accent = col::cyan; }
    // FX
    auto fx = [&] (int x, int yy, int w, const char* t, int a, int b) { const int n = b - a + 1; fixedSec.push_back ({ { x, yy, w, 86 }, t }); float q = (float) (w - 6) / (float) n; for (int i = 0; i < n; ++i) { auto* z = cell ({ x + 3 + (int) (q * (float) i), yy + 18, (int) q - 1, 65 }, gi (a + i), Cell::Auto, {}, &synth); z->accent = col::amber; } };
    y = MY + 420; fx (RX, y, 352, "FX DRIVE", fxDrvOn, fxDrvMix); fx (RX + 356, y, 204, "FX RING MOD", fxRngOn, fxRngMix); y += 89; fx (RX, y, 352, "FX COMPRESSOR", fxCmpOn, fxCmpMix); fx (RX + 356, y, 204, "FX CRUSHER", fxCrsOn, fxCrsMix); y += 89; fx (RX, y, 352, "FX DELAY", fxDlyOn, fxDlyMix); fx (RX + 356, y, 204, "MASTER BUS", gDrive, gLimit);
}
void Panel::patternMenu() { juce::PopupMenu m; juce::StringArray cs; for (auto& f : factoryPatterns) cs.addIfNotAlreadyThere (f.cat); for (auto& k : cs) { juce::PopupMenu s; for (size_t i = 0; i < factoryPatterns.size(); ++i) if (k == factoryPatterns[i].cat) s.addItem ((int) i + 1, factoryPatterns[i].name); m.addSubMenu (k, s); } m.addSeparator(); m.addItem (1000, "Biblioteka paterna..."); m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (pats).withMinimumWidth (180), [this] (int r) { if (r == 1000) browser.open (Library::Patterns); else if (r > 0) { loadFactoryPattern (factoryPatterns[(size_t) r - 1], p.pattern()); p.rememberPattern(); } }); }
void Panel::buildSeq()
{
    int x = 8; const int y = 758, h = 26; auto B = [&] (int w, const char* t, std::function<void()> f, const char* hint) { auto* b = btn ({ x, y, w, h }, t, std::move (f), hint); x += w + 2; return b; };
    auto trk = [this]() -> Track& { return p.pattern().t[c.track]; };
    B (62, "COPY TRK", [this, trk] { trkClip = trk(); }, "Kopiraj izabranu traku"); B (64, "PASTE TRK", [this, trk] { trk() = trkClip; }, "Nalijepi na izabranu traku"); B (60, "COPY PAT", [this] { patClip = p.pattern(); }, "Kopiraj cijeli patern"); B (62, "PASTE PAT", [this] { p.pattern() = patClip; }, "Nalijepi u trenutni patern");
    B (66, "COPY STEP", [this] { if (auto* s = c.editStep()) stepClip = *s; }, "Kopiraj izabrani korak sa svim osobinama i lockovima"); B (68, "PASTE STEP", [this] { if (auto* s = c.editStep()) *s = stepClip; }, "Nalijepi na izabrani korak"); x += 8;
    B (66, "CLEAR TRK", [this, trk] { auto l = trk().len; trk() = Track(); trk().len = l; }, "Obrisi izabranu traku"); B (66, "CLEAR PAT", [this] { p.pattern() = Pattern(); }, "Obrisi cijeli patern (RELOAD vraca original)"); B (78, "CLEAR LOCKS", [this, trk] { for (auto& s : trk().s) for (auto& l : s.lock) l.dest = (int16_t) 0; }, "Skini sve parameter-lockove sa trake"); x += 8;
    auto rot = [trk] (int d) { auto& T = trk(); int n = T.len; auto old = std::make_unique<Track> (T); for (int i = 0; i < n; ++i) T.s[(i + d + n) % n] = old->s[i]; };
    B (28, "<<", [rot] { rot (-1); }, "Pomjeri traku za korak ulijevo"); B (28, ">>", [rot] { rot (1); }, "Pomjeri traku za korak udesno"); B (54, "x2 LEN", [trk] { auto& T = trk(); int n = T.len; if (n * 2 > NSTEP) return; for (int i = 0; i < n; ++i) T.s[n + i] = T.s[i]; T.len = (uint8_t) (n * 2); }, "Udvostruci duzinu trake i kopiraj sadrzaj"); x += 8;
    auto D = [&] (int w, const char* l, int lo, int hi, std::function<int()> g, std::function<void (int)> s) { auto* d = drags.add (new Drag (l, lo, hi, std::move (g), std::move (s))); d->setBounds (x, y, w, h); addAndMakeVisible (d); x += w + 2; };
    D (94, "EUCLID HITS", 0, 64, [this] { return eHits; }, [this, trk] (int v) { eHits = v; euclid (trk(), eHits, eRot); }); D (64, "ROT", 0, 63, [this] { return eRot; }, [this, trk] (int v) { eRot = v; euclid (trk(), eHits, eRot); });
    B (64, "RANDOM", [this, trk] { auto& T = trk(); Rng r; r.s = (uint32_t) rnd.nextInt() | 1u; for (int i = 0; i < T.len; ++i) { T.s[i] = Step(); T.s[i].on = (uint8_t) (r.uni() < (i % 4 == 0 ? .5f : .25f)); T.s[i].vel = (uint8_t) (55 + r.next() % 70); } }, "Slucajan ritam na izabranoj traci"); B (64, "VARY TRK", [this] { Rng r; r.s = (uint32_t) rnd.nextInt() | 1u; varyPattern (p.pattern(), c.track, r); }, "Varijacija samo izabrane trake"); x += 8;
    auto* b = B (118, "PARAM LOCK MOD", [this] { c.lockMode = ! c.lockMode; if (c.lockMode && c.step < 0) c.step = 0; c.changed(); }, "Kad je ukljucen: izaberi korak pa okreci BILO KOJI knob - vrijednost vazi samo za taj korak. Dupli klik skida lock."); b->lit = [this] { return c.lockMode; }; b->accent = col::cyan;
    // osobine izabranog koraka kao brojevi (vuci misem)
    x = 1186; for (int t = 0; t < Lane::COUNT; ++t)
    {
        static const char* n[] { "VEL", "PRB", "NTE", "MIC", "RAT", "FLM", "CND", "SKP" }; int lo, hi, d; Lane::range (t, lo, hi, d); if (t == Lane::Note) { lo = 0; hi = 127; }
        D (74, n[t], lo, hi, [this, t] { auto* s = c.editStep(); return s ? Lane::get (*s, t) : -100; }, [this, t] (int v) { if (auto* s = c.editStep()) Lane::put (*s, t, v); });
        drags.getLast()->fmt = [t] (int v) { return Lane::text (t, v); }; drags.getLast()->enabled = [this] { return c.step >= 0; };
    }
    addAndMakeVisible (grid); addAndMakeVisible (lane); addAndMakeVisible (pats); addAndMakeVisible (song); grid.setBounds (8, 788, 1784, 7 * Grid::RH); lane.setBounds (8, 988, 1784, 82); pats.setBounds (8, 1074, 1784, 24); song.setBounds (8, 1100, 1784, 24); pats.headClick = [this] { patternMenu(); };
}
void Panel::buildModView()
{
    addChildComponent (modView); modView.setBounds (0, MY, W, MH);
    for (int l = 0; l < NLFO; ++l)
    {
        const int bx = 8 + (l % 2) * 560, by = (l / 2) * 229; auto* d = displays.add (new Display (c, Display::LfoD, l)); d->setBounds (bx + 8, by + 24, 540, 72); modView.addAndMakeVisible (d);
        // dva reda po pet kontrola
        for (int q = 0; q < LP_N; ++q) { R r (bx + 8 + (q % 5) * 108, by + 100 + (q / 5) * 62, 104, 60); cell (r, li (l, q), Cell::Auto, {}, &modView)->accent = col::cyan; }
    }
    for (int m = 0; m < NMX; ++m) { const int y = 28 + m * 54; cell ({ 1162, y, 170, 48 }, mi (m, mSrc), Cell::Auto, {}, &modView); cell ({ 1340, y, 330, 48 }, mi (m, mDst), Cell::Auto, {}, &modView); cell ({ 1690, y - 4, 80, 56 }, mi (m, mAmt), Cell::Auto, {}, &modView)->accent = col::cyan; }
}
void Panel::buildSeqView() { addChildComponent (seqView); seqView.setBounds (0, MY, W, MH); for (int i = 0; i < Lane::COUNT; ++i) { auto* l = lanes.add (new Lane (c, i)); l->setBounds (8, 2 + i * 85, 1784, 82); seqView.addAndMakeVisible (l); } }
void Panel::showView (int v) { synth.setVisible (v == 0); modView.setVisible (v == 1); seqView.setVisible (v == 2); repaint(); }
void Panel::resized() { synth.setBounds (getLocalBounds()); synth.setInterceptsMouseClicks (false, true); }

void Panel::refresh()
{
    for (auto* q : cells) q->refresh(); for (auto* q : voiceCells) q->refresh(); for (auto* b : btns) if (b->isShowing()) b->refresh(); for (auto* d : drags) d->refresh(); for (auto* d : displays) d->refresh();
    grid.refresh(); lane.refresh(); pats.refresh(); song.refresh(); if (seqView.isVisible()) for (auto* l : lanes) l->refresh();
    float a = p.engine.outL, b = p.engine.outR; if (std::abs (a - mL) + std::abs (b - mR) > .004f) { mL = a; mR = b; repaint (1706, 0, 86, TOPH); } if (p.engine.midiAct) { p.engine.midiAct = 0; midiLed = 6; repaint (1580, 0, 64, TOPH); } else if (midiLed > 0 && --midiLed == 0) repaint (1580, 0, 64, TOPH);
    if (c.hint != lastHint) { lastHint = c.hint; repaint (0, 1126, W, 24); }
}
void Panel::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    if (! back.isValid())       // brusena aluminijumska traka (kesirana)
    { back = juce::Image (juce::Image::RGB, W, TOPH, false); juce::Graphics q (back); q.setGradientFill ({ juce::Colour (0xff3d4144), 0, 0, juce::Colour (0xff232629), 0, TOPH, false }); q.fillAll(); juce::Random r (7); for (int i = 0; i < 1500; ++i) { q.setColour ((r.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (r.nextFloat() * .022f)); int x = r.nextInt (W); q.fillRect (x - 300, r.nextInt (TOPH), 200 + r.nextInt (900), 1); } q.setColour (col::line); q.fillRect (0, TOPH - 2, W, 2); }
    g.drawImageAt (back, 0, 0); g.setColour (col::text); g.setFont (font (28, true)); g.drawText ("LXR-X", 14, 8, 110, 32, juce::Justification::centredLeft); g.setColour (col::led); g.fillRect (108, 14, 3, 20); g.setColour (col::dim); g.setFont (font (11, true)); g.drawText ("DIGITAL DRUM LAB", 15, 38, 180, 16, juce::Justification::centredLeft); g.setFont (font (10)); g.drawText ("6 engines", 118, 10, 90, 13, juce::Justification::centredLeft); g.drawText ("7 x 64 steps", 118, 22, 90, 13, juce::Justification::centredLeft);
    g.setColour (midiLed ? col::led : juce::Colour (0xff4a1a12)); g.fillEllipse (1592, 14, 10, 10); g.setColour (col::dim); g.setFont (font (10, true)); g.drawText ("MIDI", 1606, 12, 34, 14, juce::Justification::centredLeft); g.drawText ("CPU " + juce::String (juce::roundToInt (p.engine.cpu * 100)) + "%", 1590, 32, 52, 14, juce::Justification::centredLeft);
    for (int i = 0; i < 2; ++i) { float v = i ? mR : mL, n = juce::jlimit (0.f, 1.f, (20 * std::log10 (v + 1e-6f) + 48) / 48); juce::Rectangle<float> r (1712.f + (float) i * 14, 8, 10, 48); g.setColour (col::line); g.fillRect (r); g.setGradientFill ({ col::led, 0, 8, col::green, 0, 26, false }); g.fillRect (r.withTop (r.getBottom() - 48 * n)); } g.setColour (col::dim); g.setFont (font (10)); g.drawText (juce::String (20 * std::log10 (juce::jmax (mL, mR) + 1e-5f), 1) + " dB", 1740, 26, 54, 14, juce::Justification::centredLeft);
    auto clip = g.getClipBounds();
    if (synth.isVisible() && clip.intersects (R (0, MY, W, MH)))
    {
        for (int v = 0; v < NV; ++v) { R r (9 + v * 61, MY, 60, 578); drawPanel (g, r, {}); if (v == c.voice) { g.setColour (col::led.withAlpha (.7f)); g.drawRoundedRectangle (r.toFloat().reduced (.5f), 3, 1.2f); } }
        for (auto& s : fixedSec) drawPanel (g, s.r, s.title, s.r.getX() == RX && s.r.getY() < MY + 400 ? col::cyan : s.r.getX() >= RX ? col::amber : col::led); for (auto& s : voiceSec) drawPanel (g, s.r, s.title);
        static const char* h[] { "RATE", "SYNC", "WAVE", "DEPTH", "PHASE", "DELAY", "FADE", "SLEW", "RETRIG", "DESTINATION" }; static const int cw[] { 40, 54, 62, 40, 40, 40, 40, 40, 48, 124 }; int x = RX + 26; g.setFont (font (10.5f, true)); g.setColour (col::cyan); g.drawText ("LFO", RX + 3, MY + 5, 24, 16, juce::Justification::centred); g.setColour (col::dim); for (int i = 0; i < 10; ++i) { g.drawFittedText (h[i], x, MY + 5, cw[i] - 2, 16, juce::Justification::centred, 1, .7f); x += cw[i]; }
        g.setColour (col::cyan); g.setFont (font (14, true)); for (int l = 0; l < NLFO; ++l) g.drawText (juce::String (l + 1), RX + 4, MY + 24 + l * 35, 20, 33, juce::Justification::centred); g.setFont (font (10.5f, true)); g.setColour (col::faint); for (int m = 0; m < NMX; ++m) g.drawText (juce::String (m + 1), RX + 3 + (m / 6) * 278, MY + 263 + (m % 6) * 25, 17, 23, juce::Justification::centredRight);
    }
    if (modView.isVisible()) { for (int l = 0; l < NLFO; ++l) drawPanel (g, { 8 + (l % 2) * 560, MY + (l / 2) * 229, 556, 226 }, "LFO " + juce::String (l + 1), col::cyan); drawPanel (g, { 1130, MY, 662, 684 }, "MOD MATRIX", col::cyan); g.setColour (col::dim); g.setFont (font (13, true)); for (int m = 0; m < NMX; ++m) g.drawText (juce::String (m + 1), 1134, MY + 40 + m * 54, 24, 30, juce::Justification::centredRight); }
    g.setColour (col::panel); g.fillRect (0, 1127, W, 23); g.setColour (c.hint.isEmpty() ? col::faint : col::text); g.setFont (font (13)); g.drawText (c.hint.isEmpty() ? juce::String ("Predji misem preko bilo koje kontrole za opis i vrijednost.   Glasovi rutirani na OUT = FX bus prolaze kroz FX Drive > Ring > Crusher > Compressor > Delay.") : c.hint, 12, 1127, W - 24, 22, juce::Justification::centredLeft);
}

// =================================================================== Editor
Editor::Editor (Proc& x) : juce::AudioProcessorEditor (x), panel (x), p (x)
{
    addAndMakeVisible (panel); setResizable (true, true); getConstrainer()->setFixedAspectRatio ((double) Panel::W / Panel::H); setResizeLimits (720, 460, 2700, 1725);
    panel.setScale = [this] (float s) { p.uiScale = s; setSize (juce::roundToInt (Panel::W * s), juce::roundToInt (Panel::H * s)); };
    float s = p.uiScale; if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) s = juce::jmin (s, (float) d->userArea.getWidth() * .98f / Panel::W, (float) d->userArea.getHeight() * .93f / Panel::H); s = juce::jmax (.4f, s);
    setSize (juce::roundToInt (Panel::W * s), juce::roundToInt (Panel::H * s)); startTimerHz (30);
}
void Editor::resized() { const float s = (float) getWidth() / Panel::W; panel.setTransform (juce::AffineTransform::scale (s)); panel.setTopLeftPosition (0, 0); if (std::abs (s - p.uiScale) > .003f) p.uiScale = s; }
