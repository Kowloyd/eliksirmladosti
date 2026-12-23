#include "Factory.h"
#include "Sequencer.h"

namespace lxr
{
// ---------------------------------------------------------------- Init kit
const char* initRecipe (int v)
{
    static const char* r[] {
     "o1Coarse=32 peAmt=36 peDec=70 peCurve=-80 aeDec=380 aeCurve=-35 trWave=2 trLevel=25 mxVol=-5",
     "o1Coarse=45 peAmt=18 peDec=90 aeDec=320 aeCurve=-45 mxVol=-8 mxPan=-20",
     "o1Coarse=52 peAmt=18 peDec=80 aeDec=260 aeCurve=-45 mxVol=-8 mxPan=20",
     "o1Coarse=54 o1Level=55 o2Coarse=62 o2Level=20 peAmt=14 peDec=30 nzLevel=75 aeDec=230 aeCurve=-60 fiType=1 fiFreq=1500 fiRes=15 trWave=2 trLevel=20 mxVol=-7",
     "o1Level=0 nzLevel=100 aeAtt=28 aeRpt=3 aeDec=260 aeCurve=-80 fiType=2 fiFreq=1250 fiRes=45 mxVol=-1",
     "o1Wave=3 o1Coarse=100 o2Wave=3 o2Coarse=107 fmAmt=55 o3Wave=3 o3Coarse=111 o3Amt=48 nzLevel=25 aeDec=70 aeDec2=480 aeCurve=-60 fiType=1 fiFreq=7500 fiRes=15 mxVol=-9" };
    return r[v];
}

// ---------------------------------------------------------------- recepti
#define K_808   "o1Coarse=30 peAmt=24 peDec=45 peCurve=-90 aeDec=1100 aeCurve=-45 trWave=2 trLevel=15 trFreq=0.6 dsAmt=8 mxVol=-4"
#define K_909   "o1Coarse=33 peAmt=44 peDec=62 peCurve=-85 aeDec=360 aeCurve=-30 trWave=3 trLevel=45 dsAmt=20 shAtt=15 mxVol=-5"
#define K_HARD  "o1Coarse=31 peAmt=54 peDec=95 peCurve=-75 aeDec=420 aeCurve=-15 trWave=2 trLevel=60 dsType=1 dsAmt=42 fiType=0 fiFreq=9000 fiDrive=30 mxVol=-6"
#define K_FM    "o1Coarse=32 fmMode=1 fmAmt=48 fmRatio=4 fmFb=20 peAmt=38 peDec=55 peFm=100 aeDec=340 aeCurve=-40 trWave=0 trLevel=25 mxVol=-5"
#define K_SUB   "o1Coarse=27 peAmt=19 peDec=30 aeAtt=2 aeDec=900 aeCurve=10 shSus=20 mxVol=-4"
#define K_FOLD  "o1Coarse=33 peAmt=30 peDec=80 aeDec=450 aeCurve=-35 dsFold=34 meDec=120 meAmt=35 meDest=63 trWave=5 trLevel=50 mxVol=-7"
#define K_GLITCH "o1Coarse=36 o1Wave=1 peAmt=60 peDec=28 peCurve=-95 aeDec=160 aeCurve=-20 dsBits=5 dsRate=45 trWave=1 trLevel=70 mxVol=-6"
#define T_LOW   "o1Coarse=41 peAmt=14 peDec=110 aeDec=420 aeCurve=-50 trWave=12 trLevel=30 mxVol=-7 mxPan=-30"
#define T_HI    "o1Coarse=48 peAmt=14 peDec=90 aeDec=330 aeCurve=-50 trWave=12 trLevel=30 mxVol=-7 mxPan=30"
#define T_ZAP   "o1Coarse=50 o1Wave=1 peAmt=48 peDec=140 peCurve=-55 aeDec=190 aeCurve=-20 mxVol=-9 mxPan=25"
#define T_CONGA "o1Coarse=57 fmMode=1 fmAmt=22 fmRatio=3 peAmt=5 peDec=25 aeDec=230 aeCurve=-65 trWave=5 trLevel=45 mxVol=-8 mxPan=-25"
#define P_COW   "o1Wave=3 o1Coarse=71 o2Wave=3 o2Coarse=78 fmMode=0 fmAmt=50 aeDec=330 aeCurve=-85 fiType=2 fiFreq=1700 fiRes=55 mxVol=-5 mxPan=30"
#define P_BELL  "o1Coarse=76 fmMode=1 fmAmt=34 fmRatio=8 peFm=70 peDec=700 aeDec=1300 aeCurve=-75 mxVol=-13 mxPan=-35 mxWidth=40"
#define P_BLIP  "o1Coarse=84 aeDec=45 aeCurve=-30 trWave=2 trLevel=30 mxVol=-11 mxPan=40"
#define P_WOOD  "o1Coarse=82 fmMode=1 fmAmt=26 fmRatio=6 peAmt=8 peDec=10 aeDec=60 aeCurve=-60 trWave=6 trLevel=40 mxVol=-9 mxPan=-40"
#define P_METAL "o1Coarse=62 fmMode=1 fmAmt=62 fmRatio=10 fmFb=45 aeDec=420 aeCurve=-65 fiType=1 fiFreq=500 dsRate=22 mxVol=-12 mxPan=35 mxWidth=50"
#define B_ACID  "o1Wave=2 o1Coarse=33 aeDec=280 aeCurve=-20 fiType=6 fiFreq=260 fiRes=78 fiEnv=45 meDec=190 fiDrive=30 mxVol=-10"
#define B_REESE "o1Wave=2 o1Coarse=31 o1Fine=-12 o2Wave=2 o2Coarse=31 o2Fine=14 fmMode=0 fmAmt=50 aeMode=0 aeDec=700 aeCurve=30 fiFreq=700 fiRes=25 dsType=2 dsAmt=25 mxVol=-9"
#define S_909   "o1Coarse=54 o1Level=60 o2Coarse=61 o2Level=25 peAmt=16 peDec=28 nzLevel=80 aeDec=240 aeCurve=-55 fiType=1 fiFreq=1800 fiRes=12 trWave=2 trLevel=30 mxVol=-6"
#define S_808   "o1Coarse=55 o1Level=60 o2Coarse=66 o2Level=40 nzLevel=55 nzDecay=170 aeDec=260 aeCurve=-70 fiType=1 fiFreq=2600 fiRes=5 trWave=2 trLevel=15 mxVol=-6"
#define S_CRACK "o1Coarse=58 o1Wave=1 o1Level=65 peAmt=30 peDec=18 nzLevel=90 aeDec=130 aeCurve=-30 fiType=5 fiFreq=3200 fiRes=45 dsType=1 dsAmt=30 trWave=6 trLevel=50 mxVol=-9"
#define S_LOFI  "o1Coarse=52 o1Level=65 nzLevel=85 nzType=2 nzRate=9000 aeDec=290 aeCurve=-55 fiType=2 fiFreq=2200 fiRes=20 dsBits=7 dsRate=42 mxVol=-4"
#define S_ZAP   "o1Coarse=50 o1Level=100 peAmt=50 peDec=60 peCurve=-60 nzLevel=25 aeDec=170 aeCurve=-30 mxVol=-7"
#define S_RIM   "o1Coarse=71 o1Wave=3 o1Level=55 o2Coarse=78 o2Level=40 nzLevel=15 aeDec=38 aeCurve=-40 trWave=6 trLevel=70 mxVol=-7"
#define S_GATE  "o1Coarse=53 o1Level=50 nzLevel=100 nzColor=-30 aeDec=330 aeCurve=85 fiType=1 fiFreq=500 shAtt=30 mxWidth=60 mxVol=-10"
#define C_808   "o1Level=0 nzLevel=100 aeAtt=28 aeRpt=3 aeDec=300 aeCurve=-85 fiType=2 fiFreq=1150 fiRes=50 mxVol=0 mxWidth=35"
#define C_SNAP  "o1Level=0 nzLevel=100 aeAtt=9 aeRpt=2 aeDec=110 aeCurve=-60 fiType=2 fiFreq=2300 fiRes=60 trWave=13 trLevel=60 mxVol=-1"
#define C_RIDE  "o1Wave=3 o1Coarse=93 o2Wave=3 o2Coarse=100 fmAmt=50 o3Wave=0 o3Coarse=105 o3Amt=55 aeDec=1900 aeCurve=-75 fiType=2 fiFreq=6200 fiRes=35 mxVol=-5 mxWidth=70"
#define C_CRASH "o1Wave=3 o1Coarse=88 o2Wave=3 o2Coarse=103 fmAmt=80 o3Wave=5 o3Coarse=112 o3Amt=70 nzLevel=60 aeDec=2600 aeCurve=-70 fiType=1 fiFreq=3500 mxVol=-10 mxWidth=90"
#define C_GONG  "o1Wave=0 o1Coarse=47 o2Coarse=58 o2Fine=37 fmAmt=62 o3Coarse=65 o3Fine=-23 o3Amt=45 peFm=80 peDec=1500 aeDec=2800 aeCurve=-60 fiType=0 fiFreq=8000 mxVol=-9 mxWidth=80"
#define C_NOISE "o1Wave=5 o1Coarse=70 o1Level=70 nzLevel=60 nzType=2 nzRate=6000 aeDec=350 aeCurve=-40 fiType=3 fiFreq=1800 fiRes=70 fiEnv=50 meDec=180 dsRate=35 mxVol=-4 mxWidth=60"
#define H_808   "o1Wave=3 o1Coarse=97 o2Wave=3 o2Coarse=101 o2Fine=30 fmAmt=38 o3Wave=3 o3Coarse=106 o3Amt=35 nzLevel=10 aeDec=62 aeDec2=520 aeCurve=-60 fiType=1 fiFreq=8200 fiRes=20 mxVol=-7"
#define H_909   "o1Wave=3 o1Coarse=104 o2Wave=3 o2Coarse=109 fmAmt=62 o3Wave=5 o3Coarse=112 o3Amt=55 nzLevel=60 aeDec=75 aeDec2=420 aeCurve=-50 fiType=1 fiFreq=7000 fiRes=10 mxVol=-9"
#define H_TICK  "o1Coarse=112 o2Coarse=117 fmAmt=40 o3Coarse=99 o3Amt=30 aeDec=26 aeDec2=160 aeCurve=-50 fiType=1 fiFreq=6000 trWave=4 trLevel=50 mxVol=-8"
#define H_DIRT  "o1Wave=3 o1Coarse=92 o2Wave=2 o2Coarse=99 fmAmt=75 o3Wave=3 o3Coarse=86 o3Amt=60 nzType=2 nzRate=14000 nzLevel=40 aeDec=85 aeDec2=380 aeCurve=-35 fiType=2 fiFreq=7800 fiRes=30 dsBits=6 dsRate=30 dsAmt=25 mxVol=-7 mxWidth=40"
#define H_NOISE "o1Level=0 nzLevel=100 nzColor=60 aeDec=55 aeDec2=350 aeCurve=-60 fiType=1 fiFreq=8500 fiRes=25 mxVol=-7"

const std::vector<FactoryKit> factoryKits {
 { "Init",            "Basic",      { "", "", "", "", "", "" }, "" },
 { "Eight-O Deep",    "Classic",    { K_808, T_LOW, P_COW, S_808, C_808, H_808 }, "" },
 { "Nine Warehouse",  "Classic",    { K_909, T_LOW, T_HI, S_909, C_808, H_909 }, "v5_mxOut=1 v4_mxOut=1 fxCmpOn=1 fxCmpThr=-22 fxCmpGain=5" },
 { "Tar Industrial",  "Industrial", { K_HARD, P_METAL, T_ZAP, S_CRACK, C_NOISE, H_DIRT }, "v2_mxOut=1 v3_mxOut=1 v5_mxOut=1 fxDrvOn=1 fxDrvType=2 fxDrvAmt=38 fxDrvTone=6000 fxDrvVol=-6 lfo1_rate=0.3 lfo1_depth=25 lfo1_dest=D:v2_fiFreq" },
 { "FM Foundry",      "FM",         { K_FM, P_BELL, P_WOOD, S_RIM, C_GONG, H_TICK }, "v2_mxOut=1 v3_mxOut=1 fxDlyOn=1 fxDlySync=10 fxDlyFb=45 fxDlyMix=25 lfo1_rate=0.17 lfo1_depth=18 lfo1_dest=D:v2_fmAmt" },
 { "Rust Belt",       "Industrial", { K_FOLD, P_METAL, B_REESE, S_GATE, C_CRASH, H_DIRT }, "v4_mxOut=1 v3_mxOut=1 fxCrsOn=1 fxCrsBits=9 fxCrsRate=22 fxCrsMix=55" },
 { "Bitrot IDM",      "Glitch",     { K_GLITCH, P_BLIP, P_WOOD, S_LOFI, C_SNAP, H_TICK }, "v2_mxOut=1 v3_mxOut=1 v5_mxOut=1 fxDlyOn=1 fxDlySync=13 fxDlyFb=55 fxDlyMix=30 lfo1_wave=5 lfo1_sync=14 lfo1_depth=40 lfo1_dest=D:v2_o1Coarse lfo2_wave=5 lfo2_sync=11 lfo2_depth=35 lfo2_dest=D:v4_dsRate mx1_src=30 mx1_dst=D:v6_fiFreq mx1_amt=20" },
 { "Acid Bunker",     "Techno",     { K_909, B_ACID, T_ZAP, S_909, C_808, H_909 }, "lfo1_sync=2 lfo1_wave=1 lfo1_depth=22 lfo1_dest=D:v2_fiFreq v2_mxOut=1 fxDrvOn=1 fxDrvType=0 fxDrvAmt=30 fxDrvVol=-5 fxDlyOn=1 fxDlySync=10 fxDlyMix=16" },
 { "Minimal Glass",   "Techno",     { K_SUB, P_BLIP, P_BELL, S_RIM, C_SNAP, H_TICK }, "v2_mxOut=1 v3_mxOut=1 v4_mxOut=1 fxDlyOn=1 fxDlySync=10 fxDlyTone=3000 fxDlyFb=50 fxDlyMix=22 lfo1_rate=0.21 lfo1_depth=20 lfo1_dest=D:v3_fmAmt" },
 { "Dub Chamber",     "Techno",     { K_SUB, T_CONGA, P_COW, S_ZAP, C_808, H_808 }, "v3_mxOut=1 v4_mxOut=1 v5_mxOut=1 fxDlyOn=1 fxDlySync=10 fxDlyTone=1600 fxDlyFb=72 fxDlyMix=45 lfo1_rate=0.11 lfo1_depth=15 lfo1_dest=D:fxDlyTone" },
 { "Electro Wire",    "Electro",    { K_808, T_ZAP, P_COW, S_ZAP, C_808, H_808 }, "v2_mxOut=1 fxRngOn=1 fxRngFreq=330 fxRngMix=30" },
 { "Drum'n'Steel",    "Breaks",     { K_909, B_REESE, P_METAL, S_CRACK, C_RIDE, H_909 }, "v4_mxOut=1 fxCmpOn=1 fxCmpThr=-20 fxCmpRatio=6 fxCmpGain=5 lfo1_sync=3 lfo1_depth=25 lfo1_dest=D:v2_fiFreq" },
 { "Gamelan Error",   "FM",         { T_CONGA, P_BELL, P_WOOD, S_RIM, C_GONG, H_TICK }, "v2_mxOut=1 v3_mxOut=1 v5_mxOut=1 fxRngOn=1 fxRngFreq=97 fxRngMix=25 fxDlyOn=1 fxDlyType=1 fxDlySync=13 fxDlyMix=22 mx1_src=26 mx1_dst=D:v2_o1Coarse mx1_amt=9 mx2_src=27 mx2_dst=D:v3_o1Coarse mx2_amt=12" },
 { "Noise Ritual",    "Abstract",   { K_FOLD, P_METAL, B_REESE, S_GATE, C_NOISE, H_NOISE }, "v2_mxOut=1 v3_mxOut=1 v5_mxOut=1 fxDrvOn=1 fxDrvType=1 fxDrvAmt=22 fxDrvVol=-6 fxDlyOn=1 fxDlySync=0 fxDlyTime=17 fxDlyFb=70 fxDlyMix=40 lfo1_rate=0.09 lfo1_depth=45 lfo1_dest=D:fxDlyTime lfo2_wave=7 lfo2_rate=0.7 lfo2_depth=40 lfo2_dest=D:v5_fiFreq" },
 { "Hardline",        "Industrial", { K_HARD, T_LOW, T_ZAP, S_909, C_RIDE, H_909 }, "mx1_src=7 mx1_dst=D:v5_mxVol mx1_amt=-35" },
 { "Tape Boxes",      "Lo-Fi",      { K_808 " dsBits=9 dsRate=25", T_CONGA " dsRate=30", P_WOOD " dsRate=30", S_LOFI, C_SNAP " dsRate=35", H_808 " dsRate=30" }, "v1_mxOut=1 v2_mxOut=1 v3_mxOut=1 v4_mxOut=1 v5_mxOut=1 v6_mxOut=1 fxDrvOn=1 fxDrvAmt=20 fxDrvTone=8000 fxDrvVol=-3" },
};

void kitToNorm (const FactoryKit& k, float* n)
{
    auto& D = defs();
    for (int i = 0; i < TOTAL; ++i) if (D[(size_t) i].exists && D[(size_t) i].kit) n[i] = D[(size_t) i].norm (D[(size_t) i].def);
    for (int v = 0; v < NV; ++v)
    {
        // neprazan recept krece od "cistog" glasa, pa cuva samo osnovne postavke
        if (*k.voice[v])
        {
            const char* clean = "o1Wave=0 o1Coarse=48 o1Level=100 o2Wave=0 o2Coarse=60 o2Level=0 fmAmt=0 fmRatio=0 fmFb=0 o3Wave=0 o3Coarse=72 o3Amt=0 nzLevel=0 trLevel=0 peAmt=0 peDec=60 peCurve=-70 aeAtt=0 aeRpt=0 aeDec=300 aeDec2=600 aeCurve=-50 fiType=0 fiFreq=20000 fiRes=0 mxVol=-6 mxPan=0";
            for (auto* txt : { clean, k.voice[v] }) parseRecipe (txt, [&] (const std::string& key, float x) { int i = indexOfId ("v" + std::to_string (v + 1) + "_" + key); if (i >= 0) n[i] = D[(size_t) i].norm (x); });
        }
    }
    std::istringstream is (k.global); std::string tok;
    while (is >> tok)
    {
        auto e = tok.find ('='); int i = indexOfId (tok.substr (0, e)); auto s = tok.substr (e + 1); if (i < 0) continue;
        float x = s.rfind ("D:", 0) == 0 ? (float) (indexOfId (s.substr (2)) + 1) : parseNum (s.c_str());
        n[i] = D[(size_t) i].norm (x);
    }
}

// ---------------------------------------------------------------- paterni
// X akcent, x normalno, o tiho, 2/3/4 = ratchet, ? = 50% vjerovatnoca, f = flam
const std::vector<FactoryPattern> factoryPatterns {
 { "Warehouse",     "Techno",  { "X...X...X...X...", "", "..........o...o.", "....x.......x...", "............x...", "x.o.x.o.x.o.x.oo", "..X...X...X...X." } },
 { "808 Slow",      "Classic", { "X.....x...X.....", "............o.?.", "..o...o...o..o..", "....X.......X...", "............x...", "x.xxx.x2x.xxx.x3", "......x.......x." } },
 { "Electro Funk",  "Electro", { "X..x..X...x.....", "......x......x..", "x..x..x...x..x..", "....X.......X..o", "............x...", "x.x.x.x.x.x.x.xx", "..............X." } },
 { "Broken IDM",    "Glitch",  { "X..o..x.?.X..2..", "..x..?...x...3..", "x....x.o..?..x..", "....X..o.4..X.?.", "......?.......x.", "xo2xo.xx3.xoxo4x", ".....x....?....." } },
 { "Poly 5/7/11",   "Glitch",  { "X...X...X...X...", "x..x.", "x..o..x", "....X.......X...", "x....o.....", "x.xox.xox", "......x" } },
 { "Half Step",     "Breaks",  { "X.....x.......x.........X.......", "................x......x........", "", "........X...............X.....o.", "................f...............", "x.x.x.x.x.x2x.x.x.x.x.x.x.x3x.xx", "..............x...............x." } },
 { "Two Step",      "Breaks",  { "X.........X.....", "x..x.....x....x.", "", "....X..o.o..X...", "", "x.x.x.xox.x.x.x2", "......x........." } },
 { "Industrial 4",  "Industrial",{ "X...X...X...X.2.", "..x...x...x..x..", ".......x.....x..", "....X.......X..2", "x...............", "xxxxxxxxxxxxxxxx", "" } },
 { "Minimal Tick",  "Techno",  { "X...X...X...X...", "...o..x....o..?.", "x............o..", "..............o.", "....x.......x...", "..x...x...x...x.", "" } },
 { "Acid Line",     "Techno",  { "X...X...X...X...", "x.xx..x.xx.x.xx.", "", "....x.......x...", "............x...", "..x...x...x...x.", "......x.......x." } },
 { "Dub Space",     "Techno",  { "X.......x.......X.......x.......", "......x.........", "...x......x.....", "............x...", "....x...........", "..x...x...x...x.", "" } },
 { "Tribal Roll",   "Classic", { "X...X...X...X...", "x.ox.ox.x.ox.oxx", "..x..x..x..x.x.o", "....o..o....o.oo", "", "xoxoxoxoxoxoxoxo", "" } },
 { "Drill Ratchet", "Glitch",  { "X.....X..x......", "", "?......?....x...", "....X.....2.X...", "............3...", "x3x.x4x.3.x.x2x4", "..........x....." } },
 { "Triplet Feel",  "Classic", { "X.....X.....", "...x.....x..", "......o....o", "...X.....X..", "", "x.ox.ox.ox.o", "..x.....x..." } },
 { "Ritual 48",     "Abstract",{ "X.........x.......X.....x.......X.........x.....", "....x.......?...", "x..........", "........f.......................X...............", "X...............................................", "o.x.o.x.o", "" } },
 { "Straight Rock", "Classic", { "X......xX.x.....", "", "", "....X.......X...", "", "x.x.x.x.x.x.x.x.", "" } },
};

void loadFactoryPattern (const FactoryPattern& f, Pattern& p)
{
    p = Pattern();
    for (int t = 0; t < NT; ++t)
    {
        std::string s = f.trk[t]; if (s.empty()) continue;
        p.t[t].len = (uint8_t) s.size();
        for (size_t i = 0; i < s.size() && i < NSTEP; ++i)
        {
            Step& st = p.t[t].s[i]; char c = s[i]; if (c == '.') continue;
            st.on = (uint8_t) 1; st.vel = (uint8_t) (c == 'X' ? 124 : c == 'o' ? 55 : 95);
            if (c >= '2' && c <= '8') st.ratch = (uint8_t) (c - '0');
            if (c == '?') st.prob = (uint8_t) 50;
            if (c == 'f') st.flam = (uint8_t) 22;
        }
    }
}
}
