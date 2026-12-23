#include "Params.h"
#include "Factory.h"
#include <map>
#include <cstdio>
#include <cstdlib>

namespace lxr
{
using S = std::vector<std::string>;
const char* voiceNames[NV] = { "DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CLAP/CYM", "HI-HAT" };
const char* trackNames[NT] = { "DRUM 1", "DRUM 2", "DRUM 3", "SNARE", "CLAP/CYM", "CL HAT", "OP HAT" };

const S chWave { "Sine", "Tri", "Saw", "Square", "PWM", "Noise" };
static const S chFm { "Mix", "FM" }, chAe { "AD", "ADSR" }, chNoise { "White", "Pink", "Digital", "Crackle" };
static const S chRatio { "Coarse", "0.5", "1", "1.41", "1.5", "2", "2.76", "3", "3.5", "4", "5.4", "7", "8.93", "11" };
static const S chTr { "Snap", "Offset", "Click", "Click 2", "Tick", "Thump", "Rim", "Drip", "Hat", "Clap", "Kick 2", "Snare", "Tom", "Finger" };
static const S chFilt { "LP", "HP", "BP", "UBP", "Notch", "Peak", "LP2" }, chRoute { "Noise", "All" };
static const S chDist { "Soft", "Hard", "Tube", "Rect" }, chOut { "Main", "FX bus", "Direct" };
const S chSync { "Free", "8 bar", "4 bar", "2 bar", "1 bar", "1/2", "1/2T", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16.", "1/16", "1/16T", "1/32", "1/64" };
const float syncLen16[] = { 4, 128, 64, 32, 16, 8, 16.f/3, 6, 4, 8.f/3, 3, 2, 4.f/3, 1.5f, 1, 2.f/3, .5f, .25f };
static const S chLfo { "Sine", "Tri", "Saw up", "Saw dn", "Square", "S&H", "Random", "Smooth", "Exp up", "Exp dn" };
static const S chRtg { "Off", "D1", "D2", "D3", "SN", "CL", "CH", "OH", "Any" };
static const S chClk { "Host", "Internal", "MIDI clk" };
static const S chRoll { "Off", "1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32", "1/32T", "1/64" };
static const S chRep { "Off", "16", "8", "4", "3", "2", "1", "1/2", "1/4" };
static const S chDrv { "Tube", "Fold", "Clip" }, chRing { "Sine", "Tri", "Saw", "Square" }, chDly { "Mono", "PingPong" };
const S chCond { "Always", "1:2", "2:2", "1:3", "2:3", "3:3", "1:4", "2:4", "3:4", "4:4", "First", "Fill", "No fill" };
const S chSpeed { "1/8x", "1/4x", "1/2x", "2/3x", "3/4x", "1x", "5/4x", "4/3x", "3/2x", "2x", "3x", "4x" };
const float speedVal[] = { .125f, .25f, .5f, 2.f/3, .75f, 1, 1.25f, 4.f/3, 1.5f, 2, 3, 4 };
const S chSrc = [] {
    S s { "Off" };
    const char* v[] { "D1", "D2", "D3", "SN", "CL", "HH" };
    for (int i = 1; i <= 6; ++i) s.push_back ("LFO " + std::to_string (i));
    for (auto* k : { "Amp EG ", "Mod EG ", "Velo ", "Rnd " }) for (auto* n : v) s.push_back (std::string (k) + n);
    for (auto* k : { "Mod whl", "Pitch bd", "Aftertch", "Macro 1", "Macro 2", "Macro 3", "Macro 4" }) s.push_back (k);
    return s;
}();

struct Row { int p; const char *key, *label, *name, *group, *unit; float lo, hi, def; Map map; int mask; const S* ch; };

static const Row voiceRows[] = {
 { o1Wave,  "o1Wave",  "WAVE",  "Osc 1 Wave",      "OSC 1", "", 0,5,0,       Map::Choice, ALL, &chWave },
 { o1Coarse,"o1Coarse","COARSE","Osc 1 Coarse",    "OSC 1", "st",0,127,48,   Map::Lin, ALL, 0 },
 { o1Fine,  "o1Fine",  "FINE",  "Osc 1 Fine",      "OSC 1", "ct",-100,100,0, Map::Lin, ALL, 0 },
 { o1PW,    "o1PW",    "PW",    "Osc 1 Pulsewidth","OSC 1", "%",2,98,50,     Map::Lin, ALL, 0 },
 { o1Phase, "o1Phase", "PHASE", "Osc 1 Phase",     "OSC 1", "deg",0,360,0,   Map::Lin, ALL, 0 },
 { o1Level, "o1Level", "LEVEL", "Osc 1 Level",     "OSC 1", "%",0,100,100,   Map::Lin, ALL, 0 },
 { o2Wave,  "o2Wave",  "WAVE",  "Osc 2 Wave",      "OSC 2", "", 0,5,0,       Map::Choice, ALL, &chWave },
 { o2Coarse,"o2Coarse","COARSE","Osc 2 Coarse",    "OSC 2", "st",0,127,60,   Map::Lin, ALL, 0 },
 { o2Fine,  "o2Fine",  "FINE",  "Osc 2 Fine",      "OSC 2", "ct",-100,100,0, Map::Lin, ALL, 0 },
 { o2PW,    "o2PW",    "PW",    "Osc 2 Pulsewidth","OSC 2", "%",2,98,50,     Map::Lin, ALL, 0 },
 { o2Phase, "o2Phase", "PHASE", "Osc 2 Phase",     "OSC 2", "deg",0,360,0,   Map::Lin, ALL, 0 },
 { o2Level, "o2Level", "LEVEL", "Osc 2 Level",     "OSC 2", "%",0,100,0,     Map::Lin, ALL, 0 },
 { fmMode,  "fmMode",  "MODE",  "FM Mode",         "FM", "", 0,1,1,          Map::Choice, DRUM, &chFm },
 { fmAmt,   "fmAmt",   "AMOUNT","FM Amount (2>1)", "FM", "%",0,100,0,        Map::Lin, DRUM|METAL|HAT, 0 },
 { fmRatio, "fmRatio", "RATIO", "FM Ratio",        "FM", "", 0,13,0,         Map::Choice, ALL, &chRatio },
 { fmFb,    "fmFb",    "FEEDBK","FM Feedback",     "FM", "%",0,100,0,        Map::Lin, DRUM|METAL|HAT, 0 },
 { o3Wave,  "o3Wave",  "WAVE",  "Osc 3 Wave",      "OSC 3", "", 0,5,0,       Map::Choice, METAL|HAT, &chWave },
 { o3Coarse,"o3Coarse","COARSE","Osc 3 Coarse",    "OSC 3", "st",0,127,72,   Map::Lin, METAL|HAT, 0 },
 { o3Fine,  "o3Fine",  "FINE",  "Osc 3 Fine",      "OSC 3", "ct",-100,100,0, Map::Lin, METAL|HAT, 0 },
 { o3Amt,   "o3Amt",   "FM 3>1","FM Amount (3>1)", "OSC 3", "%",0,100,0,     Map::Lin, METAL|HAT, 0 },
 { nzType,  "nzType",  "TYPE",  "Noise Type",      "NOISE", "", 0,3,0,       Map::Choice, ALL, &chNoise },
 { nzRate,  "nzRate",  "RATE",  "Noise Rate",      "NOISE", "Hz",50,48000,48000, Map::Exp, ALL, 0 },
 { nzColor, "nzColor", "COLOUR","Noise Colour",    "NOISE", "%",-100,100,0,  Map::Lin, ALL, 0 },
 { nzLevel, "nzLevel", "LEVEL", "Noise Level",     "NOISE", "%",0,100,0,     Map::Lin, ALL, 0 },
 { nzDecay, "nzDecay", "DECAY", "Noise Decay",     "NOISE", "ms",5,5000,5000,Map::Exp, ALL, 0 },
 { trWave,  "trWave",  "TYPE",  "Transient Type",  "TRANSIENT", "", 0,13,2,  Map::Choice, ALL, &chTr },
 { trLevel, "trLevel", "LEVEL", "Transient Level", "TRANSIENT", "%",0,100,0, Map::Lin, ALL, 0 },
 { trFreq,  "trFreq",  "FREQ",  "Transient Freq",  "TRANSIENT", "x",.25f,4,1,Map::Exp, ALL, 0 },
 { trDecay, "trDecay", "DECAY", "Transient Decay", "TRANSIENT", "ms",1,60,30,Map::Exp, ALL, 0 },
 { peAtt,   "peAtt",   "ATTACK","Pitch EG Attack", "PITCH EG", "ms",0,500,0, Map::Pow, ALL, 0 },
 { peDec,   "peDec",   "DECAY", "Pitch EG Decay",  "PITCH EG", "ms",1,4000,60,Map::Exp, ALL, 0 },
 { peCurve, "peCurve", "CURVE", "Pitch EG Curve",  "PITCH EG", "",-100,100,-70,Map::Lin, ALL, 0 },
 { peAmt,   "peAmt",   "AMOUNT","Pitch EG Amount", "PITCH EG", "st",-72,72,0, Map::Lin, ALL, 0 },
 { peVel,   "peVel",   "VELO",  "Pitch EG Velocity","PITCH EG", "%",0,100,0, Map::Lin, ALL, 0 },
 { peFm,    "peFm",    "> FM",  "Pitch EG to FM",  "PITCH EG", "%",0,100,0,  Map::Lin, DRUM|METAL|HAT, 0 },
 { aeMode,  "aeMode",  "MODE",  "Amp EG Mode",     "AMP EG", "", 0,1,0,      Map::Choice, ALL, &chAe },
 { aeAtt,   "aeAtt",   "ATTACK","Amp EG Attack",   "AMP EG", "ms",0,1000,0,  Map::Pow, ALL, 0 },
 { aeDec,   "aeDec",   "DECAY", "Amp EG Decay",    "AMP EG", "ms",5,8000,300,Map::Exp, ALL, 0 },
 { aeDec2,  "aeDec2",  "D OPEN","Open Hat Decay",  "AMP EG", "ms",5,8000,600,Map::Exp, HAT, 0 },
 { aeSus,   "aeSus",   "SUSTAIN","Amp EG Sustain", "AMP EG", "%",0,100,50,   Map::Lin, ALL, 0 },
 { aeRel,   "aeRel",   "RELEASE","Amp EG Release", "AMP EG", "ms",2,8000,150,Map::Exp, ALL, 0 },
 { aeCurve, "aeCurve", "CURVE", "Amp EG Curve",    "AMP EG", "",-100,100,-50,Map::Lin, ALL, 0 },
 { aeRpt,   "aeRpt",   "REPEAT","Amp EG Repeat",   "AMP EG", "", 0,8,0,      Map::Int, ALL, 0 },
 { aeGate,  "aeGate",  "GATE",  "Sequencer Gate",  "AMP EG", "ms",5,4000,120,Map::Exp, ALL, 0 },
 { aeVel,   "aeVel",   "VEL>VOL","Velocity to Volume","AMP EG", "%",0,100,80,Map::Lin, ALL, 0 },
 { fiType,  "fiType",  "TYPE",  "Filter Type",     "FILTER", "", 0,6,0,      Map::Choice, ALL, &chFilt },
 { fiFreq,  "fiFreq",  "CUTOFF","Filter Cutoff",   "FILTER", "Hz",20,20000,20000,Map::Exp, ALL, 0 },
 { fiRes,   "fiRes",   "RESO",  "Filter Resonance","FILTER", "%",0,100,0,    Map::Lin, ALL, 0 },
 { fiDrive, "fiDrive", "DRIVE", "Filter Drive",    "FILTER", "%",0,100,0,    Map::Lin, ALL, 0 },
 { fiEnv,   "fiEnv",   "MOD EG","Mod EG to Cutoff","FILTER", "%",-100,100,0, Map::Lin, ALL, 0 },
 { fiVel,   "fiVel",   "VELO",  "Velocity to Cutoff","FILTER", "%",-100,100,0,Map::Lin, ALL, 0 },
 { fiKey,   "fiKey",   "KEYTRK","Filter Key Track","FILTER", "%",0,100,0,    Map::Lin, ALL, 0 },
 { fiRoute, "fiRoute", "ROUTE", "Filter Route",    "FILTER", "", 0,1,0,      Map::Choice, SNARE, &chRoute },
 { meAtt,   "meAtt",   "ATTACK","Mod EG Attack",   "MOD EG", "ms",0,2000,0,  Map::Pow, ALL, 0 },
 { meDec,   "meDec",   "DECAY", "Mod EG Decay",    "MOD EG", "ms",2,8000,150,Map::Exp, ALL, 0 },
 { meSus,   "meSus",   "SUSTAIN","Mod EG Sustain", "MOD EG", "%",0,100,0,    Map::Lin, ALL, 0 },
 { meRel,   "meRel",   "RELEASE","Mod EG Release", "MOD EG", "ms",2,8000,150,Map::Exp, ALL, 0 },
 { meCurve, "meCurve", "CURVE", "Mod EG Curve",    "MOD EG", "",-100,100,-50,Map::Lin, ALL, 0 },
 { meAmt,   "meAmt",   "AMOUNT","Mod EG Amount",   "MOD EG", "%",-100,100,0, Map::Lin, ALL, 0 },
 { meDest,  "meDest",  "DEST",  "Mod EG Dest",     "MOD EG", "", 0,VP_N,0,   Map::LocalDest, ALL, 0 },
 { dsType,  "dsType",  "TYPE",  "Distortion Type", "VOICE FX", "", 0,3,0,    Map::Choice, ALL, &chDist },
 { dsAmt,   "dsAmt",   "DRIVE", "Distortion",      "VOICE FX", "%",0,100,0,  Map::Lin, ALL, 0 },
 { dsFold,  "dsFold",  "FOLD",  "Wavefolder",      "VOICE FX", "%",0,100,0,  Map::Lin, ALL, 0 },
 { dsBits,  "dsBits",  "BITS",  "Bit Depth",       "VOICE FX", "bit",1,16,16,Map::Lin, ALL, 0 },
 { dsRate,  "dsRate",  "SR RED","Sample Rate Red.","VOICE FX", "%",0,100,0,  Map::Lin, ALL, 0 },
 { shAtt,   "shAtt",   "PUNCH", "Shaper Attack",   "VOICE FX", "%",-100,100,0,Map::Lin, ALL, 0 },
 { shSus,   "shSus",   "BODY",  "Shaper Sustain",  "VOICE FX", "%",-100,100,0,Map::Lin, ALL, 0 },
 { vlAmt,   "vlAmt",   "AMOUNT","Velocity Mod Amount","VELOCITY", "%",-100,100,0,Map::Lin, ALL, 0 },
 { vlDest,  "vlDest",  "DEST",  "Velocity Mod Dest","VELOCITY", "", 0,VP_N,0,Map::LocalDest, ALL, 0 },
 { mxVol,   "mxVol",   "VOLUME","Volume",          "OUTPUT", "dB",-60,12,0,  Map::Lin, ALL, 0 },
 { mxPan,   "mxPan",   "PAN",   "Pan",             "OUTPUT", "",-100,100,0,  Map::Lin, ALL, 0 },
 { mxWidth, "mxWidth", "WIDTH", "Stereo Width",    "OUTPUT", "%",0,100,0,    Map::Lin, ALL, 0 },
 { mxOut,   "mxOut",   "OUT",   "Output",          "OUTPUT", "", 0,2,0,      Map::Choice, ALL, &chOut },
 { mxMute,  "mxMute",  "M",     "Mute",            "OUTPUT", "", 0,1,0,      Map::Bool, ALL, 0 },
 { mxSolo,  "mxSolo",  "S",     "Solo",            "OUTPUT", "", 0,1,0,      Map::Bool, ALL, 0 },
};

static const Row globalRows[] = {
 { gMaster, "master", "MASTER","Master Volume", "MASTER", "dB",-60,6,-3, Map::Lin, 0, 0 },
 { gTempo,  "tempo",  "TEMPO", "Tempo",         "MASTER", "bpm",30,300,124, Map::Lin, 0, 0 },
 { gSwing,  "swing",  "SWING", "Swing",         "MASTER", "%",0,100,0,  Map::Lin, 0, 0 },
 { gSync,   "sync",   "CLOCK", "Clock Source",  "MASTER", "", 0,2,0,    Map::Choice, 0, &chClk },
 { gPlay,   "play",   "PLAY",  "Play",          "MASTER", "", 0,1,0,    Map::Bool, 0, 0 },
 { gSong,   "song",   "SONG",  "Song Mode",     "MASTER", "", 0,1,0,    Map::Bool, 0, 0 },
 { gRecQ,   "recq",   "REC QNT","Record Quantize","MASTER", "", 0,1,1,  Map::Bool, 0, 0 },
 { gMorph,  "morph",  "MORPH", "Kit Morph A>B", "PERFORM", "%",0,100,0, Map::Lin, 0, 0 },
 { gRoll,   "roll",   "ROLL",  "Pad Roll Rate", "PERFORM", "", 0,8,0,   Map::Choice, 0, &chRoll },
 { gRepeat, "repeat", "REPEAT","Beat Repeat (steps)","PERFORM", "", 0,8,0, Map::Choice, 0, &chRep },
 { gRatchet,"ratchet","RATCHET","Ratchet Multiply","PERFORM", "x",1,4,1, Map::Int, 0, 0 },
 { gFill,   "fill",   "FILL",  "Random Fill",   "PERFORM", "", 0,1,0,   Map::Bool, 0, 0 },
 { gDrive,  "mdrive", "DRIVE", "Master Drive",  "MASTER BUS", "%",0,100,0, Map::Lin, 0, 0 },
 { gRate,   "mrate",  "SR RED","Master Sample Rate Red.","MASTER BUS", "%",0,100,0, Map::Lin, 0, 0 },
 { gWidth,  "mwidth", "WIDTH", "Master Width",  "MASTER BUS", "%",0,200,100, Map::Lin, 0, 0 },
 { gLimit,  "limit",  "LIMIT", "Limiter",       "MASTER BUS", "", 0,1,1, Map::Bool, 0, 0 },
 { fxDrvOn,   "fxDrvOn",  "ON",   "FX Drive On",    "DRIVE", "", 0,1,0, Map::Bool, 1, 0 },
 { fxDrvType, "fxDrvType","TYPE", "FX Drive Type",  "DRIVE", "", 0,2,0, Map::Choice, 1, &chDrv },
 { fxDrvAmt,  "fxDrvAmt", "DRIVE","FX Drive Amount","DRIVE", "%",0,100,30, Map::Lin, 1, 0 },
 { fxDrvCol,  "fxDrvCol", "COLOUR","FX Drive Bias/Offset/Feedback","DRIVE", "%",0,100,0, Map::Lin, 1, 0 },
 { fxDrvTone, "fxDrvTone","TONE", "FX Drive Tone",  "DRIVE", "Hz",200,20000,20000, Map::Exp, 1, 0 },
 { fxDrvVol,  "fxDrvVol", "VOL",  "FX Drive Volume","DRIVE", "dB",-24,12,0, Map::Lin, 1, 0 },
 { fxDrvMix,  "fxDrvMix", "MIX",  "FX Drive Mix",   "DRIVE", "%",0,100,100, Map::Lin, 1, 0 },
 { fxRngOn,   "fxRngOn",  "ON",   "FX Ring On",     "RING MOD", "", 0,1,0, Map::Bool, 1, 0 },
 { fxRngWave, "fxRngWave","WAVE", "FX Ring Wave",   "RING MOD", "", 0,3,0, Map::Choice, 1, &chRing },
 { fxRngFreq, "fxRngFreq","FREQ", "FX Ring Freq",   "RING MOD", "Hz",1,8000,220, Map::Exp, 1, 0 },
 { fxRngMix,  "fxRngMix", "MIX",  "FX Ring Mix",    "RING MOD", "%",0,100,50, Map::Lin, 1, 0 },
 { fxCmpOn,   "fxCmpOn",  "ON",   "FX Comp On",     "COMPRESSOR", "", 0,1,0, Map::Bool, 1, 0 },
 { fxCmpThr,  "fxCmpThr", "THRESH","FX Comp Threshold","COMPRESSOR", "dB",-60,0,-18, Map::Lin, 1, 0 },
 { fxCmpRatio,"fxCmpRatio","RATIO","FX Comp Ratio", "COMPRESSOR", ":1",1,20,4, Map::Exp, 1, 0 },
 { fxCmpAtt,  "fxCmpAtt", "ATTACK","FX Comp Attack","COMPRESSOR", "ms",.1f,100,5, Map::Exp, 1, 0 },
 { fxCmpRel,  "fxCmpRel", "RELEASE","FX Comp Release","COMPRESSOR", "ms",10,1000,100, Map::Exp, 1, 0 },
 { fxCmpGain, "fxCmpGain","GAIN", "FX Comp Makeup", "COMPRESSOR", "dB",0,24,4, Map::Lin, 1, 0 },
 { fxCmpMix,  "fxCmpMix", "MIX",  "FX Comp Mix",    "COMPRESSOR", "%",0,100,100, Map::Lin, 1, 0 },
 { fxCrsOn,   "fxCrsOn",  "ON",   "FX Crusher On",  "CRUSHER", "", 0,1,0, Map::Bool, 1, 0 },
 { fxCrsBits, "fxCrsBits","BITS", "FX Crusher Bits","CRUSHER", "bit",1,16,8, Map::Lin, 1, 0 },
 { fxCrsRate, "fxCrsRate","SR RED","FX Crusher Rate","CRUSHER", "%",0,100,30, Map::Lin, 1, 0 },
 { fxCrsMix,  "fxCrsMix", "MIX",  "FX Crusher Mix", "CRUSHER", "%",0,100,100, Map::Lin, 1, 0 },
 { fxDlyOn,   "fxDlyOn",  "ON",   "FX Delay On",    "DELAY", "", 0,1,0, Map::Bool, 1, 0 },
 { fxDlyType, "fxDlyType","TYPE", "FX Delay Type",  "DELAY", "", 0,1,1, Map::Choice, 1, &chDly },
 { fxDlyTime, "fxDlyTime","TIME", "FX Delay Time",  "DELAY", "ms",1,2000,250, Map::Exp, 1, 0 },
 { fxDlySync, "fxDlySync","SYNC", "FX Delay Sync",  "DELAY", "", 0,17,10, Map::Choice, 1, &chSync },
 { fxDlyTone, "fxDlyTone","TONE", "FX Delay Tone",  "DELAY", "Hz",200,20000,5000, Map::Exp, 1, 0 },
 { fxDlyFb,   "fxDlyFb",  "FEEDBK","FX Delay Feedback","DELAY", "%",0,110,40, Map::Lin, 1, 0 },
 { fxDlyMix,  "fxDlyMix", "MIX",  "FX Delay Mix",   "DELAY", "%",0,100,30, Map::Lin, 1, 0 },
};
static const Row lfoRows[] = {
 { lRate,  "rate",  "RATE",  "Rate",  "LFO", "Hz",.02f,60,1, Map::Exp, 0, 0 },
 { lSync,  "sync",  "SYNC",  "Sync",  "LFO", "", 0,17,0, Map::Choice, 0, &chSync },
 { lWave,  "wave",  "WAVE",  "Wave",  "LFO", "", 0,9,0, Map::Choice, 0, &chLfo },
 { lDepth, "depth", "DEPTH", "Depth", "LFO", "%",-100,100,0, Map::Lin, 0, 0 },
 { lPhase, "phase", "PHASE", "Phase", "LFO", "deg",0,360,0, Map::Lin, 0, 0 },
 { lDelay, "delay", "DELAY", "Delay", "LFO", "ms",0,4000,0, Map::Pow, 0, 0 },
 { lFade,  "fade",  "FADE",  "Fade In","LFO", "ms",0,4000,0, Map::Pow, 0, 0 },
 { lSlew,  "slew",  "SLEW",  "Slew",  "LFO", "ms",0,1000,0, Map::Pow, 0, 0 },
 { lRetrig,"retrig","RETRIG","Retrigger","LFO", "", 0,8,0, Map::Choice, 0, &chRtg },
 { lDest,  "dest",  "DESTINATION","Destination","LFO", "", 0,(float) M0,0, Map::Dest, 0, 0 },
};
static const Row mxRows[] = {
 { mSrc, "src", "SOURCE", "Source", "MATRIX", "", 0,37,0, Map::Choice, 0, &chSrc },
 { mDst, "dst", "DEST",   "Destination", "MATRIX", "", 0,(float) M0,0, Map::Dest, 0, 0 },
 { mAmt, "amt", "AMT",    "Amount", "MATRIX", "%",-100,100,0, Map::Lin, 0, 0 },
};

static ParamDef make (const Row& r, const std::string& idPre, const std::string& namePre, bool kit)
{
    ParamDef d; d.id = idPre + r.key; d.label = r.label; d.name = namePre + r.name; d.group = r.group; d.unit = r.unit;
    d.lo = r.lo; d.hi = r.hi; d.def = r.def; d.map = r.map; d.choices = r.ch; d.exists = true; d.kit = kit;
    return d;
}

static std::vector<ParamDef> build()
{
    std::vector<ParamDef> t ((size_t) TOTAL);
    for (int v = 0; v < NV; ++v)
        for (auto& r : voiceRows)
            if (r.mask & engineOf (v))
                t[(size_t) vi (v, r.p)] = make (r, "v" + std::to_string (v + 1) + "_", std::string (voiceNames[v]) + " ", r.p != mxMute && r.p != mxSolo);
    for (auto& r : globalRows) t[(size_t) gi (r.p)] = make (r, "", "", r.mask == 1);

    auto simple = [&] (int g, std::string id, std::string label, std::string name, std::string grp, float lo, float hi, float def, Map m, const char* unit = "")
    { ParamDef d; d.id = id; d.label = label; d.name = name; d.group = grp; d.unit = unit; d.lo = lo; d.hi = hi; d.def = def; d.map = m; d.exists = true; d.kit = false; t[(size_t) gi (g)] = d; };
    const float notes[NT] = { 36, 41, 45, 38, 39, 42, 46 };
    const char* sc[] { "D1", "D2", "D3", "SN", "CL", "HH", "FX" };
    for (int i = 0; i < 7; ++i)
    {
        auto n = std::to_string (i + 1);
        simple (gScope1 + i, "scope" + n, sc[i], std::string ("Morph Scope ") + sc[i], "PERFORM", 0, 1, 1, Map::Bool);
        simple (gNote1 + i, "note" + n, "NOTE", std::string (trackNames[i]) + " MIDI Note", "MIDI", 0, 127, notes[i], Map::Int);
        simple (gTMute1 + i, "tmute" + n, "MUTE", std::string (trackNames[i]) + " Track Mute", "TRACKS", 0, 1, 0, Map::Bool);
    }
    for (int i = 0; i < 4; ++i)
        simple (gMacro1 + i, "macro" + std::to_string (i + 1), "MACRO " + std::to_string (i + 1), "Macro " + std::to_string (i + 1), "PERFORM", 0, 100, 0, Map::Lin, "%");
    for (int l = 0; l < NLFO; ++l) for (auto& r : lfoRows)
        t[(size_t) li (l, r.p)] = make (r, "lfo" + std::to_string (l + 1) + "_", "LFO " + std::to_string (l + 1) + " ", true);
    for (int m = 0; m < NMX; ++m) for (auto& r : mxRows)
        t[(size_t) mi (m, r.p)] = make (r, "mx" + std::to_string (m + 1) + "_", "Matrix " + std::to_string (m + 1) + " ", true);

    // pocetne vrijednosti glasova = "Init" kit (dupli klik vraca na njih)
    for (int v = 0; v < NV; ++v)
        parseRecipe (initRecipe (v), [&] (const std::string& k, float val)
        { for (auto& r : voiceRows) if (k == r.key && t[(size_t) vi (v, r.p)].exists) t[(size_t) vi (v, r.p)].def = val; });
    return t;
}

const std::vector<ParamDef>& defs() { static const auto t = build(); return t; }

int indexOfId (const std::string& id)
{
    static const auto m = [] { std::map<std::string, int> r; for (int i = 0; i < TOTAL; ++i) if (defs()[(size_t) i].exists) r[defs()[(size_t) i].id] = i; return r; }();
    auto it = m.find (id); return it == m.end() ? -1 : it->second;
}

std::string destName (int d)
{
    if (d <= 0 || d > TOTAL || ! defs()[(size_t) d - 1].exists) return "Off";
    auto& p = defs()[(size_t) d - 1];
    static const char* sh[] { "D1", "D2", "D3", "SN", "CL", "HH" };
    if (d - 1 < G0) { auto vn = std::string (voiceNames[(d - 1) / VP_N]) + " "; return std::string (sh[(d - 1) / VP_N]) + " " + p.name.substr (vn.size()); }
    return p.name;
}

static std::string textFixed (float x) { int h = (int) std::lround (x * 100); char b[32]; std::snprintf (b, 32, "%d.%02d", h / 100, h % 100); return b; }
std::string textFor (int i, float v)
{
    auto& d = defs()[(size_t) i]; char b[64];
    switch (d.map)
    {
        case Map::Choice: return (*d.choices)[(size_t) std::clamp ((int) std::lround (v), 0, (int) d.choices->size() - 1)];
        case Map::Bool:   return v > .5f ? "On" : "Off";
        case Map::Dest:   return destName ((int) std::lround (v));
        case Map::LocalDest:
        {
            int p = (int) std::lround (v); if (p <= 0) return "Off";
            auto s = destName (vi (i / VP_N, p - 1) + 1); return s == "Off" ? s : s.substr (3);
        }
        case Map::Int:
            if (d.group == "MIDI") { static const char* n[] { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" }; int k = (int) std::lround (v); std::snprintf (b, 64, "%s%d", n[k % 12], k / 12 - 1); return b; }
            std::snprintf (b, 64, "%d%s", (int) std::lround (v), d.unit.c_str()); return b;
        default: break;
    }
    if (d.id.find ("nzDecay") != std::string::npos && v > 4990) return "Off";
    if (d.unit == "Hz" && v >= 1000) { return textFixed (v / 1000) + " kHz"; }
    if (d.unit == "ms" && v >= 1000) { return textFixed (v / 1000) + " s"; }
    const bool fine = d.map == Map::Exp || d.map == Map::Pow; if (std::abs (v) < .005f) v = 0;
    std::snprintf (b, 64, std::abs (v) >= 100 || v == 0 ? "%.0f %s" : std::abs (v) >= 10 || ! fine ? "%.1f %s" : "%.2f %s", v, d.unit.c_str());
    std::string s = b; for (auto& ch : s) if (ch == ',') ch = '.';
    while (! s.empty() && s.back() == ' ') s.pop_back(); return s;
}
}
