// Audio motor: spaja sekvencer, MIDI, modulaciju, glasove i FX. Nema JUCE zavisnosti.
#pragma once
#include "Sequencer.h"
#include "dsp/Voices.h"
#include "dsp/MasterFx.h"

namespace lxr
{
struct MidiMsg { int time; uint8_t st, d1, d2; };
struct Transport { bool hostValid = false, hostPlaying = false; double hostBpm = 0, hostPpq = 0; };

struct Engine
{
    Engine();
    void prepare (double sampleRate, int maxBlock);
    // main[2], direct[NV][2] (nullptr = izlaz iskljucen -> ide u main)
    void process (const float* norm, const Transport&, const MidiMsg*, int numMidi, float* const* main, float* const (*direct)[2], int n);

    Sequencer seq;

    // --- GUI -> audio
    std::array<A<float>, TOTAL> kitB;                 // cilj morfa (normalizovano)
    A<int> trig[NT];                                  // jednokratni okidac (velocity)
    A<int> held[NT];                                  // drzan pad (roll)
    A<int> recArm { 0 }, stopReq { 0 };
    A<int> touch { -1 }; A<float> touchVal { 0 };     // parametar koji se trenutno okrece (snimanje pokreta)
    // --- audio -> GUI
    std::array<A<float>, TOTAL> eff;                  // efektivne (modulisane) vrijednosti
    A<float> meter[NV], outL { 0 }, outR { 0 }, bpmNow { 120 }, lfoOut[NLFO], cpu { 0 };
    A<int> playing { 0 }, midiAct { 0 }, songEnded { 0 };
    static constexpr int SCOPE = 1024; A<float> scope[SCOPE]; A<int> scopeW { 0 };

  private:
    void tick (int n, float* L, float* R, float* const (*direct)[2], int off);
    void fire (const Event&);
    void record (int track, float vel, int note, double posNow, bool audible);
    void applyLocks (float* e) const;

    double fs = 48000, sampleClock = 0, expectPpq = -1; bool wasHost = false, wasPlay = false;
    DrumVoice d1, d2, d3; SnareVoice sn; MetalVoice cl; HatVoice hh; VoiceBase* v[NV];
    MasterFx fx; Lfo lfo[NLFO]; EventQueue q; Rng rng;
    std::vector<float> fxL, fxR, tmpL, tmpR;
    std::array<float, TOTAL> target {}, base {}, now {}, last {}, val {};
    bool first = true; double bpm = 120, posNow = 0, posInc = 0;
    Event lockEv[NT];                                 // aktivni parameter-lockovi po traci
    float src[38] {}, wheel = 0, bend = 0, touchAT = 0;
    int heldNote[NV]; double rollNext[NT]; bool rollOn[NT] {};
    RateReducer msr[2]; float mg = 0, limG = 1, wLp = 0; float drvN = 0;
    // MIDI clock
    int clkCount = 0; double clkLast = 0, clkInt = 0; bool clkRun = false, clkStart = false;
};
}
