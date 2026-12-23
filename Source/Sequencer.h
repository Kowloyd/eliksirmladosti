// 7 traka x 64 koraka x 64 paterna + song. Sva polja su atomics: GUI pise, audio nit cita, bez lock-ova.
#pragma once
#include "Params.h"
#include "dsp/Modules.h"
#include <atomic>
#include <memory>

namespace lxr
{
template <class T> struct A   // relaxed atomic koji se moze kopirati
{
    std::atomic<T> v;
    A (T x = T()) : v (x) {}
    A (const A& o) : v (o.load()) {}
    A& operator= (const A& o) { v.store (o.load(), std::memory_order_relaxed); return *this; }
    A& operator= (T x) { v.store (x, std::memory_order_relaxed); return *this; }
    T load() const { return v.load (std::memory_order_relaxed); }
    operator T() const { return load(); }
};
constexpr int NSTEP = 64, NPAT = 64, NLOCK = 4, NSONG = 64;
constexpr int SONG_END = -1, SONG_LOOP = -2;

struct Lock { A<int16_t> dest { 0 }; A<float> val { 0.f }; };    // dest = indeks parametra + 1
struct Step
{
    A<uint8_t> on { 0 }, vel { 100 }, note { 60 }, prob { 100 }, flam { 0 }, ratch { 1 }, cond { 0 }, skip { 0 };
    A<int8_t> micro { 0 };
    Lock lock[NLOCK];
    bool isDefault() const { if (on || vel != 100 || note != 60 || prob != 100 || flam || ratch != 1 || cond || skip || micro) return false; for (auto& l : lock) if (l.dest) return false; return true; }
    int numLocks() const { int n = 0; for (auto& l : lock) n += l.dest != 0; return n; }
    bool setLock (int dest, float val)
    {
        for (auto& l : lock) if (l.dest == dest) { l.val = val; return true; }
        for (auto& l : lock) if (l.dest == 0) { l.val = val; l.dest = (int16_t) dest; return true; }
        return false;
    }
    void clearLock (int dest) { for (auto& l : lock) if (l.dest == dest) l.dest = (int16_t) 0; }
    float getLock (int dest, float dflt) const { for (auto& l : lock) if (l.dest == dest) return l.val; return dflt; }
};
struct Track { Step s[NSTEP]; A<uint8_t> len { 16 }, speed { 5 }; bool empty() const { for (auto& x : s) if (x.on) return false; return true; } };
struct Pattern
{
    Track t[NT];
    bool empty() const { for (auto& x : t) if (! x.empty()) return false; return true; }
    int length() const { int m = 1; for (auto& x : t) m = std::max (m, (int) x.len); return m; }
};

struct Event { double time = 0; int track = 0; float vel = 1, note = 0; int16_t pat = -1, step = -1; bool off = false, gate = false; };
struct EventQueue
{
    static constexpr int CAP = 512; Event e[CAP]; int n = 0;
    void push (const Event& x) { if (n < CAP) e[n++] = x; }
    void clear() { n = 0; }
    double nextTime() const { double m = 1e18; for (int i = 0; i < n; ++i) m = std::min (m, e[i].time); return m; }
    bool popDue (double now, Event& out)
    { int b = -1; for (int i = 0; i < n; ++i) if (e[i].time <= now && (b < 0 || e[i].time < e[b].time)) b = i; if (b < 0) return false; out = e[b]; for (int i = b; i + 1 < n; ++i) e[i] = e[i + 1]; --n; return true; }
    void dropSequenced() { int k = 0; for (int i = 0; i < n; ++i) if (e[i].pat < 0) e[k++] = e[i]; n = k; }
};

struct Sequencer
{
    std::unique_ptr<Pattern[]> pat { new Pattern[NPAT] };
    A<int16_t> song[NSONG];
    A<int> cur { 0 }, queued { -1 }, songPos { 0 };
    A<int> playStep[NT];
    A<int> fillOn { 0 };

    double pos = 0, origin = 0; bool running = false, ended = false; int songIdx = 0;
    double repStart = 0; int repMode = 0; long long skipK[NT]; Rng rng;

    Sequencer() { for (auto& s : song) s = (int16_t) SONG_END; for (auto& p : playStep) p = -1; for (auto& k : skipK) k = -1; }

    static double repeatLen (int m) { static const double r[] { 0, 16, 8, 4, 3, 2, 1, .5, .25 }; return r[m]; }

    void start (double p, bool songMode) { running = true; locate (p, songMode); }
    void stop() { running = false; for (auto& p : playStep) p = -1; if (queued >= 0) { cur = (int) queued; queued = -1; } }

    void locate (double p, bool songMode)
    {
        pos = p; ended = false; for (auto& k : skipK) k = -1;
        if (! songMode) { origin = 0; return; }
        // prodji kroz song od pocetka do trazene pozicije
        origin = 0; songIdx = 0; int guard = 0;
        while (guard++ < 100000)
        {
            int e = song[songIdx]; if (e < 0) { if (e == SONG_LOOP && songIdx > 0) { songIdx = 0; continue; } ended = true; break; }
            double l = pat[e].length(); cur = e; if (origin + l > p) break;
            origin += l; if (++songIdx >= NSONG) { songIdx = 0; }
        }
        songPos = songIdx;
    }
    bool nextInSong()     // false = kraj
    {
        for (int guard = 0; guard < 3; ++guard)
        {
            if (++songIdx >= NSONG) return false;
            int e = song[songIdx]; if (e == SONG_LOOP) { songIdx = -1; continue; }
            if (e == SONG_END) return false;
            cur = e; songPos = songIdx; return true;
        }
        return false;
    }

    // obradi interval [p0,p1) u 16-inama, n sample-ova; vraca false ako je song zavrsio
    template <class Push> bool process (double p0, double p1, int n, float swing, bool songMode, int repeat, int perfRatch, Push&& push)
    {
        if (ended) { pos = p1; for (auto& p : playStep) p = -1; return false; }
        if (p1 <= p0) return true;
        const double spu = n / (p1 - p0);                 // sample-ova po 16-ini
        double c = p0; int guard = 0;
        if (repeat != repMode) { repMode = repeat; if (repeat) { double r = repeatLen (repeat); repStart = origin + std::floor ((p0 - origin) / r) * r; } }
        while (c < p1 && guard++ < 64)
        {
            double plen = pat[cur].length();
            double k = std::floor ((c - origin) / plen + 1e-9), bound = origin + (k + 1) * plen, e = std::min (p1, bound);
            if (repMode)
            {
                double r = repeatLen (repMode), a = c; int g2 = 0;
                while (a < e && g2++ < 256)
                {
                    double w = std::floor ((a - repStart) / r + 1e-9), we = std::min (e, repStart + (w + 1) * r), m = repStart + (a - repStart - w * r);
                    emit (m, m + (we - a), (a - p0) * spu, spu, swing, perfRatch, push); a = we;
                }
            }
            else emit (c, e, (c - p0) * spu, spu, swing, perfRatch, push);
            if (bound <= p1 + 1e-7)      // tolerancija > zaokruzivanja u floor-u iznad
            {
                if (songMode) { if (! nextInSong()) { pos = p1; ended = true; return false; } origin = bound; }
                else if (queued >= 0) { cur = (int) queued; queued = -1; origin = bound; }
                if (origin == bound) for (auto& q : skipK) q = -1;
            }
            c = e;
        }
        pos = p1; return true;
    }

    template <class Push> void emit (double a, double b, double off, double spu, float swing, int perfRatch, Push&& push)
    {
        const int pi = cur; Pattern& P = pat[pi]; const bool fill = fillOn != 0;
        for (int tr = 0; tr < NT; ++tr)
        {
            Track& T = P.t[tr]; const double sp = speedVal[std::min<int> (T.speed, 11)]; const int len = std::clamp<int> (T.len, 1, NSTEP);
            uint8_t list[NSTEP]; int m = 0; for (int i = 0; i < len; ++i) if (! T.s[i].skip) list[m++] = (uint8_t) i;
            if (m == 0) { playStep[tr] = -1; continue; }
            const double ra = (a - origin) * sp, rb = (b - origin) * sp;
            playStep[tr] = list[(long long) std::max (0.0, std::floor (rb - 1e-9)) % m];
            for (long long k = std::max (0LL, (long long) std::floor (ra) - 2); k <= (long long) std::floor (rb) + 2; ++k)
            {
                const int si = list[k % m]; Step& s = T.s[si]; const bool on = s.on != 0;
                if (! on && ! fill) continue;
                double t = (double) k + ((k & 1) ? swing * .005 : 0.0) + (on ? s.micro * .125 : 0.0); if (t < 0) t = 0;
                if (t < ra || t >= rb) continue;
                if (skipK[tr] == k) { skipK[tr] = -1; continue; }
                int ratch = 1; float vel = s.vel / 127.f;
                if (on)
                {
                    const int c = s.cond; const long long cyc = k / m; bool ok = true;
                    static const int num[] { 0, 0, 1, 0, 1, 2, 0, 1, 2, 3 }, den[] { 1, 2, 2, 3, 3, 3, 4, 4, 4, 4 };
                    if (c < 10) ok = cyc % den[c] == num[c]; else if (c == 10) ok = cyc == 0; else ok = (c == 11) == fill;
                    if (! ok || rng.uni() * 100.f >= (float) s.prob) continue;
                    ratch = std::max<int> (1, s.ratch);
                }
                else    // slucajni fill na praznim koracima
                {
                    static const float dens[NT] { .06f, .22f, .22f, .3f, .15f, .3f, .08f };
                    if (rng.uni() > dens[tr]) continue;
                    vel = .35f + .5f * rng.uni(); ratch = rng.uni() > .75f ? 2 + (int) (rng.uni() * 2.9f) : 1;
                }
                ratch *= perfRatch;
                const double at = off + (t - ra) / sp * spu, dur = spu / sp; double shift = 0;
                Event ev; ev.track = tr; ev.note = (float) s.note - 60.f; ev.pat = (int16_t) pi; ev.step = (int16_t) si;
                if (on && s.flam > 0) { ev.time = at; ev.vel = vel * .5f; push (ev); shift = (double) s.flam; }  // flam u ms, engine skalira
                for (int r = 0; r < std::min (ratch, 32); ++r) { ev.time = at + dur * r / ratch; ev.vel = vel * (1.f - .35f * (float) r / (float) ratch); push (ev, shift); }
            }
        }
    }
};
void euclid (Track& t, int hits, int rotate);
void varyPattern (Pattern& p, int track, Rng& r);
}
