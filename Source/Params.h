// LXR-X  -  centralna tabela parametara.
// Svaki parametar je definisan TACNO JEDNOM ovdje; DSP, GUI, host automatizacija,
// kitovi, morph, LFO/matrica i parameter-lockovi svi koriste isti indeks.
#pragma once
#include <vector>
#include <string>
#include <cmath>
#include <algorithm>

namespace lxr
{
constexpr int NV = 6, NT = 7, NLFO = 6, NMX = 12;
enum Eng { DRUM = 1, SNARE = 2, METAL = 4, HAT = 8, ALL = 15 };
inline int engineOf (int v) { return v < 3 ? DRUM : v == 3 ? SNARE : v == 4 ? METAL : HAT; }

// ---- parametri glasa ------------------------------------------------------
enum VP {
    o1Wave, o1Coarse, o1Fine, o1PW, o1Phase, o1Level,
    o2Wave, o2Coarse, o2Fine, o2PW, o2Phase, o2Level,
    fmMode, fmAmt, fmRatio, fmFb,
    o3Wave, o3Coarse, o3Fine, o3Amt,
    nzType, nzRate, nzColor, nzLevel, nzDecay,
    trWave, trLevel, trFreq, trDecay,
    peAtt, peDec, peCurve, peAmt, peVel, peFm,
    aeMode, aeAtt, aeDec, aeDec2, aeSus, aeRel, aeCurve, aeRpt, aeGate, aeVel,
    fiType, fiFreq, fiRes, fiDrive, fiEnv, fiVel, fiKey, fiRoute,
    meAtt, meDec, meSus, meRel, meCurve, meAmt, meDest,
    dsType, dsAmt, dsFold, dsBits, dsRate, shAtt, shSus,
    vlAmt, vlDest,
    mxVol, mxPan, mxWidth, mxOut, mxMute, mxSolo,
    VP_N
};
// ---- globalni parametri ---------------------------------------------------
enum GP {
    gMaster, gTempo, gSwing, gSync, gPlay, gSong, gRecQ,
    gMorph, gScope1, gScopeFx = gScope1 + 6,
    gMacro1, gRoll = gMacro1 + 4, gRepeat, gRatchet, gFill,
    gDrive, gRate, gWidth, gLimit,
    gNote1, gTMute1 = gNote1 + 7,
    fxDrvOn = gTMute1 + 7, fxDrvType, fxDrvAmt, fxDrvCol, fxDrvTone, fxDrvVol, fxDrvMix,
    fxRngOn, fxRngWave, fxRngFreq, fxRngMix,
    fxCmpOn, fxCmpThr, fxCmpRatio, fxCmpAtt, fxCmpRel, fxCmpGain, fxCmpMix,
    fxCrsOn, fxCrsBits, fxCrsRate, fxCrsMix,
    fxDlyOn, fxDlyType, fxDlyTime, fxDlySync, fxDlyTone, fxDlyFb, fxDlyMix,
    GP_N
};
enum LP { lRate, lSync, lWave, lDepth, lPhase, lDelay, lFade, lSlew, lRetrig, lDest, LP_N };
enum MP { mSrc, mDst, mAmt, MP_N };

constexpr int G0 = NV * VP_N, L0 = G0 + GP_N, M0 = L0 + NLFO * LP_N, TOTAL = M0 + NMX * MP_N;
inline int vi (int v, int p) { return v * VP_N + p; }
inline int gi (int g)        { return G0 + g; }
inline int li (int l, int p) { return L0 + l * LP_N + p; }
inline int mi (int m, int p) { return M0 + m * MP_N + p; }

enum class Map { Lin, Exp, Pow, Int, Choice, Bool, Dest, LocalDest };

struct ParamDef
{
    std::string id, label, name, group, unit;
    float lo = 0, hi = 1, def = 0;
    Map map = Map::Lin;
    const std::vector<std::string>* choices = nullptr;
    bool exists = false, kit = true;

    bool discrete() const { return map == Map::Int || map == Map::Choice || map == Map::Bool || map == Map::Dest || map == Map::LocalDest; }
    bool modulatable() const { return exists && (kit || group == "MASTER BUS") && ! discrete(); }
    float denorm (float n) const
    {
        n = std::clamp (n, 0.f, 1.f);
        switch (map)
        {
            case Map::Lin: return lo + (hi - lo) * n;
            case Map::Exp: return lo * std::pow (hi / lo, n);
            case Map::Pow: return lo + (hi - lo) * n * n * n;
            default:       return std::round (lo + (hi - lo) * n);
        }
    }
    float norm (float v) const
    {
        v = std::clamp (v, lo, hi);
        switch (map)
        {
            case Map::Exp: return std::log (v / lo) / std::log (hi / lo);
            case Map::Pow: return std::cbrt ((v - lo) / (hi - lo));
            default:       return (v - lo) / (hi - lo);
        }
    }
};

const std::vector<ParamDef>& defs();                 // tabela od TOTAL elemenata
int  indexOfId (const std::string& id);              // -1 ako ne postoji
std::string textFor (int index, float realValue);    // tekst za GUI i host
std::string destName (int dest);                     // 0 = off, inace indeks+1
extern const char* voiceNames[NV];
extern const char* trackNames[NT];
extern const std::vector<std::string> chWave, chSrc, chSync, chCond, chSpeed;
extern const float syncLen16[];                      // duzina u 16-inama
extern const float speedVal[];
}
