// Samostalni test DSP motora (bez JUCE-a): ./engine_test [folder za WAV]
#include "../Source/Engine.h"
#include "../Source/Factory.h"
#include <cstdio>
#include <chrono>
#include <cstdlib>
#include <new>
using namespace lxr;
static bool guard = false; static long allocs = 0;
void* operator new (size_t n) { if (guard) ++allocs; return std::malloc (n); }
void* operator new[] (size_t n) { if (guard) ++allocs; return std::malloc (n); }
void operator delete (void* p) noexcept { std::free (p); }  void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, size_t) noexcept { std::free (p); } void operator delete[] (void* p, size_t) noexcept { std::free (p); }
static int fails = 0;
#define CHECK(c, ...) do { if (! (c)) { ++fails; printf ("FAIL %s: ", #c); printf (__VA_ARGS__); puts (""); } } while (0)
static void wav (const std::string& f, const std::vector<float>& L, const std::vector<float>& R, int sr)
{
    FILE* o = fopen (f.c_str(), "wb"); if (! o) return; uint32_t n = (uint32_t) L.size() * 4, x; uint16_t s;
    auto w4 = [&] (uint32_t v) { x = v; fwrite (&x, 4, 1, o); }; auto w2 = [&] (int v) { s = (uint16_t) v; fwrite (&s, 2, 1, o); };
    fwrite ("RIFF", 1, 4, o); w4 (36 + n); fwrite ("WAVEfmt ", 1, 8, o); w4 (16); w2 (1); w2 (2); w4 ((uint32_t) sr); w4 ((uint32_t) sr * 4); w2 (4); w2 (16); fwrite ("data", 1, 4, o); w4 (n);
    for (size_t i = 0; i < L.size(); ++i) { w2 ((int16_t) (std::clamp (L[i], -1.f, 1.f) * 32767)); w2 ((int16_t) (std::clamp (R[i], -1.f, 1.f) * 32767)); } fclose (o);
}
struct Host
{
    Engine e; std::vector<float> norm, L, R; int sr, bs; double ppq = 0;
    Host (int s = 48000, int b = 256) : norm (TOTAL), sr (s), bs (b) { for (int i = 0; i < TOTAL; ++i) if (defs()[(size_t) i].exists) norm[(size_t) i] = defs()[(size_t) i].norm (defs()[(size_t) i].def); e.prepare (s, b); }
    void set (const char* id, float v) { int i = indexOfId (id); if (i < 0) { printf ("nema %s\n", id); ++fails; return; } norm[(size_t) i] = defs()[(size_t) i].norm (v); }
    void run (int n, bool host = false, const std::vector<MidiMsg>& m = {}, bool keep = true)
    {
        bool f = true;
        for (int d = 0; d < n; d += bs)
        {
            int k = std::min (bs, n - d); std::vector<float> a ((size_t) k), b ((size_t) k); float* o[2] { a.data(), b.data() };
            Transport t; t.hostValid = host; t.hostPlaying = host; t.hostBpm = host ? 120 : 0; t.hostPpq = ppq;
            guard = true; e.process (norm.data(), t, m.data(), f ? (int) m.size() : 0, o, nullptr, k); guard = false; f = false;
            ppq += k * 120.0 / 60 / sr; if (keep) { L.insert (L.end(), a.begin(), a.end()); R.insert (R.end(), b.begin(), b.end()); }
        }
    }
    float peak() const { float p = 0; for (float x : L) { if (! std::isfinite (x)) return 1e9f; p = std::max (p, std::abs (x)); } for (float x : R) p = std::max (p, std::abs (x)); return p; }
    float rms (size_t a, size_t b) const { double s = 0; for (size_t i = a; i < b && i < L.size(); ++i) s += L[i] * L[i] + R[i] * R[i]; return (float) std::sqrt (s / (2.0 * (double) (b - a))); }
    void clear() { L.clear(); R.clear(); }
};
static double centroid (const std::vector<float>& x, int sr) // gruba mjera svjetline (zero-crossing energija razlike)
{ double a = 0, b = 0; for (size_t i = 1; i < x.size(); ++i) { double d = x[i] - x[i - 1]; a += d * d; b += x[i] * x[i]; } return b > 0 ? sr / (2 * PI) * std::sqrt (a / b) : 0; }

int main (int argc, char** argv)
{
    std::string dir = argc > 1 ? argv[1] : "";
    // 1. svaki glas svakog kita: cuje se, stabilan, zavrsava se
    printf ("%-16s", "kit"); for (auto* v : voiceNames) printf (" %16s", v); puts ("   (peak / rms dB / Hz)");
    for (auto& k : factoryKits)
    {
        printf ("%-16s", k.name);
        for (int v = 0; v < 6; ++v)
        {
            Host h; kitToNorm (k, h.norm.data()); h.set ("limit", 0); h.set ("master", 0); h.run (4800); h.clear(); h.e.trig[v] = 120; h.run (48000 * 5);
            float p = h.peak(); double r = 20 * std::log10 (h.rms (0, 9600) + 1e-9); printf (" %4.2f/%5.1f/%5.0f", p, r, centroid (std::vector<float> (h.L.begin(), h.L.begin() + 9600), 48000));
            CHECK (p > .08f && p < 1.6f, "%s glas %d peak %f", k.name, v + 1, p); CHECK (h.rms (48000 * 5 - 4800, 48000 * 5) < .02f, "%s glas %d ne utihne", k.name, v + 1);
        }
        puts ("");
    }
    // 2. kitovi + paterni
    for (size_t i = 0; i < factoryKits.size(); ++i)
    {
        Host h; kitToNorm (factoryKits[i], h.norm.data()); static const int pm[] { 15, 1, 0, 7, 8, 7, 3, 9, 8, 10, 2, 5, 4, 14, 0, 6 }; loadFactoryPattern (factoryPatterns[(size_t) pm[i]], h.e.seq.pat[0]);
        h.set ("play", 1); h.set ("tempo", i == 1 ? 92 : i == 11 ? 172 : 128); h.run (48000 * 8);
        printf ("%-16s mix peak %.2f rms %.1f dB\n", factoryKits[i].name, h.peak(), 20 * std::log10 (h.rms (0, h.L.size()) + 1e-9)); CHECK (h.peak() < 1.0f && h.peak() > .2f, "mix %s %f", factoryKits[i].name, h.peak());
        if (! dir.empty()) wav (dir + "/" + factoryKits[i].name + ".wav", h.L, h.R, 48000);
    }
    // 3. tacnost sekvencera: broj i pozicija udaraca, vise velicina bloka, host i interno
    for (int bs : { 17, 64, 512, 1024 }) for (bool host : { false, true })
    {
        Host h (48000, bs); h.set ("tempo", 120); h.set ("v1_aeDec", 20); h.set ("v1_trLevel", 0); h.set ("sync", 0); if (! host) h.set ("play", 1);
        for (int i = 0; i < 16; i += 4) h.e.seq.pat[0].t[0].s[i].on = (uint8_t) 1;
        h.run (48000 * 4, host); int hits = 0; double worst = 0; size_t i = 0;
        while (i < h.L.size()) { if (std::abs (h.L[i]) > .01f) { worst = std::max (worst, std::abs ((double) i - hits * 24000.0)); ++hits; i += 12000; } else ++i; }
        CHECK (hits == 8, "bs %d host %d udaraca %d", bs, host, hits); CHECK (worst < 40, "bs %d kasni %f", bs, worst);
    }
    // 4. polimetrija, brzina, ratchet, vjerovatnoca, uslovi, swing, skip, song
    auto count = [] (auto setup, int beats16) { Host h (48000, 128); h.set ("tempo", 150); setup (h); int c = 0; auto& s = h.e.seq; for (auto& t : s.pat[0].t) (void) t;
        s.start (0, false); double p = 0; for (int i = 0; i < beats16 * 8; ++i) { s.process (p, p + .125, 100, h.norm[(size_t) gi (gSwing)] * 100, false, 0, 1, [&] (Event, double = 0) { ++c; }); p += .125; } return c; };
    int c;
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.len = (uint8_t) 5; t.s[0].on = (uint8_t) 1; }, 80); CHECK (c == 16, "len5 %d", c);
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.speed = (uint8_t) 9; t.s[0].on = (uint8_t) 1; }, 64); CHECK (c == 8, "2x %d", c);
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.s[3].on = (uint8_t) 1; t.s[3].ratch = (uint8_t) 4; }, 64); CHECK (c == 16, "ratchet %d", c);
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.s[3].on = (uint8_t) 1; t.s[3].prob = (uint8_t) 50; }, 16 * 400); CHECK (c > 150 && c < 250, "prob %d", c);
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.s[0].on = (uint8_t) 1; t.s[0].cond = (uint8_t) 7; }, 16 * 8); CHECK (c == 2, "uslov 2:4 %d", c);
    c = count ([] (Host& h) { auto& t = h.e.seq.pat[0].t[1]; t.s[0].on = (uint8_t) 1; t.s[5].skip = (uint8_t) 1; }, 15 * 4); CHECK (c == 4, "skip %d", c);
    for (int m = -7; m <= 7; ++m) { c = count ([m] (Host& h) { auto& t = h.e.seq.pat[0].t[2]; h.set ("swing", 100); for (auto& s : t.s) { s.on = (uint8_t) 1; s.micro = (int8_t) m; } }, 64); CHECK (c >= 63 && c <= 65, "micro %d -> %d", m, c); }
    {   // song: p0 p1 p0 END
        Host h; h.set ("tempo", 300); h.set ("play", 1); h.set ("song", 1); h.e.seq.song[0] = (int16_t) 0; h.e.seq.song[1] = (int16_t) 1; h.e.seq.song[2] = (int16_t) 0; h.e.seq.song[3] = (int16_t) SONG_END;
        std::string tr; for (int i = 0; i < 260; ++i) { h.run (256 * 2, false, {}, false); char ch = (char) ('0' + h.e.seq.cur); if (tr.empty() || tr.back() != ch) tr += ch; } CHECK (tr == "010" && h.e.songEnded, "song %s ended %d idx %d pos %f", tr.c_str(), (int) h.e.songEnded, h.e.seq.songIdx, h.e.seq.pos);
    }
    {   // red cekanja: patern se mijenja na granici
        Host h; h.set ("tempo", 120); h.set ("play", 1); h.run (48000, false, {}, false); h.e.seq.queued = 3; h.run (24000, false, {}, false); CHECK (h.e.seq.cur == 0, "prerano"); h.run (24000 + 512, false, {}, false); CHECK (h.e.seq.cur == 3, "nije presao");
    }
    {   // parameter lock mijenja samo taj korak
        Host h; h.set ("v1_trLevel", 0); h.set ("play", 1); h.set ("tempo", 120); h.set ("v1_aeDec", 150); auto& t = h.e.seq.pat[0].t[0]; t.s[0].on = t.s[8].on = (uint8_t) 1; int iv = indexOfId ("v1_mxVol"); t.s[8].setLock (iv + 1, defs()[(size_t) iv].norm (-40)); h.run (96000);
        CHECK (h.rms (0, 9600) > 20 * h.rms (48000, 57600), "lock %f %f", h.rms (0, 9600), h.rms (48000, 57600));
    }
    {   // snimanje MIDI-ja
        Host h; h.set ("play", 1); h.set ("tempo", 120); h.e.recArm = 1; h.run (24000 + 300, false, {}, false); h.run (512, false, { { 0, 0x99, 38, 100 } }, false); auto& s = h.e.seq.pat[0].t[3].s[4]; CHECK (s.on && s.vel == 100, "snimanje");
    }
    {   // MIDI clock 100 bpm
        Host h (48000, 480); h.set ("sync", 2); std::vector<MidiMsg> m { { 0, 0xFA, 0, 0 } }; double nx = 0, per = 48000 * 60.0 / 100 / 24; for (int b = 0; b < 600; ++b) { while (nx < (b + 1) * 480.0) { m.push_back ({ (int) (nx - b * 480.0), 0xF8, 0, 0 }); nx += per; } h.run (480, false, m, false); m.clear(); }
        CHECK (std::abs (h.e.bpmNow - 100) < 1, "clk bpm %f", (float) h.e.bpmNow); CHECK (std::abs (h.e.seq.pos - 600 * 480 / (48000 * 60.0 / 100 / 4)) < .3, "clk pos %f", h.e.seq.pos);
    }
    {   // morf: krajnje tacke
        Host a, b; std::vector<float> nb = b.norm; kitToNorm (factoryKits[3], nb.data()); for (int i = 0; i < TOTAL; ++i) a.e.kitB[(size_t) i] = nb[(size_t) i]; a.set ("morph", 100); b.norm = nb; for (auto* h : { &a, &b }) { h->run (9600, false, {}, false); h->e.trig[0] = 100; h->run (24000); }
        double d = 0; for (size_t i = 0; i < a.L.size(); ++i) d = std::max (d, (double) std::abs (a.L[i] - b.L[i])); CHECK (d < 1e-3, "morf %f", d);
    }
    // 5. svaki kontinualni parametar glasa zaista mijenja zvuk
    {
        int dead = 0; for (int v = 0; v < 6; ++v) for (int p = 0; p < VP_N; ++p)
        {
            auto& d = defs()[(size_t) vi (v, p)]; if (! d.exists) continue; double diff = 0;
            std::vector<float> ref;
            for (int k = 0; k < 2; ++k)
            {
                Host h; auto id = [&] (const char* q) { return "v" + std::to_string (v + 1) + "_" + q; };
                // aktiviraj sve sekcije da bi se efekat cuo
                for (auto kv : std::vector<std::pair<const char*, float>> { { "o1Level", 60 }, { "o1Wave", 4 }, { "o2Wave", 4 }, { "o2Level", 40 }, { "fmAmt", 30 }, { "fmFb", 20 }, { "o3Amt", 30 }, { "nzLevel", 30 }, { "trLevel", 60 }, { "peAmt", 10 }, { "peFm", 40 }, { "aeMode", 1 }, { "aeAtt", 2 }, { "trWave", 8 }, { "meAmt", 40 }, { "meSus", 30 }, { "fiType", 0 }, { "fiFreq", 1500 }, { "fiRes", 40 }, { "fiEnv", 30 }, { "vlAmt", 30 }, { "dsAmt", 20 }, { "aeRpt", 0 }, { "shAtt", 20 }, { "shSus", 20 } })
                    { int i = indexOfId (id (kv.first)); if (i >= 0) h.norm[(size_t) i] = defs()[(size_t) i].norm (kv.second); }
                for (auto* q : { "meDest", "vlDest" }) h.set (id (q).c_str(), (float) (nzLevel + 1));
                if (k) { float& x = h.norm[(size_t) vi (v, p)]; if (p == meDest || p == vlDest) x = d.norm (fiFreq + 1); else if (p == mxOut) x = .5f; else if (p == dsBits) x = .2f; else if (p == fmRatio) x = .7f; else x = x > .5f ? x - .35f : x + .35f; if (d.map == Map::Choice && d.hi == 1) x = h.norm[(size_t) vi (v, p)] > .5f ? 1 : 0; if (d.discrete() && d.denorm (x) == d.denorm (0) ) {} if (p == aeMode) x = 0; if (p == fmMode) x = 0; if (p == fiRoute || p == mxMute) x = 1; if (p == mxSolo) x = 1; }
                if (p == mxOut) { h.set ("fxDrvOn", 1); h.set ("fxDrvAmt", 80); }
                h.run (2400, false, {}, false); if (v == 5 && p == aeDec2) h.e.trig[6] = 70; else h.e.trig[v] = 70; if (p == mxSolo) h.e.trig[v ? 0 : 1] = 100; h.run (24000); std::vector<float> o = h.L; o.insert (o.end(), h.R.begin(), h.R.end());
                if (! k) ref = o; else for (size_t i = 0; i < o.size(); ++i) diff = std::max (diff, (double) std::abs (o[i] - ref[i]));
            }
            if (diff < 1e-3) { ++dead; printf ("  bez efekta: %s (%g)\n", d.id.c_str(), diff); }
        }
        CHECK (dead == 0, "mrtvih parametara %d", dead);
    }
    // 6. fuzz: slucajne vrijednosti, sve frekvencije
    Rng r; int bad = 0; for (int it = 0; it < 150; ++it)
    {
        Host h (it % 4 == 0 ? 44100 : it % 4 == 1 ? 48000 : it % 4 == 2 ? 96000 : 192000, 1 + (int) (r.uni() * 1000)); for (auto& x : h.norm) x = r.uni() < .2f ? (r.uni() < .5f ? 0.f : 1.f) : r.uni(); h.set ("play", 1); h.set ("sync", 1);
        for (auto& t : h.e.seq.pat[0].t) for (auto& s : t.s) { s.on = (uint8_t) (r.uni() < .5f); s.ratch = (uint8_t) (1 + r.next() % 8); s.flam = (uint8_t) (r.next() % 40); s.micro = (int8_t) ((int) (r.next() % 15) - 7); s.setLock (1 + (int) (r.next() % (unsigned) TOTAL), r.uni()); }
        for (int k = 0; k < 4; ++k) { h.run (h.sr / 8); for (auto& x : h.norm) if (r.uni() < .1f) x = r.uni(); h.set ("play", 1); } float p = h.peak(); if (p > 30) { ++bad; printf ("  fuzz %d peak %f\n", it, p); }
    }
    CHECK (bad == 0, "fuzz %d", bad); CHECK (allocs == 0, "alokacija na audio niti: %ld", allocs);
    // 7. CPU
    { Host h (48000, 128); kitToNorm (factoryKits[5], h.norm.data()); for (int v = 0; v < 6; ++v) h.set (("v" + std::to_string (v + 1) + "_aeDec").c_str(), 4000); loadFactoryPattern (factoryPatterns[7], h.e.seq.pat[0]); h.set ("play", 1); auto t = std::chrono::steady_clock::now(); h.run (48000 * 20, false, {}, false); double s = std::chrono::duration<double> (std::chrono::steady_clock::now() - t).count(); printf ("CPU: %.1f%% jednog jezgra (svih 6 glasova + FX, 48k)\n", s / 20 * 100); }
    printf ("%s (%d gresaka)\n", fails ? "NEUSPJEH" : "SVE OK", fails); return fails != 0;
}
