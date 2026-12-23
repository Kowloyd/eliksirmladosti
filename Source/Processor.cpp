#include "Processor.h"
#include "Editor.h"
using namespace lxr;

XParam::XParam (int i)
    : juce::RangedAudioParameter (juce::ParameterID (defs()[(size_t) i].id, 1), defs()[(size_t) i].name),
      idx (i), d (defs()[(size_t) i]), v (d.norm (d.def)),
      range (d.lo, d.hi, [this] (float, float, float n) { return d.denorm (n); }, [this] (float, float, float x) { return d.norm (x); },
             [this] (float, float, float x) { return d.discrete() ? std::round (juce::jlimit (d.lo, d.hi, x)) : juce::jlimit (d.lo, d.hi, x); }) {}

float XParam::getValueForText (const juce::String& t) const
{
    if (d.discrete() && d.map != Map::Int)
        for (int k = (int) d.lo; k <= (int) d.hi; ++k) if (t.trim().equalsIgnoreCase (juce::String (textFor (idx, (float) k)))) return d.norm ((float) k);
    if (d.group == "MIDI") for (int k = 0; k < 128; ++k) if (t.trim().equalsIgnoreCase (juce::String (textFor (idx, (float) k)))) return d.norm ((float) k);
    float x = t.getFloatValue(); auto l = t.toLowerCase();
    if (l.trim() == "off") return 1.f;                 // Noise Decay "Off"
    if (d.unit == "Hz" && l.contains ("k")) x *= 1000; else if (d.unit == "ms" && l.contains ("s") && ! l.contains ("ms")) x *= 1000;
    return d.norm (x);
}

juce::AudioProcessor::BusesProperties Proc::buses()
{
    auto b = BusesProperties().withOutput ("Main", juce::AudioChannelSet::stereo(), true);
    for (auto* n : voiceNames) b = b.withOutput (n, juce::AudioChannelSet::stereo(), false);
    return b;
}

Proc::Proc() : juce::AudioProcessor (buses()), params ((size_t) TOTAL, nullptr), norm ((size_t) TOTAL, 0.f)
{
    using Group = juce::AudioProcessorParameterGroup;
    auto addRange = [this] (Group& g, int a, int b) { for (int i = a; i < b; ++i) if (defs()[(size_t) i].exists) { auto p = std::make_unique<XParam> (i); params[(size_t) i] = p.get(); g.addChild (std::move (p)); } };
    for (int v = 0; v < NV; ++v) { auto g = std::make_unique<Group> ("voice" + juce::String (v + 1), voiceNames[v], " | "); addRange (*g, vi (v, 0), vi (v + 1, 0)); addParameterGroup (std::move (g)); }
    { auto g = std::make_unique<Group> ("global", "Global", " | "); addRange (*g, G0, L0); addParameterGroup (std::move (g)); }
    { auto g = std::make_unique<Group> ("lfo", "LFO", " | "); addRange (*g, L0, M0); addParameterGroup (std::move (g)); }
    { auto g = std::make_unique<Group> ("matrix", "Matrix", " | "); addRange (*g, M0, TOTAL); addParameterGroup (std::move (g)); }
    for (auto& c : cc) c = -1;

    // pocetno stanje: fabricki kit + 16 paterna
    for (size_t i = 0; i < factoryPatterns.size(); ++i) loadFactoryPattern (factoryPatterns[i], seq().pat[i]);
    std::vector<float> n ((size_t) TOTAL, 0.f); kitToNorm (factoryKits[2], n.data()); applyKit (n, factoryKits[2].name);
    kitToNorm (factoryKits[3], n.data()); loadKitB (n, factoryKits[3].name);
    rememberPattern();
    setLatencySamples (12);
    startTimerHz (60);
}
Proc::~Proc() { stopTimer(); }

void Proc::prepareToPlay (double sr, int bs)
{
    maxBlock = juce::jmax (64, bs); engine.prepare (sr, maxBlock);
    scratch.setSize (2 + 2 * NV, maxBlock); load.reset (sr, bs);
}
bool Proc::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto m = l.getMainOutputChannelSet(); if (m != juce::AudioChannelSet::stereo() && m != juce::AudioChannelSet::mono()) return false;
    for (int i = 1; i < l.outputBuses.size(); ++i) { auto& b = l.outputBuses.getReference (i); if (! b.isDisabled() && b != juce::AudioChannelSet::stereo() && b != juce::AudioChannelSet::mono()) return false; }
    return true;
}
void Proc::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& m)  { render (b, m); }
void Proc::processBlock (juce::AudioBuffer<double>& b, juce::MidiBuffer& m) { render (b, m); }

template <class T> void Proc::render (juce::AudioBuffer<T>& buf, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd; const int N = buf.getNumSamples();
    juce::AudioProcessLoadMeasurer::ScopedTimer st (load, N);
    for (int i = 0; i < TOTAL; ++i) if (auto* p = params[(size_t) i]) norm[(size_t) i] = p->getValue();

    Transport tp;
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition())
    {
        if (auto b = pos->getBpm()) tp.hostBpm = *b;
        if (auto q = pos->getPpqPosition()) { tp.hostPpq = *q; tp.hostValid = true; }
        tp.hostPlaying = pos->getIsPlaying();
    }
    int nm = 0;
    for (const auto md : midi)
    {
        if (md.numBytes < 1 || md.numBytes > 3 || nm >= (int) msgs.size()) continue;
        MidiMsg m { md.samplePosition, md.data[0], md.numBytes > 1 ? md.data[1] : (uint8_t) 0, md.numBytes > 2 ? md.data[2] : (uint8_t) 0 };
        msgs[(size_t) nm++] = m;
        if ((m.st & 0xF0) == 0xB0 && m.d1 < 120)
        {
            if (learn >= 0) { int p = learn.exchange (-1); for (auto& c : cc) if (c == p) c = -1; cc[m.d1] = p; }
            if (cc[m.d1] >= 0) { auto w = ccFifo.write (1); w.forEach ([&] (int k) { ccData[(size_t) k] = { cc[m.d1].load(), m.d2 / 127.f }; }); }
        }
    }
    midi.clear();

    auto mainB = getBusBuffer (buf, false, 0); const int mc = mainB.getNumChannels();
    int start = 0, mi0 = 0;
    std::array<MidiMsg, 256> part;
    while (start < N)
    {
        const int n = juce::jmin (maxBlock, N - start); scratch.clear (0, n);
        int pn = 0; while (mi0 < nm && msgs[(size_t) mi0].time < start + n) { if (pn < 256) { part[(size_t) pn] = msgs[(size_t) mi0]; part[(size_t) pn].time = juce::jmax (0, part[(size_t) pn].time - start); ++pn; } ++mi0; }
        float* out[2] { scratch.getWritePointer (0), scratch.getWritePointer (1) }; float* dir[NV][2];
        for (int v = 0; v < NV; ++v) { auto* b = getBus (false, v + 1); bool on = b != nullptr && b->isEnabled(); for (int c = 0; c < 2; ++c) dir[v][c] = on ? scratch.getWritePointer (2 + 2 * v + c) : nullptr; }
        engine.process (norm.data(), tp, part.data(), pn, out, dir, n);
        auto copy = [&] (juce::AudioBuffer<T>& d, int src) { const int c = d.getNumChannels(); if (c == 1) for (int i = 0; i < n; ++i) d.setSample (0, start + i, (T) (.5f * (scratch.getSample (src, i) + scratch.getSample (src + 1, i)))); else for (int q = 0; q < juce::jmin (2, c); ++q) { auto* w = d.getWritePointer (q) + start; auto* r = scratch.getReadPointer (src + q); for (int i = 0; i < n; ++i) w[i] = (T) r[i]; } };
        if (mc > 0) copy (mainB, 0);
        for (int v = 0; v < NV; ++v) if (dir[v][0]) { auto b = getBusBuffer (buf, false, v + 1); copy (b, 2 + 2 * v); }
        tp.hostPpq += n * (tp.hostBpm > 0 ? tp.hostBpm : 120.0) / 60.0 / getSampleRate(); start += n;
    }
    engine.cpu = (float) load.getLoadAsProportion();
}

void Proc::timerCallback()
{
    auto r = ccFifo.read (ccFifo.getNumReady());
    r.forEach ([&] (int k) { auto [p, x] = ccData[(size_t) k]; if (auto* q = par (p)) { q->beginChangeGesture(); q->setValueNotifyingHost (x); q->endChangeGesture(); engine.touchVal = x; engine.touch = p; touchUntil = juce::Time::getMillisecondCounterHiRes() + 250; } });
    if (touchUntil > 0 && juce::Time::getMillisecondCounterHiRes() > touchUntil) { engine.touch = -1; touchUntil = 0; }
    if (engine.songEnded) { engine.songEnded = 0; if (auto* p = par (gi (gPlay))) if (p->getValue() > .5f) p->setValueNotifyingHost (0); }
}
void Proc::touched (int p, float n, bool down) { engine.touchVal = n; engine.touch = down ? p : -1; touchUntil = 0; }

// ------------------------------------------------------------------ kitovi
std::vector<float> Proc::kitNorm() const
{
    std::vector<float> n ((size_t) TOTAL, 0.f); const float mo = par (gi (gMorph))->getValue();
    for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i))
    {
        float x = p->getValue(); const int sc = i < G0 ? i / VP_N : 6;
        if (mo > 0 && p->d.kit && par (gi (gScope1 + sc))->getValue() > .5f) { float b = engine.kitB[(size_t) i]; x = p->d.discrete() ? (mo < .5f ? x : b) : x + (b - x) * mo; }
        n[(size_t) i] = x;
    }
    return n;
}
void Proc::applyKit (const std::vector<float>& n, const juce::String& name, bool remember)
{
    for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) if (p->d.kit && p->getValue() != n[(size_t) i]) p->setValueNotifyingHost (n[(size_t) i]);
    kitName = name; if (remember) kitSnap = n;
}
void Proc::loadKitB (const std::vector<float>& n, const juce::String& name) { for (int i = 0; i < TOTAL; ++i) engine.kitB[(size_t) i] = n[(size_t) i]; kitBName = name; }
void Proc::rememberPattern() { patSnapIdx = seq().cur; patSnap = seq().pat[patSnapIdx]; }
void Proc::reload() { if (! kitSnap.empty()) applyKit (kitSnap, kitName, false); seq().pat[patSnapIdx] = patSnap; }

// ------------------------------------------------------------------ XML
static juce::String valText (int i, float n)      // odredista se cuvaju po ID-u, da dodavanje parametara ne pokvari stare presete
{
    auto& d = defs()[(size_t) i]; float v = d.denorm (n); int k = (int) std::lround (v);
    if (d.map == Map::Dest)      return k > 0 && defs()[(size_t) k - 1].exists ? "@" + juce::String (defs()[(size_t) k - 1].id) : juce::String ("0");
    if (d.map == Map::LocalDest) return k > 0 && defs()[(size_t) vi (i / VP_N, k - 1)].exists ? "@" + juce::String (defs()[(size_t) vi (i / VP_N, k - 1)].id) : juce::String ("0");
    return juce::String (v, 6);
}
static float valFrom (int i, const juce::String& t)
{
    auto& d = defs()[(size_t) i];
    if (t.startsWithChar ('@')) { int k = indexOfId (t.substring (1).toStdString()); if (k < 0) return d.norm (0); return d.norm ((float) (d.map == Map::LocalDest ? k % VP_N + 1 : k + 1)); }
    return d.norm (t.getFloatValue());
}
// U projektu/stanju se uz citljivu vrijednost cuva i tacna normalizovana, da se ponovnim snimanjem nista ne pomjera
static void addExact (juce::XmlElement& e, int i, float n) { if (! defs()[(size_t) i].discrete()) e.setAttribute ("n", juce::String ((double) n, 9)); }
static float readVal (const juce::XmlElement& e, int i) { return e.hasAttribute ("n") ? juce::jlimit (0.f, 1.f, e.getStringAttribute ("n").getFloatValue()) : valFrom (i, e.getStringAttribute ("v")); }
std::unique_ptr<juce::XmlElement> Proc::kitXml (const std::vector<float>& n, const juce::String& name, bool exact) const
{
    auto x = std::make_unique<juce::XmlElement> ("LXRXKit"); x->setAttribute ("version", 1); x->setAttribute ("name", name);
    for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) if (p->d.kit) { auto* e = x->createNewChildElement ("P"); e->setAttribute ("id", juce::String (p->d.id)); e->setAttribute ("v", valText (i, n[(size_t) i])); if (exact) addExact (*e, i, n[(size_t) i]); }
    return x;
}
std::vector<float> Proc::kitFromXml (const juce::XmlElement& x) const
{
    std::vector<float> n ((size_t) TOTAL, 0.f); for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) n[(size_t) i] = p->getDefaultValue();
    for (auto* e : x.getChildWithTagNameIterator ("P")) { int i = indexOfId (e->getStringAttribute ("id").toStdString()); if (i >= 0) n[(size_t) i] = readVal (*e, i); }
    return n;
}
std::unique_ptr<juce::XmlElement> Proc::patternXml (const Pattern& p)
{
    auto x = std::make_unique<juce::XmlElement> ("LXRXPattern"); x->setAttribute ("version", 1);
    for (int t = 0; t < NT; ++t)
    {
        auto* e = x->createNewChildElement ("T"); e->setAttribute ("n", t); e->setAttribute ("len", (int) p.t[t].len); e->setAttribute ("speed", (int) p.t[t].speed); juce::String s;
        for (int i = 0; i < NSTEP; ++i)
        {
            auto& q = p.t[t].s[i]; if (q.isDefault()) continue;
            s << i; for (int k : { (int) q.on, (int) q.vel, (int) q.note, (int) q.prob, (int) q.micro, (int) q.flam, (int) q.ratch, (int) q.cond, (int) q.skip }) s << "," << k;
            for (auto& l : q.lock) { int d = l.dest; if (d > 0 && d <= TOTAL && defs()[(size_t) d - 1].exists) s << "," << juce::String (defs()[(size_t) d - 1].id) << "=" << juce::String ((double) (float) l.val, 9); }
            s << " ";
        }
        e->setAttribute ("steps", s.trim());
    }
    return x;
}
void Proc::patternFromXml (const juce::XmlElement& x, Pattern& out)
{
    Pattern p;
    for (auto* e : x.getChildWithTagNameIterator ("T"))
    {
        int t = e->getIntAttribute ("n", -1); if (t < 0 || t >= NT) continue;
        p.t[t].len = (uint8_t) juce::jlimit (1, NSTEP, e->getIntAttribute ("len", 16)); p.t[t].speed = (uint8_t) juce::jlimit (0, 11, e->getIntAttribute ("speed", 5));
        for (auto& tok : juce::StringArray::fromTokens (e->getStringAttribute ("steps"), " ", ""))
        {
            auto f = juce::StringArray::fromTokens (tok, ",", ""); if (f.size() < 10) continue; int i = f[0].getIntValue(); if (i < 0 || i >= NSTEP) continue;
            auto lim = [&] (int k, int a, int b) { return juce::jlimit (a, b, f[k].getIntValue()); }; Step& q = p.t[t].s[i];
            q.on = (uint8_t) lim (1, 0, 1); q.vel = (uint8_t) lim (2, 1, 127); q.note = (uint8_t) lim (3, 0, 127); q.prob = (uint8_t) lim (4, 0, 100); q.micro = (int8_t) lim (5, -7, 7);
            q.flam = (uint8_t) lim (6, 0, 60); q.ratch = (uint8_t) lim (7, 1, 8); q.cond = (uint8_t) lim (8, 0, 12); q.skip = (uint8_t) lim (9, 0, 1);
            for (int k = 10; k < f.size(); ++k) { int d = indexOfId (f[k].upToFirstOccurrenceOf ("=", false, false).toStdString()); if (d >= 0) q.setLock (d + 1, juce::jlimit (0.f, 1.f, f[k].fromFirstOccurrenceOf ("=", false, false).getFloatValue())); }
        }
    }
    out = p;
}
std::unique_ptr<juce::XmlElement> Proc::projectXml() const
{
    auto x = std::make_unique<juce::XmlElement> ("LXRXProject"); x->setAttribute ("version", 1); x->setAttribute ("kitName", kitName); x->setAttribute ("scale", uiScale); x->setAttribute ("pattern", (int) engine.seq.cur);
    auto* g = x->createNewChildElement ("Params"); for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) { if (i == gi (gPlay) || i == gi (gFill)) continue; auto* e = g->createNewChildElement ("P"); e->setAttribute ("id", juce::String (p->d.id)); e->setAttribute ("v", valText (i, p->getValue())); addExact (*e, i, p->getValue()); }
    std::vector<float> b ((size_t) TOTAL); for (int i = 0; i < TOTAL; ++i) b[(size_t) i] = engine.kitB[(size_t) i]; auto kb = kitXml (b, kitBName, true); kb->setTagName ("KitB"); x->addChildElement (kb.release());
    auto* ps = x->createNewChildElement ("Patterns"); for (int i = 0; i < NPAT; ++i) if (! engine.seq.pat[i].empty()) { auto p = patternXml (engine.seq.pat[i]); p->setAttribute ("slot", i); ps->addChildElement (p.release()); }
    juce::String s; for (auto& q : engine.seq.song) s << (int) q << " "; x->setAttribute ("song", s.trim());
    juce::String c; for (int i = 0; i < 128; ++i) if (int p = cc[(size_t) i]; p >= 0) c << i << "=" << juce::String (defs()[(size_t) p].id) << " "; x->setAttribute ("cc", c.trim());
    return x;
}
void Proc::projectFromXml (const juce::XmlElement& x)
{
    if (! x.hasTagName ("LXRXProject")) return;
    std::vector<float> n ((size_t) TOTAL, 0.f); for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) n[(size_t) i] = p->getDefaultValue();
    if (auto* g = x.getChildByName ("Params")) for (auto* e : g->getChildWithTagNameIterator ("P")) { int i = indexOfId (e->getStringAttribute ("id").toStdString()); if (i >= 0) n[(size_t) i] = readVal (*e, i); }
    n[(size_t) gi (gPlay)] = 0; n[(size_t) gi (gFill)] = 0;
    for (int i = 0; i < TOTAL; ++i) if (auto* p = par (i)) if (p->getValue() != n[(size_t) i]) p->setValueNotifyingHost (n[(size_t) i]);
    kitSnap = n; kitName = x.getStringAttribute ("kitName", "Init"); uiScale = juce::jlimit (.5f, 2.f, (float) x.getDoubleAttribute ("scale", 1));
    if (auto* k = x.getChildByName ("KitB")) loadKitB (kitFromXml (*k), k->getStringAttribute ("name"));
    if (auto* ps = x.getChildByName ("Patterns"))
    {
        std::array<bool, NPAT> got {}; for (auto* p : ps->getChildIterator()) { int i = p->getIntAttribute ("slot", -1); if (i >= 0 && i < NPAT) { patternFromXml (*p, seq().pat[i]); got[(size_t) i] = true; } }
        for (int i = 0; i < NPAT; ++i) if (! got[(size_t) i]) seq().pat[i] = Pattern();
    }
    auto so = juce::StringArray::fromTokens (x.getStringAttribute ("song"), " ", ""); for (int i = 0; i < NSONG; ++i) seq().song[i] = (int16_t) (i < so.size() ? juce::jlimit (-2, NPAT - 1, so[i].getIntValue()) : SONG_END);
    for (auto& c : cc) c = -1;
    for (auto& t : juce::StringArray::fromTokens (x.getStringAttribute ("cc"), " ", "")) { int c = t.getIntValue(), p = indexOfId (t.fromFirstOccurrenceOf ("=", false, false).toStdString()); if (c >= 0 && c < 128 && p >= 0) cc[(size_t) c] = p; }
    if (! engine.playing) seq().cur = juce::jlimit (0, NPAT - 1, x.getIntAttribute ("pattern")); else seq().queued = juce::jlimit (0, NPAT - 1, x.getIntAttribute ("pattern"));
    patSnapIdx = juce::jlimit (0, NPAT - 1, x.getIntAttribute ("pattern")); patSnap = seq().pat[patSnapIdx];
}
void Proc::getStateInformation (juce::MemoryBlock& m) { copyXmlToBinary (*projectXml(), m); }
void Proc::setStateInformation (const void* d, int n) { if (auto x = getXmlFromBinary (d, n)) projectFromXml (*x); }

juce::AudioProcessorEditor* Proc::createEditor() { return new Editor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Proc(); }
