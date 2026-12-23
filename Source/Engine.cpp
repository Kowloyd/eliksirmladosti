#include "Engine.h"

namespace lxr
{
Engine::Engine() : v { &d1, &d2, &d3, &sn, &cl, &hh }
{
    for (int i = 0; i < TOTAL; ++i) { auto& d = defs()[(size_t) i]; float x = d.exists ? d.norm (d.def) : 0.f; kitB[(size_t) i] = x; eff[(size_t) i] = x; target[(size_t) i] = base[(size_t) i] = now[(size_t) i] = x; val[(size_t) i] = d.exists ? d.denorm (x) : 0.f; last[(size_t) i] = -1; }
    for (auto& t : held) t = 0;
    for (auto& t : trig) t = 0;
    
    for (auto& h : heldNote) h = -1; 
    for (auto& r : rollNext) r = 0;
    for (auto& s : scope) s = 0.f;
    sineTab(); transients(); Decimator::coef();
}

void Engine::prepare (double sr, int maxBlock)
{
    fs = sr; for (int i = 0; i < NV; ++i) v[i]->prepare ((float) sr, 0x1234567u + 7919u * (uint32_t) i);
    fx.prepare ((float) sr); fxL.assign ((size_t) maxBlock + TICK, 0.f); fxR = tmpL = tmpR = fxL;
    for (int i = 0; i < NLFO; ++i) lfo[i].rng.s = 0xABCDEF01u + 104729u * (uint32_t) i;
    q.clear(); sampleClock = 0; first = true; expectPpq = -1; for (auto& e : lockEv) e = Event();
}

void Engine::record (int tr, float vel, int note, double p, bool audible)
{
    Pattern& P = seq.pat[seq.cur]; Track& T = P.t[tr]; const double sp = speedVal[std::min<int> (T.speed, 11)];
    double r = (p - seq.origin) * sp; if (r < 0) return;
    int list[NSTEP], m = 0; for (int i = 0; i < std::clamp<int> (T.len, 1, NSTEP); ++i) if (! T.s[i].skip) list[m++] = i;
    if (! m) return;
    long long k = (long long) std::floor (r + .5); Step& s = T.s[list[k % m]];
    s.on = (uint8_t) 1; s.vel = (uint8_t) std::clamp ((int) (vel * 127), 1, 127); s.note = (uint8_t) std::clamp (note, 0, 127);
    s.micro = val[(size_t) gi (gRecQ)] > .5f ? (int8_t) 0 : (int8_t) std::clamp ((int) std::lround ((r - (double) k) * 8), -4, 4);
    if (audible && r < (double) k + s.micro * .125) seq.skipK[tr] = k;       // vec se culo - ne okidaj dvaput
}

void Engine::fire (const Event& e)
{
    const int vo = std::min (e.track, NV - 1);
    if (e.off) { if (heldNote[vo] == (int) e.note) { v[vo]->release(); heldNote[vo] = -1; } return; }
    if (e.pat >= 0)
    {
        if (val[(size_t) gi (gTMute1 + e.track)] > .5f) return;
        Step& s = seq.pat[e.pat].t[e.track].s[e.step];
        int tc = touch;                                                     // snimanje pokreta knoba u korak
        if (recArm && tc >= 0 && ((tc < G0 && tc / VP_N == vo) || (tc >= L0 && e.track == 0) || (tc >= G0 && tc < L0 && e.track == 0))) s.setLock (tc + 1, touchVal);
        lockEv[e.track] = e;
        applyLocks (now.data());
        for (int i = vi (vo, 0); i < vi (vo, 0) + VP_N; ++i) if (now[(size_t) i] != last[(size_t) i] && defs()[(size_t) i].exists) { last[(size_t) i] = now[(size_t) i]; val[(size_t) i] = defs()[(size_t) i].denorm (now[(size_t) i]); }
    }
    else lockEv[e.track] = Event();
    const float* p = &val[(size_t) vi (vo, 0)];
    heldNote[vo] = e.gate ? (int) e.note : -1;
    v[vo]->trigger (e.vel, e.note, e.track == 6, p, e.gate ? -1.0 : p[aeGate] * fs * .001);
    src[19 + vo] = e.vel; src[25 + vo] = v[vo]->rnd;
    for (int l = 0; l < NLFO; ++l) { int r = (int) val[(size_t) li (l, lRetrig)]; if (r == 8 || r == e.track + 1) lfo[l].retrig (val[(size_t) li (l, lPhase)] / 360.f); }
}

void Engine::applyLocks (float* e) const
{
    for (int t = 0; t < NT; ++t) if (lockEv[t].pat >= 0)
        for (auto& l : seq.pat[lockEv[t].pat].t[t].s[lockEv[t].step].lock) { int d = l.dest; if (d > 0 && d <= TOTAL) e[d - 1] = l.val; }
}

void Engine::process (const float* norm, const Transport& tp, const MidiMsg* midi, int nm, float* const* out, float* const (*direct)[2], int n)
{
    const auto& D = defs();
    // --- ciljne vrijednosti (kit A <-> kit B morf)
    const float mo = norm[gi (gMorph)];
    for (int i = 0; i < TOTAL; ++i)
    {
        float x = norm[i];
        if (mo > 0 && D[(size_t) i].kit && D[(size_t) i].exists)
        {
            int sc = i < G0 ? i / VP_N : 6;
            if (norm[gi (gScope1 + sc)] > .5f) { float b = kitB[(size_t) i]; x = D[(size_t) i].discrete() ? (mo < .5f ? x : b) : x + (b - x) * mo; }
        }
        target[(size_t) i] = x;
    }
    if (first) { base = target; now = target; for (int i = 0; i < TOTAL; ++i) if (D[(size_t) i].exists) { val[(size_t) i] = D[(size_t) i].denorm (now[(size_t) i]); last[(size_t) i] = now[(size_t) i]; } }
    auto G = [&] (int g) { return D[(size_t) gi (g)].denorm (norm[gi (g)]); };

    // --- transport
    const int syncMode = (int) G (gSync); const bool song = G (gSong) > .5f, playBtn = G (gPlay) > .5f;
    double intBpm = G (gTempo); if (syncMode == 0 && tp.hostBpm > 10) intBpm = tp.hostBpm;
    bpm = syncMode == 2 && clkInt > 0 ? std::clamp (60.0 * fs / (clkInt * 24.0), 20.0, 400.0) : intBpm;
    const double inc = bpm / 60.0 * 4.0 / fs;
    double p0 = seq.pos, p1 = p0;
    const bool host = syncMode == 0 && tp.hostValid && tp.hostPlaying;
    bool run = false;
    if (stopReq) { stopReq = 0; q.dropSequenced(); }
    if (host)
    {
        double hp = tp.hostPpq * 4.0; run = true;
        if (! wasHost || std::abs (hp - expectPpq) > .03 || ! seq.running) { seq.start (hp, song); p0 = hp; if (hp < 0) p0 = hp; }
        p1 = hp + inc * n; expectPpq = p1;
        if (p1 < p0) p1 = p0;
    }
    else if (syncMode != 2)
    {
        if (wasHost && ! playBtn) { seq.stop(); q.dropSequenced(); }
        if (playBtn && (! wasPlay || (! seq.running && ! seq.ended))) { seq.start (0, song); p0 = 0; }
        run = playBtn && ! seq.ended; if (run) p1 = p0 + inc * n;
    }
    else for (int i = 0; i < nm; ++i)
    {
        double at = sampleClock + midi[i].time;
        if (midi[i].st == 0xF8) { if (clkLast > 0 && at > clkLast) { double d = at - clkLast; if (d < fs * .5) clkInt = clkInt > 0 && std::abs (d - clkInt) < clkInt * .3 ? clkInt + (d - clkInt) * .15 : d; } clkLast = at; if (clkRun) { if (clkStart) { clkStart = false; clkCount = 0; } else ++clkCount; } }
        else if (midi[i].st == 0xFA) { clkRun = true; clkStart = true; clkCount = 0; seq.start (0, song); p0 = p1 = 0; }
        else if (midi[i].st == 0xFB) { clkRun = true; if (! seq.running) seq.start (seq.pos, song); }
        else if (midi[i].st == 0xFC) { clkRun = false; }
    }
    if (syncMode == 2)
    {
        run = clkRun; if (run && ! clkStart && clkInt > 0) { double f = std::min (1.0, (sampleClock + n - clkLast) / clkInt); p1 = std::max (p0, (clkCount + f) / 6.0); if (p1 - p0 > inc * n * 4) p1 = p0 + inc * n * 4; }
    }
    wasHost = host; wasPlay = playBtn;
    if (! run && seq.running) { seq.stop(); q.dropSequenced(); for (auto& e : lockEv) e = Event(); }
    if (! run && seq.queued >= 0) { seq.cur = (int) seq.queued; seq.queued = -1; }
    playing = run ? 1 : 0; bpmNow = (float) bpm;
    posNow = p0; posInc = run ? (p1 - p0) / n : 0;

    seq.fillOn = G (gFill) > .5f ? 1 : 0;
    const double t0 = sampleClock;
    if (run)
    {
        auto push = [&] (Event e, double flamMs = 0) { e.time += t0 + flamMs * fs * .001; q.push (e); };
        if (p1 > 0 && ! seq.process (std::max (0.0, p0), p1, n, G (gSwing), song, (int) G (gRepeat), (int) G (gRatchet), push)) { songEnded = 1; if (! host) seq.stop(); }
        if (p1 <= 0) seq.pos = p1;
    }

    // --- MIDI note / CC
    const bool rec = recArm && run;
    for (int i = 0; i < nm; ++i)
    {
        const int st = midi[i].st & 0xF0, ch = midi[i].st & 0x0F, a = midi[i].d1, b = midi[i].d2; const double at = t0 + midi[i].time;
        if (midi[i].st < 0xF0) midiAct = 1;
        if (st == 0x90 || st == 0x80)
        {
            const bool on = st == 0x90 && b > 0; Event e; e.time = at; e.vel = b / 127.f; e.gate = on;
            if (ch >= 1 && ch <= 6)              // kanali 2-7: glas 1-6 svira se tonalno
            { e.track = ch - 1; e.note = (float) (a - 60); if (! on) { e.off = true; } q.push (e); if (on && rec) record (e.track, e.vel, a, posNow + posInc * midi[i].time, true); }
            else for (int t = 0; t < NT; ++t) if ((int) G (gNote1 + t) == a)
            { e.track = t; e.note = on ? 0.f : 0.f; e.off = ! on; q.push (e); if (on && rec) record (t, e.vel, 60, posNow + posInc * midi[i].time, true); }
        }
        else if (st == 0xB0 && a == 1) wheel = b / 127.f;
        else if (st == 0xB0 && (a == 120 || a == 123)) for (auto* x : v) x->release();
        else if (st == 0xE0) bend = (float) ((a | (b << 7)) - 8192) / 8192.f;
        else if (st == 0xD0) touchAT = a / 127.f;
    }
    // --- padovi / roll
    static const double rl[] { 0, 4, 2, 4.0 / 3, 1, 2.0 / 3, .5, 1.0 / 3, .25 };
    for (int t = 0; t < NT; ++t)
    {
        int tv = trig[t].v.exchange (0, std::memory_order_relaxed);
        if (tv > 0) { Event e; e.time = t0; e.track = t; e.vel = (float) tv / 127.f; q.push (e); if (rec) record (t, e.vel, 60, posNow, true); }
        const int rr = (int) G (gRoll); const bool h = held[t] > 0 && rr > 0;
        if (h)
        {
            const double per = rl[rr] / inc;
            if (! rollOn[t]) rollNext[t] = t0 + per;
            while (rollNext[t] < t0 + n) { Event e; e.time = rollNext[t]; e.track = t; e.vel = (float) held[t] / 127.f; q.push (e); if (rec) record (t, e.vel, 60, posNow + posInc * (rollNext[t] - t0), true); rollNext[t] += per; }
        }
        rollOn[t] = h;
    }

    // --- render u kontrolnim blokovima, presjecenim tacno na dogadjajima
    float *L = out[0], *R = out[1]; std::fill (L, L + n, 0.f); std::fill (R, R + n, 0.f);
    std::fill (fxL.begin(), fxL.begin() + n, 0.f); std::fill (fxR.begin(), fxR.begin() + n, 0.f);
    int pos = 0; Event ev;
    while (pos < n)
    {
        const double t = t0 + pos;
        while (q.popDue (t + .5, ev)) fire (ev);
        int m = std::min (TICK, n - pos); double nx = q.nextTime() - t; if (nx < m) m = std::clamp ((int) std::ceil (nx - .5), 1, m);
        tick (m, L, R, direct, pos); pos += m;
    }
    // --- master
    const float mgT = std::pow (10.f, G (gMaster) * .05f) * (G (gMaster) <= -59.5f ? 0.f : 1.f), wid = val[(size_t) gi (gWidth)] * .01f, drv = val[(size_t) gi (gDrive)] * .01f, srI = RateReducer::incFor (val[(size_t) gi (gRate)] * .01f);
    const bool lim = G (gLimit) > .5f; if (first) { mg = mgT; drvN = drv; }
    const float dg = (mgT - mg) / (float) n, dd = (drv - drvN) / (float) n, lrel = 1.f - std::exp (-1.f / (.08f * (float) fs)); float pl = 0, pr = 0; int sw = scopeW;
    for (int i = 0; i < n; ++i)
    {
        float a = L[i] + fxL[(size_t) i], b = R[i] + fxR[(size_t) i];
        drvN += dd; a = distort (a, 0, drvN); b = distort (b, 0, drvN);
        a = msr[0].tick (a, srI); b = msr[1].tick (b, srI);
        float mid = (a + b) * .5f, sd = (a - b) * .5f * wid; mg += dg; a = (mid + sd) * mg; b = (mid - sd) * mg;
        if (lim) { float pk = std::max (std::abs (a), std::abs (b)); float g = pk > .97f ? .97f / pk : 1.f; limG = g < limG ? g : limG + (1.f - limG) * lrel; if (limG > g) limG = g; a *= limG; b *= limG; }
        if (! std::isfinite (a) || ! std::isfinite (b)) { a = b = 0; fx.reset(); }
        L[i] = a; R[i] = b; pl = std::max (pl, std::abs (a)); pr = std::max (pr, std::abs (b));
        if ((i & 1) == 0) { scope[sw] = (a + b) * .5f; sw = (sw + 1) & (SCOPE - 1); }
    }
    scopeW = sw; outL = std::max ((float) outL * .9f, pl); outR = std::max ((float) outR * .9f, pr);
    for (int i = 0; i < NV; ++i) { meter[i] = v[i]->active() ? v[i]->meter : 0.f; }
    for (int i = 0; i < TOTAL; ++i) eff[(size_t) i] = now[(size_t) i];
    for (int i = 0; i < NLFO; ++i) lfoOut[i] = src[1 + i];
    sampleClock += n; first = false;
}

void Engine::tick (int n, float* L, float* R, float* const (*direct)[2], int off)
{
    const auto& D = defs();
    static const auto disc = [] { std::array<bool, TOTAL> a {}; for (int i = 0; i < TOTAL; ++i) a[(size_t) i] = defs()[(size_t) i].discrete(); return a; }();
    static const auto modOk = [] { std::array<bool, TOTAL> a {}; for (int i = 0; i < TOTAL; ++i) a[(size_t) i] = defs()[(size_t) i].modulatable(); return a; }();
    static const auto ex = [] { std::array<bool, TOTAL> a {}; for (int i = 0; i < TOTAL; ++i) a[(size_t) i] = defs()[(size_t) i].exists; return a; }();

    const float c = 1.f - std::exp (-(float) n / (.004f * (float) fs));
    for (size_t i = 0; i < TOTAL; ++i) { float d = target[i] - base[i]; base[i] = std::abs (d) < 2e-5f ? target[i] : base[i] + c * d; if (disc[i]) base[i] = target[i]; }
    now = base; applyLocks (now.data());

    // izvori modulacije
    const double p = posNow + posInc * off;
    auto LV = [&] (int l, int q2) { return val[(size_t) li (l, q2)]; };
    for (int l = 0; l < NLFO; ++l)
    {
        const int sy = (int) LV (l, lSync); const bool lock = sy > 0 && posInc > 0 && (int) LV (l, lRetrig) == 0;
        const double rate = sy > 0 ? bpm / 15.0 / syncLen16[sy] : LV (l, lRate);
        double sp = 0; if (lock) { sp = std::max (0.0, p) / syncLen16[sy]; }
        src[1 + l] = lfo[l].tick (n, (float) fs, rate / fs, (int) LV (l, lWave), LV (l, lPhase) / 360.f, lock, sp, LV (l, lDelay), LV (l, lFade), LV (l, lSlew));
    }
    for (int i = 0; i < NV; ++i) { src[7 + i] = v[i]->ampV; src[13 + i] = v[i]->modV; }
    src[31] = wheel; src[32] = bend; src[33] = touchAT; for (int i = 0; i < 4; ++i) src[34 + i] = base[(size_t) gi (gMacro1 + i)];

    auto add = [&] (int dest, float amt) { if (dest > 0 && dest <= TOTAL && modOk[(size_t) dest - 1]) now[(size_t) dest - 1] = std::clamp (now[(size_t) dest - 1] + amt, 0.f, 1.f); };
    for (int l = 0; l < NLFO; ++l) add ((int) LV (l, lDest), src[1 + l] * LV (l, lDepth) * .01f);
    for (int m = 0; m < NMX; ++m) { int s = (int) val[(size_t) mi (m, mSrc)]; if (s > 0) add ((int) val[(size_t) mi (m, mDst)], src[s] * val[(size_t) mi (m, mAmt)] * .01f); }
    for (int i = 0; i < NV; ++i)
    {
        const float* q2 = &val[(size_t) vi (i, 0)];
        if (int d = (int) q2[meDest]) add (vi (i, d - 1) + 1, v[i]->modV * q2[meAmt] * .01f);
        if (int d = (int) q2[vlDest]) add (vi (i, d - 1) + 1, src[19 + i] * q2[vlAmt] * .01f);
    }
    for (size_t i = 0; i < TOTAL; ++i) if (now[i] != last[i] && ex[i]) { last[i] = now[i]; val[i] = D[i].denorm (now[i]); }

    bool solo = false;
    for (int i = 0; i < NV; ++i) solo |= val[(size_t) vi (i, mxSolo)] > .5f;

    for (int i = 0; i < NV; ++i)
    {
        if (! v[i]->active()) { v[i]->ampV = v[i]->modV = 0; continue; }
        const float* q2 = &val[(size_t) vi (i, 0)];
        const bool mute = q2[mxMute] > .5f || (solo && q2[mxSolo] < .5f);
        const float g = mute || q2[mxVol] <= -59.5f ? 0.f : std::pow (10.f, q2[mxVol] * .05f);
        const int o = (int) q2[mxOut]; float *l = L, *r = R;
        if (o == 1) { l = fxL.data(); r = fxR.data(); } else if (o == 2 && direct && direct[i][0]) { l = direct[i][0]; r = direct[i][1] ? direct[i][1] : direct[i][0]; }
        v[i]->render (l + off, r + off, n, q2, g);
    }
    fx.process (fxL.data() + off, fxR.data() + off, n, &val[(size_t) G0], bpm);
}

// ---- alati za paterne -------------------------------------------------------
void euclid (Track& t, int hits, int rotate)
{
    const int len = std::clamp<int> (t.len, 1, NSTEP); hits = std::clamp (hits, 0, len);
    for (int i = 0; i < len; ++i) { int j = ((i - rotate) % len + len) % len; t.s[i].on = (uint8_t) ((j * hits) % len < hits ? 1 : 0); }
}
void varyPattern (Pattern& p, int track, Rng& r)
{
    for (int t = 0; t < NT; ++t)
    {
        if (track >= 0 && t != track) continue; Track& T = p.t[t]; const int len = T.len;
        bool any = ! T.empty(); if (! any && track < 0) continue;
        for (int i = 0; i < len; ++i)
        {
            Step& s = T.s[i];
            if (s.on) { s.vel = (uint8_t) std::clamp ((int) s.vel + (int) (r.bi() * 22), 25, 127); if (i % 4 && r.uni() < .12f) s.on = (uint8_t) 0; else if (r.uni() < .08f) s.ratch = (uint8_t) (2 + r.next() % 2); }
            else if (r.uni() < (i % 2 ? .06f : .1f)) { s.on = (uint8_t) 1; s.vel = (uint8_t) (45 + r.next() % 50); s.prob = (uint8_t) (50 + 10 * (r.next() % 6)); }
        }
    }
}
}
