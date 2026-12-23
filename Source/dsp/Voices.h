// Sest nezavisnih engine-a u 4 topologije:
//   DrumVoice  (D1-D3) : 2 osc (FM ili Mix) + sum -> filter -> amp + transient
//   SnareVoice         : tonovi (osc1+osc2) mimo filtera, sum kroz filter
//   MetalVoice         : 3-operatorski FM + sum + transient -> filter -> amp
//   HatVoice           : MetalVoice sa dva decay-a (closed/open) i choke-om
#pragma once
#include "Modules.h"
#include "../Params.h"

namespace lxr
{
struct VoiceBase
{
    virtual ~VoiceBase() = default;
    static constexpr int M = 2 * TICK;

    Osc o1, o2, o3; Noise nz; Filter filt; Decimator dec; Env amp, pitch, mod, noiseEnv;
    DcBlock dc; RateReducer srr; Rng rng;
    float fs = 48000, vel = 1, noteOff = 0, rnd = 0, fbZ = 0;
    float ampV = 0, pitV = 0, modV = 0, nzV = 0, snapV = 0;
    float f1 = 0, f2 = 0, f3 = 0;                    // inkrementi (interpolirani)
    double trPos = 1e9, trAge = 1e9; double gateLeft = -1;
    float ef = 0, es = 0, er = 0;                    // shaper
    float dclick = 0, lastOut = 0, gl = 0, gr = 0;
    std::vector<float> wd; int wp = 0; float whp = 0;
    int idle = 1 << 20; bool open = false, fresh = false;
    double sinceTrig = 1e9;

    void prepare (float sr, uint32_t seed)
    {
        fs = sr; wd.assign ((size_t) (sr * .0113f) + 1, 0.f); wp = 0;
        for (auto* o : { &o1, &o2, &o3 }) { o->rng.s = seed = seed * 1664525u + 1013904223u; }
        nz.rng.s = seed ^ 0x5bd1e995u; rng.s = seed ^ 0x1b873593u; reset();
    }
    void reset() { filt.reset(); dec.reset(); amp.kill(); pitch.kill(); mod.kill(); noiseEnv.kill(); dclick = lastOut = ef = es = er = whp = 0; trPos = trAge = 1e9; std::fill (wd.begin(), wd.end(), 0.f); idle = 1 << 20; ampV = 0; }

    void trigger (float velocity, float noteOffset, bool openHat, const float* p, double gateSamples)
    {
        dclick += lastOut; if (std::abs (dclick) < 1e-5f) dclick = 0;   // bez klika pri retrigu
        vel = velocity; noteOff = noteOffset; open = openHat; rnd = rng.bi();
        amp.trigger(); pitch.trigger(); mod.trigger(); noiseEnv.trigger();
        float off = (int) p[trWave] == 1 ? p[trLevel] * .0025f : 0.f;   // Offset mod: start na vrhu talasa
        o1.reset (p[o1Phase] / 360.f + off); o2.reset (p[o2Phase] / 360.f); o3.reset (0);
        if ((int) p[trWave] >= 2) trPos = 0;
        trAge = 0; snapV = 1; fbZ = 0; gateLeft = gateSamples; idle = 0; fresh = true; sinceTrig = 0;
    }
    void release() { amp.release(); mod.release(); }
    virtual float ampDecay (const float* p) const { return p[aeDec]; }

    // generise n2 = 2*n sample-ova na dvostrukoj frekvenciji, prije amp-a u 'post' (ide kroz amp), 'tr' = transient
    virtual void core (float* x, const float* tr, int n2, const float* p, float df1, float df2, float df3, float nzA, float nzD, float cutoff, float fmEg) = 0;

    bool active() const { return idle < (int) (fs * .25f); }

    // dodaje stereo izlaz u L/R
    void render (float* L, float* R, int n, const float* p, float gainLin)
    {
        if (gateLeft >= 0) { gateLeft -= n; if (gateLeft < 0) release(); }
        const float ms = fs * .001f, fs2 = fs * 2;
        EnvP ae { p[aeAtt] * ms, ampDecay (p) * ms, p[aeSus] * .01f, p[aeRel] * ms, p[aeCurve] * .01f, (int) p[aeRpt], p[aeMode] > .5f };
        EnvP pe { p[peAtt] * ms, p[peDec] * ms, 0, 1, p[peCurve] * .01f, 0, false };
        EnvP me { p[meAtt] * ms, p[meDec] * ms, p[meSus] * .01f, p[meRel] * ms, p[meCurve] * .01f, 0, p[aeMode] > .5f };
        const bool ndOn = p[nzDecay] < 4990.f;
        EnvP ne { 0, p[nzDecay] * ms, 0, 1, -.6f, 0, false };
        if (fresh) { ampV = amp.start (ae); pitV = pitch.start (pe); modV = mod.start (me); nzV = 1; }
        float a0 = ampV, nz0 = ndOn ? nzV : 1.f;
        ampV = amp.advance (n, ae); pitV = pitch.advance (n, pe); modV = mod.advance (n, me); nzV = noiseEnv.advance (n, ne);
        float nz1 = ndOn ? nzV : 1.f;

        // visina tona
        const int tw = (int) p[trWave]; const float tl = p[trLevel] * .01f;
        const float pv = 1.f - p[peVel] * .01f * (1.f - vel);
        float semi = noteOff + pitV * p[peAmt] * pv;
        if (tw == 0) { float snapMs = 12.f / p[trFreq] * (p[trDecay] / 30.f); snapV = (float) std::exp (-trAge / (snapMs * ms)); semi += snapV * tl * 60.f; }
        auto inc = [&] (float st) { return std::min (.45f, 440.f * std::exp2 ((st - 69.f) / 12.f) / fs2); };
        float n1 = inc (p[o1Coarse] + p[o1Fine] * .01f + semi);
        static const float ratios[] = { 0, .5f, 1, 1.4142f, 1.5f, 2, 2.7564f, 3, 3.5f, 4, 5.4041f, 7, 8.9335f, 11 };
        int ri = (int) p[fmRatio];
        float n2i = ri > 0 ? std::min (.45f, n1 * ratios[ri] * std::exp2 (p[o2Fine] / 1200.f)) : inc (p[o2Coarse] + p[o2Fine] * .01f + semi);
        float n3 = inc (p[o3Coarse] + p[o3Fine] * .01f + semi);
        if (fresh) { f1 = n1; f2 = n2i; f3 = n3; if (pe.att < 1) { float s0 = noteOff + p[peAmt] * pv + (tw == 0 ? tl * 60.f : 0); f1 = inc (p[o1Coarse] + p[o1Fine] * .01f + s0); } }

        // transient (na 2x)
        float x[M], tr[M]; const int N2 = 2 * n;
        if (tw >= 2 && tl > 0 && trPos < TransientBank::LEN)
        {
            const float* t = transients().t[tw - 2]; double st = 44100.0 / fs2 * p[trFreq]; float k = std::exp (-1.f / (p[trDecay] * ms * 2)), e = (float) std::exp (-trAge / (p[trDecay] * ms));
            for (int i = 0; i < N2; ++i) { if (trPos >= TransientBank::LEN) { tr[i] = 0; continue; } int j = (int) trPos; float f = (float) (trPos - j); tr[i] = (t[j] + (t[j + 1] - t[j]) * f) * e * tl; e *= k; trPos += st; }
        }
        else std::fill (tr, tr + N2, 0.f);
        trAge += n;

        float key = (p[o1Coarse] - 60.f + noteOff) * p[fiKey] * .01f;
        float cutoff = std::clamp (p[fiFreq] * std::exp2 (modV * p[fiEnv] * .07f + (vel - 1.f) * p[fiVel] * .05f + key / 12.f), 16.f, 21000.f);
        float fmEg = 1.f - p[peFm] * .01f * (1.f - pitV);
        float A = a0, dA = (ampV - a0) / (float) N2;
        ampRamp[0] = A; ampRamp[1] = dA;
        core (x, tr, N2, p, (n1 - f1) / (float) N2, (n2i - f2) / (float) N2, (n3 - f3) / (float) N2, nz0, (nz1 - nz0) / (float) N2, cutoff, fmEg);
        f1 = n1; f2 = n2i; f3 = n3;

        // drive + fold na 2x, pa decimacija
        const int dt = (int) p[dsType]; const float da = p[dsAmt] * .01f, df = p[dsFold] * .01f;
        const float srInc = RateReducer::incFor (p[dsRate] * .01f), bits = p[dsBits];
        const float cf = 1.f - std::exp (-1.f / (.0012f * fs)), cs = 1.f - std::exp (-1.f / (.022f * fs)), cr = std::exp (-1.f / (.05f * fs)), crl = std::exp (-1.f / (.35f * fs));
        const float sa = p[shAtt] * .01f, ss = p[shSus] * .01f; const bool shp = std::abs (sa) + std::abs (ss) > .005f;
        const float velG = 1.f - p[aeVel] * .01f * (1.f - vel * vel);
        const float ang = (p[mxPan] * .005f + .5f) * PI * .5f, G = gainLin * velG;
        const float tl2 = std::cos (ang) * 1.41421f * G, tr2 = std::sin (ang) * 1.41421f * G;
        if (fresh) { gl = tl2; gr = tr2; }
        const float dgl = (tl2 - gl) / (float) n, dgr = (tr2 - gr) / (float) n, wdt = p[mxWidth] * .01f;
        const float dk = std::exp (-1.f / (.0015f * fs)), dcR = 1.f - 2.f * PI * 6.f / fs; float pk = 0;
        for (int i = 0; i < n; ++i)
        {
            float a = fold (distort (x[2 * i], dt, da), df), b = fold (distort (x[2 * i + 1], dt, da), df);
            float y = dc.tick (dec (a, b), dcR);
            y = srr.tick (crush (y, bits), srInc);
            if (shp)
            {
                float m = std::abs (y); ef += (m > ef ? cf : 1.f - cr) * (m - ef); es += (m > es ? cs : 1.f - cr) * (m - es); er = m > er ? er + cf * (m - er) : er * crl;
                float d = std::max (0.f, (ef - es) / (ef + 1e-4f)), s = std::max (0.f, (er - ef) / (er + 1e-4f));
                y *= std::max (0.f, 1.f + (sa > 0 ? sa * 2.5f : sa * .95f) * d) * std::max (0.f, 1.f + (ss > 0 ? ss * 2.5f : ss * .95f) * s);
            }
            lastOut = y + dclick; dclick *= dk; y = lastOut;
            pk = std::max (pk, std::abs (y));
            whp += .12f * (y - whp);
            float d = wd[(size_t) wp]; wd[(size_t) wp] = y - whp; if (++wp >= (int) wd.size()) wp = 0;
            gl += dgl; gr += dgr; float side = d * wdt * .8f;
            L[i] += y * gl + side * G; R[i] += y * gr - side * G;
        }
        gl = tl2; gr = tr2; fresh = false; sinceTrig += n;
        if (std::abs (dclick) < 1e-6f) dclick = 0;
        if (! std::isfinite (pk)) { reset(); return; }
        if (! amp.on && trPos > 1e8) {}
        if (amp.on || pk > 1e-5f || trAge < fs * .07) idle = 0; else idle += n;
        meter = std::max (meter * std::exp (-(float) n / (.12f * fs)), pk * gainLin * velG);
    }
    float meter = 0, ampRamp[2] {};

  protected:
    static float nzCoef (float fs2) { return 1.f - std::exp (-2.f * PI * 900.f / fs2); }
};

struct DrumVoice final : VoiceBase
{
    void core (float* x, const float* tr, int n, const float* p, float d1, float d2, float, float nzA, float nzD, float cutoff, float fmEg) override
    {
        const int w1 = (int) p[o1Wave], w2 = (int) p[o2Wave], nt = (int) p[nzType]; const bool fm = p[fmMode] > .5f;
        const float l1 = p[o1Level] * .01f, l2 = p[o2Level] * .01f, am = p[fmAmt] * .01f, idx = fm ? am * am * 3.f * fmEg : 0.f;
        const float fb = p[fmFb] * .01f, nl = p[nzLevel] * .01f, nc = p[nzColor] * .01f, ni = p[nzRate] / (fs * 2), lpC = nzCoef (fs * 2);
        // Mix mod: AMOUNT je crossfade osc1/osc2 kao na LXR-u; LEVEL knobovi rade u oba moda
        const float m1 = fm ? l1 : l1 * (1.f - am), m2 = fm ? l2 : am + l2 * (1.f - am);
        for (int i = 0; i < n; ++i)
        {
            float b = o2.tick (f2 + d2 * i, fbZ * fb * .35f, w2, p[o2PW] * .01f); fbZ = .5f * (fbZ + b);
            float a = o1.tick (f1 + d1 * i, b * idx, w1, p[o1PW] * .01f);
            x[i] = a * m1 + b * m2 + (nl > 0 ? nz.tick (nt, ni, nc, lpC) * nl * (nzA + nzD * i) : 0.f);
        }
        filt.process (x, n, (int) p[fiType], cutoff, p[fiRes] * .01f, p[fiDrive] * .01f, fs * 2);
        for (int i = 0; i < n; ++i) x[i] = x[i] * (ampRamp[0] + ampRamp[1] * i) + tr[i];
    }
};

struct SnareVoice final : VoiceBase
{
    void core (float* x, const float* tr, int n, const float* p, float d1, float d2, float, float nzA, float nzD, float cutoff, float) override
    {
        const int w1 = (int) p[o1Wave], w2 = (int) p[o2Wave], nt = (int) p[nzType]; const bool all = p[fiRoute] > .5f;
        const float l1 = p[o1Level] * .01f, l2 = p[o2Level] * .01f, nl = p[nzLevel] * .01f, nc = p[nzColor] * .01f, ni = p[nzRate] / (fs * 2), lpC = nzCoef (fs * 2);
        float t[M];
        for (int i = 0; i < n; ++i)
        {
            t[i] = o1.tick (f1 + d1 * i, 0, w1, p[o1PW] * .01f) * l1 + o2.tick (f2 + d2 * i, 0, w2, p[o2PW] * .01f) * l2;
            x[i] = nz.tick (nt, ni, nc, lpC) * nl * (nzA + nzD * i) + (all ? t[i] : 0.f);
        }
        filt.process (x, n, (int) p[fiType], cutoff, p[fiRes] * .01f, p[fiDrive] * .01f, fs * 2);
        for (int i = 0; i < n; ++i) x[i] = (x[i] + (all ? 0.f : t[i])) * (ampRamp[0] + ampRamp[1] * i) + tr[i];
    }
};

struct MetalVoice : VoiceBase
{
    void core (float* x, const float* tr, int n, const float* p, float d1, float d2, float d3, float nzA, float nzD, float cutoff, float fmEg) override
    {
        const int w1 = (int) p[o1Wave], w2 = (int) p[o2Wave], w3 = (int) p[o3Wave], nt = (int) p[nzType];
        const float a2 = p[fmAmt] * .01f, a3 = p[o3Amt] * .01f, i2 = a2 * a2 * 3.f * fmEg, i3 = a3 * a3 * 3.f * fmEg, fb = p[fmFb] * .01f;
        const float l1 = p[o1Level] * .01f, l2 = p[o2Level] * .01f, nl = p[nzLevel] * .01f, nc = p[nzColor] * .01f, ni = p[nzRate] / (fs * 2), lpC = nzCoef (fs * 2);
        for (int i = 0; i < n; ++i)
        {
            float b = o2.tick (f2 + d2 * i, fbZ * fb * .35f, w2, p[o2PW] * .01f); fbZ = .5f * (fbZ + b);
            float c = o3.tick (f3 + d3 * i, 0, w3, .5f);
            float a = o1.tick (f1 + d1 * i, b * i2 + c * i3, w1, p[o1PW] * .01f);
            x[i] = a * l1 + b * l2 + tr[i] + (nl > 0 ? nz.tick (nt, ni, nc, lpC) * nl * (nzA + nzD * i) : 0.f);
        }
        filt.process (x, n, (int) p[fiType], cutoff, p[fiRes] * .01f, p[fiDrive] * .01f, fs * 2);
        for (int i = 0; i < n; ++i) x[i] *= ampRamp[0] + ampRamp[1] * i;
    }
};

struct HatVoice final : MetalVoice
{
    float ampDecay (const float* p) const override { return open ? p[aeDec2] : p[aeDec]; }
};
}
