// DSP gradivni blokovi. Bez alokacije u obradi; sve sto treba memoriju alocira se u prepare().
#pragma once
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace lxr
{
constexpr float PI = 3.14159265358979f;
constexpr int   TICK = 16;                       // kontrolni blok (sample-ova)

struct Rng
{
    uint32_t s = 0x9E3779B9u;
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni() { return (float) (next() >> 8) * (1.f / 16777216.f); }   // 0..1
    float bi()  { return uni() * 2.f - 1.f; }
};

struct SineTable
{
    float t[2049];
    SineTable() { for (int i = 0; i <= 2048; ++i) t[i] = (float) std::sin (2.0 * 3.14159265358979323846 * i / 2048.0); }
    float operator() (float ph) const            // ph u [0,1)
    { float x = ph * 2048.f; int i = (int) x; i &= 2047; float f = x - std::floor (x); return t[i] + (t[i + 1] - t[i]) * f; }
};
inline const SineTable& sineTab() { static const SineTable s; return s; }

inline float softClip (float x)                  // linearno do 1, zatim meko
{ float a = std::abs (x); return a <= 1.f ? x : std::copysign (1.f + std::tanh (a - 1.f), x); }

// eksponencijalna / linearna / logaritamska kriva: c = -1 (exp) .. 0 (lin) .. 1 (log); x: 1 -> 0
inline float shape (float x, float c)
{
    x = std::clamp (x, 0.f, 1.f);
    float k = c < 0 ? -c * 8.f : -c * 4.f;
    if (std::abs (k) < .02f) return x;
    return (std::exp (k * x) - 1.f) / (std::exp (k) - 1.f);
}

// ---- Envelopa: AD / ADSR + repeat (clap) ----------------------------------
struct EnvP { float att = 0, dec = 100, sus = 0, rel = 100, curve = 0; int rpt = 0; bool adsr = false; }; // vremena u sample-ovima
struct Env
{
    double t = 0, tr = 0; float v = 0, relFrom = 0; bool on = false, gate = false;
    void trigger() { t = 0; tr = 0; on = true; gate = true; }
    void release() { if (gate) { gate = false; tr = 0; relFrom = v; } }
    void kill()    { on = false; gate = false; v = 0; }
    float eval (const EnvP& p) const
    {
        if (t < p.att)
        {
            float a = (float) (t / p.att);
            if (p.rpt > 0) { float u = a * (float) p.rpt; u -= std::floor (u); return shape (1.f - u, -.5f); }
            return a;
        }
        float x = 1.f - (float) ((t - p.att) / std::max (1.f, p.dec));
        float s = shape (x, p.curve);
        return p.adsr ? p.sus + (1.f - p.sus) * s : s;
    }
    float start (const EnvP& p) { if (on) v = eval (p); return v; }  // vrijednost u trenutku okidanja
    float advance (int n, const EnvP& p)
    {
        if (! on) return v = 0;
        t += n;
        if (p.adsr && ! gate)
        {
            tr += n; float x = 1.f - (float) (tr / std::max (1.f, p.rel));
            v = relFrom * shape (x, p.curve); if (x <= 0) { on = false; v = 0; }
            return v;
        }
        v = eval (p);
        if (! p.adsr && t >= p.att + p.dec) { on = false; v = 0; }
        return v;
    }
};

// ---- Oscilator: band-limited (polyBLEP) + fazna modulacija ----------------
struct Osc
{
    float ph = 0, last = 0, hold = 0, nclk = 1; Rng rng;
    void reset (float p) { ph = p - std::floor (p); last = ph; nclk = 1; }
    static float blep (float t, float dt)
    {
        if (t < dt)       { t /= dt; return t + t - t * t - 1.f; }
        if (t > 1.f - dt) { t = (t - 1.f) / dt; return t * t + t + t + 1.f; }
        return 0;
    }
    float tick (float inc, float pm, int wave, float pw)
    {
        float p = ph + pm; p -= std::floor (p); if (p >= 1.f) p = 0;
        ph += inc; ph -= std::floor (ph);
        float d = p - last; d -= std::round (d); last = p;
        float dt = std::clamp (std::abs (d), 1e-5f, .45f);
        switch (wave)
        {
            case 0: return sineTab() (p);
            case 1: { float q = p + .25f; if (q >= 1) q -= 1; return 1.f - 4.f * std::abs (q - .5f); }
            case 2: { float q = p + .5f; if (q >= 1) q -= 1; return 2.f * q - 1.f - blep (q, dt); }
            case 3: pw = .5f; [[fallthrough]];
            case 4: { float q = p - pw; if (q < 0) q += 1; return ((p < pw ? 1.f : -1.f) + blep (p, dt) - blep (q, dt)) * .8f; }
            default:
                nclk += std::abs (inc) * 16.f * (1.f + std::abs (pm)); // sum ciji takt prati frekvenciju
                if (nclk >= 1.f) { nclk -= std::floor (nclk); hold = rng.bi(); }
                return hold;
        }
    }
};

// ---- Sum -------------------------------------------------------------------
struct Noise
{
    Rng rng; float b0 = 0, b1 = 0, b2 = 0, hold = 0, clk = 1, lp = 0;
    float tick (int type, float rateInc, float color, float lpC)
    {
        clk += rateInc;
        if (clk >= 1.f)
        {
            clk -= std::floor (clk); float w = rng.bi();
            switch (type)
            {
                case 1: b0 = .99765f * b0 + w * .0990460f; b1 = .96300f * b1 + w * .2965164f; b2 = .57000f * b2 + w * 1.0526913f; hold = (b0 + b1 + b2 + w * .1848f) * .35f; break;
                case 2: hold = (rng.next() & 0x10000) ? .7f : -.7f; break;
                case 3: hold = rng.uni() > .985f ? (w > 0 ? 1.f : -1.f) : hold * .6f; break;
                default: hold = w;
            }
        }
        lp += lpC * (hold - lp);                 // tilt: tamno <- 0 -> svijetlo
        return color < 0 ? hold + (lp * 1.8f - hold) * -color : hold + ((hold - lp) * 1.3f - hold) * color;
    }
};

// ---- Filter: TPT state-variable, 2 pola, nelinearni integratori -----------
struct Filter
{
    float s1 = 0, s2 = 0, g = .1f;
    void reset() { s1 = s2 = 0; }
    void process (float* x, int n, int type, float hz, float res, float drive, float fs)
    {
        float gT = std::tan (PI * std::clamp (hz, 10.f, fs * .45f) / fs), dg = (gT - g) / (float) n;
        float k = type == 6 ? 1.6f * (1.f - res) * (1.f - res) - .06f * res : 2.f * std::pow (1.f - res, 1.4f) + .035f;
        float pre = 1.f + drive * drive * 24.f, post = 1.f / (1.f + drive * .6f), dm = std::min (1.f, drive * 8.f);
        bool drv = drive > .001f;
        for (int i = 0; i < n; ++i)
        {
            g += dg;
            float in = drv ? x[i] + dm * (std::tanh (x[i] * pre) - x[i]) : x[i];
            float a1 = 1.f / (1.f + g * (g + std::max (k, 0.f))), v3 = in - s2;
            float v1 = a1 * (s1 + g * v3), v2 = s2 + g * v1;
            s1 = softClip (2.f * v1 - s1); s2 = softClip ((2.f * v2 - s2) * .5f) * 2.f;
            if (k < 0) s1 *= 1.f - k * std::min (g, 1.f) * (1.f - std::min (1.f, s1 * s1)); // blaga samooscilacija LP2
            float y;
            switch (type)
            {
                case 1:  y = in - k * v1 - v2; break;
                case 2:  y = v1; break;
                case 3:  y = k * v1; break;
                case 4:  y = in - k * v1; break;
                case 5:  y = in + res * 6.f * k * v1; break;
                case 6:  y = std::tanh (v2 * 1.2f); break;
                default: y = v2;
            }
            x[i] = drv ? y * post : y;
        }
        if (! std::isfinite (s1) || ! std::isfinite (s2)) { reset(); for (int i = 0; i < n; ++i) x[i] = 0; }
        if (std::abs (s1) + std::abs (s2) < 1e-15f) reset();
    }
};

// ---- 2x decimator (half-band FIR, Kaiser) ---------------------------------
struct Decimator
{
    static constexpr int N = 47; float z[2 * N] {}; int w = 0;
    static const float* coef()
    {
        static const auto c = [] {
            std::array<float, N> h {}; double sum = 0;
            auto i0 = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 25; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
            for (int i = 0; i < N; ++i)
            {
                double m = i - (N - 1) / 2, x = m * 3.14159265358979 * .5, r = 2.0 * i / (N - 1) - 1;
                double v = (m == 0 ? 1 : std::sin (x) / x) * i0 (7.5 * std::sqrt (std::max (0.0, 1 - r * r))) / i0 (7.5);
                h[(size_t) i] = (float) v; sum += v;
            }
            for (auto& q : h) q /= (float) sum;
            return h; }();
        return c.data();
    }
    void push (float x) { z[w] = z[w + N] = x; if (++w == N) w = 0; }
    float out() const   // half-band: samo svaki drugi koeficijent + centar
    {
        const float* h = coef(); const float* d = z + w; float y = h[23] * d[23];
        for (int i = 0; i < 23; i += 2) y += h[i] * (d[i] + d[46 - i]);
        return y;
    }
    float operator() (float a, float b) { push (a); push (b); return out(); }
    void reset() { std::fill (z, z + 2 * N, 0.f); }
};

struct DcBlock { float x1 = 0, y1 = 0; float tick (float x, float r) { y1 = x - x1 + r * y1; x1 = x; if (std::abs (y1) < 1e-20f) y1 = 0; return y1; } };

struct RateReducer
{
    float ph = 1, h = 0;
    static float incFor (float amt) { float k = 1.f - amt; return amt < .001f ? 1.f : std::max (.0015f, k * k * k); }
    float tick (float x, float inc) { ph += inc; if (ph >= 1.f) { ph -= std::floor (ph); h = x; } return h; }
};
inline float crush (float x, float bits) { if (bits >= 15.95f) return x; float q = std::exp2 (bits - 1.f); return std::round (x * q) / q; }

// ---- distorzija ------------------------------------------------------------
inline float distort (float x, int type, float a)
{
    if (a < .0005f) return x;
    float g = 1.f + a * a * 45.f, y;
    switch (type)
    {
        case 1:  y = std::clamp (x * g, -1.f, 1.f); break;
        case 2:  { float b = .35f * a; y = std::tanh (x * g + b) - std::tanh (b); break; }
        case 3:  { float r = std::abs (x) * 2.f - .5f * a; y = std::tanh (g * .6f * (x + a * (r - x))); break; }
        default: y = std::tanh (x * g);
    }
    float comp = 1.f / (1.f + a * .7f), m = std::min (1.f, a * 12.f);
    return x + m * (y * comp - x);
}
inline float fold (float x, float a)
{ if (a < .0005f) return x; float m = std::min (1.f, a * 8.f); return x + m * (std::sin (x * (1.f + a * 7.f) * PI * .5f) * .85f - x); }

// ---- transient generator: originalne, sintetizovane tabele ----------------
struct TransientBank
{
    static constexpr int LEN = 2646, COUNT = 12; // 60 ms @ 44.1k
    float t[COUNT][LEN + 2] {};
    TransientBank()
    {
        Rng r; const double fs = 44100;
        auto gen = [&] (int k, auto f) { float pk = 1e-9f; for (int i = 0; i < LEN; ++i) { t[k][i] = (float) f (i / fs, i); pk = std::max (pk, std::abs (t[k][i])); } for (int i = 0; i < LEN; ++i) t[k][i] *= .95f / pk; };
        auto e = [] (double s, double ms) { return std::exp (-s * 1000 / ms); };
        auto sn = [] (double f, double s) { return std::sin (2 * 3.14159265358979 * f * s); };
        float h = 0, l = 0;
        gen (0,  [&] (double s, int) { return e (s, .5) * (sn (2400, s) + .6 * r.bi()); });
        gen (1,  [&] (double s, int i) { return (i < 9 ? 1. : 0.) + .7 * e (s, 1.4) * sn (900 + 5000 * e (s, .7), s) ; });
        gen (2,  [&] (double s, int) { return e (s, 1.1) * sn (5200, s) + .5 * e (s, .6) * sn (8300, s); });
        gen (3,  [&] (double s, int) { return e (s, 14) * std::sin (2 * 3.14159265 * (62 * s + 2.2 * (1 - e (s, 7)))) + .35 * e (s, .7) * r.bi(); });
        gen (4,  [&] (double s, int) { return e (s, 6) * (sn (1720, s) + .8 * sn (2310, s) + .3 * sn (480, s)) + .4 * e (s, 1) * r.bi(); });
        gen (5,  [&] (double s, int) { return e (s, 11) * std::sin (2 * 3.14159265 * (520 * s + 14000 * s * s)); });
        gen (6,  [&] (double s, int) { float n = r.bi(); h = n - l; l = n; double sq = 0; for (double f : { 3270., 4110., 5430., 6790., 8010. }) sq += sn (f, s) > 0 ? .2 : -.2; return e (s, 13) * (h * .6 + sq); });
        gen (7,  [&] (double s, int) { double b = 0; for (double q : { 0., .0095, .0185, .027 }) if (s >= q) b = e (s - q, q > .02 ? 14 : 3.2); l += .25f * (r.bi() - l); static float b1 = 0; b1 += .12f * (l - b1); return b * (l - b1); });
        gen (8,  [&] (double s, int) { return e (s, 20) * std::tanh (2.5 * std::sin (2 * 3.14159265 * (50 * s + 3.1 * (1 - e (s, 9))))); });
        gen (9,  [&] (double s, int) { return .6 * e (s, 12) * (sn (186, s) + .6 * sn (331, s)) + .8 * e (s, 16) * r.bi(); });
        gen (10, [&] (double s, int) { return e (s, 24) * std::sin (2 * 3.14159265 * (118 * s + 1.3 * (1 - e (s, 12)))); });
        gen (11, [&] (double s, int) { l += .5f * (r.bi() - l); return (s < .006 ? .25 * e (.006 - s, 3) : e (s - .006, 5)) * (l + .8 * sn (1900, s)); });
        for (auto& w : t) for (int i = 0; i < 200; ++i) w[LEN - 1 - i] *= (float) i / 200.f;
    }
};
inline const TransientBank& transients() { static const TransientBank b; return b; }

// ---- LFO -------------------------------------------------------------------
struct Lfo
{
    double ph = 0; double age = 0; float held = 0, prev = 0, out = 0, raw = 0; Rng rng;
    void retrig (float phase01) { ph = phase01; age = 0; prev = held; held = rng.bi(); out = 0; }
    float tick (int n, float fs, double inc, int wave, float phase01, bool synced, double songPhase, float delayMs, float fadeMs, float slewMs)
    {
        double p0 = ph; ph += inc * n; age += n;
        if (synced) { ph = songPhase; }
        bool wrap = std::floor (ph) != std::floor (p0);
        ph -= std::floor (ph);
        if (wrap) { prev = held; if (wave != 6 || rng.uni() > .35f) held = rng.bi(); }
        else if (wave == 6 && rng.uni() < (float) (inc * n)) held = rng.bi();      // Random: nepravilni skokovi
        double q = ph + (synced ? phase01 : 0); q -= std::floor (q); float p = (float) q;
        switch (wave)
        {
            case 0: raw = sineTab() (p); break;
            case 1: { float z = p + .25f; if (z >= 1) z -= 1; raw = 1.f - 4.f * std::abs (z - .5f); break; }
            case 2: raw = 2 * p - 1; break;
            case 3: raw = 1 - 2 * p; break;
            case 4: raw = p < .5f ? 1.f : -1.f; break;
            case 5: case 6: raw = held; break;
            case 7: { float s = p * p * (3 - 2 * p); raw = prev + (held - prev) * s; break; }
            case 8: raw = shape (p, -.6f) * 2 - 1; break;
            default: raw = shape (1 - p, -.6f) * 2 - 1;
        }
        float ms = (float) (age * 1000.0 / fs), f = ms < delayMs ? 0.f : fadeMs > 0 ? std::min (1.f, (ms - delayMs) / fadeMs) : 1.f;
        float tgt = raw * f;
        if (slewMs > .5f) out += (tgt - out) * (1.f - std::exp (-(float) n * 1000.f / (fs * slewMs))); else out = tgt;
        return out;
    }
};
}
