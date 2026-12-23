// FX bus: Drive -> Ring mod -> Crusher -> Kompresor -> Delay. Svaki ima svoj ON prekidac i MIX.
#pragma once
#include "Modules.h"
#include "../Params.h"

namespace lxr
{
struct MasterFx
{
    float fs = 48000; std::vector<float> dl, dr; int dw = 0; float dTime = 0;
    Decimator dcm[2]; float px[2] {}, fbk[2] {}, tone[2] {}, dtone[2] {}, dhp[2] {}; DcBlock dcb[2]; Osc ring; RateReducer sr[2]; float cEnv = 0;
    float mixv[5] {};                                 // glatki on/off + mix
    int tail = 0;

    void prepare (float r) { fs = r; dl.assign ((size_t) (r * 2.6f) + 8, 0.f); dr = dl; dw = 0; dTime = .25f * r; reset(); }
    void reset() { std::fill (dl.begin(), dl.end(), 0.f); std::fill (dr.begin(), dr.end(), 0.f); for (int c = 0; c < 2; ++c) { px[c] = fbk[c] = tone[c] = dtone[c] = dhp[c] = 0; dcm[c].reset(); } cEnv = 0; }

    static float drive (float x, int type, float a, float col, float& fb)
    {
        float g = 1.f + a * a * 60.f;
        switch (type)
        {
            case 1:  return std::sin ((x * (1.f + a * 9.f) + col * .5f) * PI * .5f) * .8f;
            case 2:  { float y = std::clamp ((x + fb * col * .9f) * g, -.8f, .8f); return y; }
            default: { float b = col * .9f; return (std::tanh (x * g * .7f + b) - std::tanh (b)) * .9f; }
        }
    }
    void process (float* L, float* R, int n, const float* g, double bpm)
    {
        float* ch[2] { L, R };
        const float want[5] = { g[fxDrvOn] * g[fxDrvMix] * .01f, g[fxRngOn] * g[fxRngMix] * .01f, g[fxCrsOn] * g[fxCrsMix] * .01f, g[fxCmpOn] * g[fxCmpMix] * .01f, g[fxDlyOn] * g[fxDlyMix] * .01f };
        float m0[5], dm[5]; for (int i = 0; i < 5; ++i) { m0[i] = mixv[i]; mixv[i] += (want[i] - mixv[i]) * .06f; if (std::abs (want[i] - mixv[i]) < 1e-4f) mixv[i] = want[i]; dm[i] = (mixv[i] - m0[i]) / (float) n; }
        auto on = [&] (int i) { return m0[i] > 0 || mixv[i] > 0; };

        if (on (0))
        {
            const int t = (int) g[fxDrvType]; const float a = g[fxDrvAmt] * .01f, col = g[fxDrvCol] * .01f, vol = std::pow (10.f, g[fxDrvVol] * .05f), tc = 1.f - std::exp (-2.f * PI * g[fxDrvTone] / fs), r = 1.f - 2.f * PI * 10.f / fs;
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i)
            {
                float x = ch[c][i], mid = .5f * (x + px[c]); px[c] = x;
                float y1 = drive (mid, t, a, col, fbk[c]), y2 = drive (x, t, a, col, fbk[c]);
                float y = dcb[c].tick (dcm[c] (y1, y2), r); fbk[c] += .35f * (y - fbk[c]);
                tone[c] += tc * (y - tone[c]); if (std::abs (tone[c]) < 1e-20f) tone[c] = 0;
                ch[c][i] = x + (m0[0] + dm[0] * i) * (tone[c] * vol - x);
            }
        }
        if (on (1))
        {
            float inc = g[fxRngFreq] / fs; int w = (int) g[fxRngWave];
            for (int i = 0; i < n; ++i) { float o = ring.tick (inc, 0, w, .5f), m = m0[1] + dm[1] * i; L[i] += m * (L[i] * o * 1.3f - L[i]); R[i] += m * (R[i] * o * 1.3f - R[i]); }
        }
        if (on (2))
        {
            float inc = RateReducer::incFor (g[fxCrsRate] * .01f), b = g[fxCrsBits];
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) { float y = sr[c].tick (crush (ch[c][i], b), inc); ch[c][i] += (m0[2] + dm[2] * i) * (y - ch[c][i]); }
        }
        if (on (3))
        {
            const float at = 1.f - std::exp (-1000.f / (g[fxCmpAtt] * fs)), rl = 1.f - std::exp (-1000.f / (g[fxCmpRel] * fs)), thr = g[fxCmpThr], sl = 1.f - 1.f / g[fxCmpRatio];
            for (int i = 0; i < n; ++i)
            {
                float pk = std::max (std::abs (L[i]), std::abs (R[i])), db = 20.f * std::log10 (pk + 1e-6f), over = std::max (0.f, db - thr) * sl;
                cEnv += (over > cEnv ? at : rl) * (over - cEnv);
                float gn = std::pow (10.f, (g[fxCmpGain] - cEnv) * .05f), m = m0[3] + dm[3] * i; L[i] += m * (L[i] * gn - L[i]); R[i] += m * (R[i] * gn - R[i]);
            }
        }
        if (on (4) || tail > 0)
        {
            const int sy = (int) g[fxDlySync], sz = (int) dl.size();
            float tgt = sy > 0 ? (float) (syncLen16[sy] * 15.0 / bpm * fs) : g[fxDlyTime] * .001f * fs; tgt = std::clamp (tgt, 8.f, (float) sz - 8.f);
            const float fb = g[fxDlyFb] * .01f, tc = 1.f - std::exp (-2.f * PI * g[fxDlyTone] / fs), gl = 1.f - std::exp (-1.f / (.06f * fs)); const bool pp = g[fxDlyType] > .5f;
            float pk = 0;
            for (int i = 0; i < n; ++i)
            {
                dTime += gl * (tgt - dTime); float rp = (float) dw - dTime; if (rp < 0) rp += (float) sz; int a = (int) rp; float f = rp - (float) a; if (a >= sz) a -= sz; int b = a + 1 == sz ? 0 : a + 1;
                float yl = dl[(size_t) a] + (dl[(size_t) b] - dl[(size_t) a]) * f, yr = dr[(size_t) a] + (dr[(size_t) b] - dr[(size_t) a]) * f;
                dtone[0] += tc * (yl - dtone[0]); dtone[1] += tc * (yr - dtone[1]); dhp[0] += .002f * (dtone[0] - dhp[0]); dhp[1] += .002f * (dtone[1] - dhp[1]);
                float wl = std::tanh ((dtone[0] - dhp[0]) * fb), wr = std::tanh ((dtone[1] - dhp[1]) * fb), m = m0[4] + dm[4] * i, send = m > 0 ? 1.f : 0.f;
                if (pp) { dl[(size_t) dw] = (L[i] + R[i]) * .5f * send + wr + 1e-20f; dr[(size_t) dw] = wl; }
                else    { dl[(size_t) dw] = L[i] * send + wl + 1e-20f; dr[(size_t) dw] = R[i] * send + wr; }
                if (++dw == sz) dw = 0;
                pk = std::max (pk, std::abs (yl) + std::abs (yr)); L[i] += m * yl * 1.2f; R[i] += m * yr * 1.2f;
            }
            tail = pk > 1e-5f ? sz : std::max (0, tail - n);
        }
    }
};
}
