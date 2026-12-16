// ULTRASYMPL - a wave-morphing polysynth for the MPC / Force, by onceanquagh.
//
// SPDX-License-Identifier: MIT
//
// A C++ port of the ULTRASYMPL HTML prototype (same engine, same parameters, same presets).
//
// Signal flow, per voice (8 voices):
//   OSC1 (wave-morph table + mutant) ----\
//   OSC2 (wave-morph table + mutant) -----+-> mix (+ OSC3, noise, ring 1x2) -> drive
//   OSC3 (fixed wave) / noise / ring ----/       -> FILTER 1 (LP12/LP24/HP/BP)
//                                                -> FILTER 2 (series, or parallel with F1)
//                                                -> amp envelope * velocity
//   voices summed -> soft clip -> delay -> reverb -> stereo out
//
// Modulation: 2 LFOs, 2 envelopes (env 1 = amp, env 2 = free), 8-slot matrix
//   (source, destination, amount) evaluated at control rate (every 16 samples).
//
// Mutants (per oscillator): FM (internal sine modulator), hard Sync, PWM (phase-difference pulse),
//   WavStack (three detuned copies).
//
// Realtime: nothing allocates in process(). The wavetables (8 frames x 5 band-limit levels) are built once
// in the constructor with a phasor recurrence (no per-sample sin), the delay/reverb buffers in prepare().
//
// Licence: MIT. Wave-morph idea inspired by wavetable synths in general; no third-party code.

#include "mpc_plugin.h"
#include "dsp/math.h"
#include "dsp/voice.h"
#include "dsp/midi_cc.h"
#include "dsp/delay_line.h"

#include <cmath>
#include <cstdint>
#include <vector>

using namespace mpc::dsp;

namespace {

constexpr int   kN = 2048;             // samples per table frame
constexpr int   kFrames = 8;           // frames per wavetable (the "wave morph" axis)
constexpr int   kLevels = 5;           // band-limit levels (fewer harmonics for higher notes)
constexpr int   kHarm[kLevels] = {400, 100, 25, 6, 2};
constexpr int   kVoices = 8;
constexpr int   kCtrl = 16;            // samples between control updates

// ---- the 8 frames: harmonic recipes (same as the HTML prototype) ----------------------------------------
double ampOf(int f, int h)
{
    switch (f)
    {
        case 0: return h == 1 ? 1.0 : 0.0;                                   // sine
        case 1: return (h & 1) ? 1.0 / ((double)h * h) : 0.0;                // triangle
        case 2: return 1.0 / h;                                              // saw
        case 3: return (h & 1) ? 1.0 / h : 0.0;                              // square
        case 4: return std::sin(M_PI * h * 0.125) / h;                       // pulse 12.5 %
        case 5: { double d = (h - 7) / 2.0; return (1.0 / h) * (1.0 + 4.0 * std::exp(-d * d)); }   // formant
        case 6: return (h % 3 == 0) ? 1.0 / std::sqrt((double)h) : 0.15 / h; // comb
        default: { double r = std::fmod(std::fabs(std::sin(h * 12.9898 + 3.1) * 43758.5453), 1.0);
                   return r / std::pow((double)h, 0.7); }                    // digital
    }
}
double phaseOf(int f, int h)
{
    if (f == 1) return (((h - 1) / 2) % 2 == 1) ? M_PI : 0.0;
    if (f == 4) return M_PI / 2.0;
    return 0.0;
}

struct Wavetables
{
    std::vector<float> data;   // [frame][level][kN + 1] (one guard sample for interpolation)
    Wavetables() { build(); }
    float* at(int f, int l) { return &data[(size_t)((f * kLevels + l) * (kN + 1))]; }
    const float* at(int f, int l) const { return &data[(size_t)((f * kLevels + l) * (kN + 1))]; }

    void build()
    {
        data.assign((size_t)(kFrames * kLevels * (kN + 1)), 0.0f);
        for (int f = 0; f < kFrames; ++f)
        {
            double scale = 1.0;
            for (int l = 0; l < kLevels; ++l)
            {
                float* a = at(f, l);
                for (int h = 1; h <= kHarm[l]; ++h)
                {
                    const double A = ampOf(f, h);
                    if (A == 0.0) continue;
                    const double p = phaseOf(f, h), w = 2.0 * M_PI * h / kN, c = 2.0 * std::cos(w);
                    double prev = std::sin(p - w), cur = std::sin(p);       // sine by recurrence
                    for (int i = 0; i < kN; ++i)
                    {
                        a[i] += (float)(A * cur);
                        const double next = c * cur - prev; prev = cur; cur = next;
                    }
                }
                if (l == 0)
                {
                    float pk = 0.0f;
                    for (int i = 0; i < kN; ++i) pk = std::fmax(pk, std::fabs(a[i]));
                    scale = pk > 0.0f ? 1.0 / pk : 1.0;
                }
                for (int i = 0; i < kN; ++i) a[i] = (float)(a[i] * scale);
                a[kN] = a[0];
            }
        }
    }
};

inline int levelFor(float hz, float sr)
{
    const float nh = 0.45f * sr / std::fmax(hz, 1.0f);
    return nh >= 400.f ? 0 : nh >= 100.f ? 1 : nh >= 25.f ? 2 : nh >= 6.f ? 3 : 4;
}

// SVF (trapezoidal), same as the prototype. mode 0 = LP, 1 = HP, 2 = BP.
struct SvfState { float ic1 = 0.f, ic2 = 0.f; };
inline float svfRun(SvfState& s, float x, float g, float k, int mode)
{
    const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
    const float v3 = x - s.ic2, v1 = a1 * s.ic1 + a2 * v3, v2 = s.ic2 + a2 * s.ic1 + a3 * v3;
    s.ic1 = 2.0f * v1 - s.ic1; s.ic2 = 2.0f * v2 - s.ic2;
    return mode == 0 ? v2 : (mode == 1 ? x - k * v1 - v2 : v1);
}

struct Env { int st = 0; float v = 0.f; };   // 0 idle, 1 attack, 2 decay, 3 sustain, 4 release
inline float envStep(Env& e, float att, float dc, float S, float rc)
{
    switch (e.st)
    {
        case 1: e.v += att; if (e.v >= 1.f) { e.v = 1.f; e.st = 2; } break;
        case 2: e.v += (S - e.v) * dc; if (std::fabs(e.v - S) < 1e-4f) { e.v = S; e.st = 3; } break;
        case 3: e.v = S; break;
        case 4: e.v -= e.v * rc; if (e.v < 1e-4f) { e.v = 0.f; e.st = 0; } break;
        default: break;
    }
    return e.v;
}

static const int kMxS = 6, kMxD = 11;   // matrix cell (s,d) = param kMxBase + s*kMxD + d  (s: LFO1,LFO2,Env2,Vel,Wheel,Key)
enum SrcIdx { kSrcNone, kSrcLfo1, kSrcLfo2, kSrcEnv2, kSrcVel, kSrcWheel, kSrcKey };
enum DstIdx { kDstNone, kDstO1Pos, kDstO2Pos, kDstO1Pitch, kDstO2Pitch, kDstMut1, kDstMut2,
              kDstF1Cut, kDstF1Res, kDstF2Cut, kDstAmp, kDstDrive, kDstCount };

} // namespace

class ULTRASYMPL : public mpc::Plugin
{
public:
    // Parameter order is permanent once users have projects: append only.
    enum Params
    {
        kVolume = 0,                                                      // parameter 0: harmless master volume
        kO1Wave, kO1Semi, kO1Fine, kO1Level, kO1Mut, kO1MutAmt, kO1MutRatio,
        kO2Wave, kO2Semi, kO2Fine, kO2Level, kO2Mut, kO2MutAmt, kO2MutRatio,
        kO3Wave, kO3Semi, kO3Level, kNoise, kRing,
        kF1Type, kF1Cut, kF1Res, kF1Drive, kF1Env, kF1Key,
        kF2Type, kF2Cut, kF2Res, kRoute, kBalance,
        kAmpA, kAmpD, kAmpS, kAmpR, kModA, kModD, kModS, kModR,
        kL1Shape, kL1Rate, kL2Shape, kL2Rate,
        kDlyTime, kDlyFb, kDlyMix, kRevSize, kRevMix,
        kBend,
        kMxBase,                                                          // full matrix: 6 sources x 11 destinations, one amount per cell
        kNumParams = kMxBase + 66
    };

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "ULTRASYMPL";
        i.vendor = "onceanquagh";
        i.uniqueId = MPC_FOURCC('O', 'E', '8', '6');   // must match "uid" in plugin.json
        i.version = 1000;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        i.tailSamples = 0;
        return i;
    }

    ULTRASYMPL() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        const std::vector<std::string> waves = {"Sine", "Triangle", "Saw", "Square", "Pulse 12%", "Formant", "Comb", "Digital"};
        const std::vector<std::string> mut = {"Off", "FM", "Sync", "PWM", "WavStack"};
        const std::vector<std::string> shapes = {"Sine", "Tri", "Saw", "Square", "S&H"};
        const std::vector<std::string> src = {"-", "LFO 1", "LFO 2", "Env 2", "Velocity", "Mod Wheel", "Key"};
        const std::vector<std::string> dst = {"-", "O1 Wave", "O2 Wave", "O1 Pitch", "O2 Pitch", "Mutant 1", "Mutant 2",
                                              "F1 Cutoff", "F1 Reso", "F2 Cutoff", "Amp", "Drive"};
        addParam(floatParam("vol", "Volume", 0.0f, 100.0f, 80.0f, "%", 0));
        // OSC 1
        addParam(floatParam("o1pos", "O1 Wave", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(intParam  ("o1semi", "O1 Semi", -24, 24, 0, "st"));
        addParam(floatParam("o1fine", "O1 Fine", -50.0f, 50.0f, 0.0f, "ct", 0));
        addParam(floatParam("o1lvl", "O1 Level", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(choiceParam("o1mut", "O1 Mutant", mut, 0));
        addParam(floatParam("o1mamt", "O1 Mut Amt", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(floatParam("o1mrat", "O1 Mut Ratio", 0.5f, 8.0f, 2.0f, "x", 2));
        // OSC 2
        addParam(floatParam("o2pos", "O2 Wave", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(intParam  ("o2semi", "O2 Semi", -24, 24, 0, "st"));
        addParam(floatParam("o2fine", "O2 Fine", -50.0f, 50.0f, 0.0f, "ct", 0));
        addParam(floatParam("o2lvl", "O2 Level", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(choiceParam("o2mut", "O2 Mutant", mut, 0));
        addParam(floatParam("o2mamt", "O2 Mut Amt", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(floatParam("o2mrat", "O2 Mut Ratio", 0.5f, 8.0f, 2.0f, "x", 2));
        // OSC 3 / mix
        addParam(choiceParam("o3wave", "O3 Wave", waves, 2));
        addParam(intParam  ("o3semi", "O3 Semi", -24, 24, -12, "st"));
        addParam(floatParam("o3lvl", "O3 Level", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam("noise", "Noise", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(floatParam("ring", "Ring 1x2", 0.0f, 100.0f, 0.0f, "%", 0));
        // Filters
        addParam(choiceParam("f1type", "F1 Type", {"LP 12", "LP 24", "HP 12", "BP"}, 1));
        addParam(logParam  ("f1cut", "F1 Cutoff", 20.0f, 18000.0f, 2500.0f, "Hz", 0));
        addParam(floatParam("f1res", "F1 Reso", 0.0f, 100.0f, 20.0f, "%", 0));
        addParam(floatParam("f1drv", "F1 Drive", 0.0f, 100.0f, 10.0f, "%", 0));
        addParam(floatParam("f1env", "F1 Env", -5.0f, 5.0f, 0.0f, "oct", 1));
        addParam(floatParam("f1key", "F1 Key", 0.0f, 100.0f, 40.0f, "%", 0));
        addParam(choiceParam("f2type", "F2 Type", {"LP 12", "HP 12", "BP"}, 0));
        addParam(logParam  ("f2cut", "F2 Cutoff", 20.0f, 18000.0f, 8000.0f, "Hz", 0));
        addParam(floatParam("f2res", "F2 Reso", 0.0f, 100.0f, 0.0f, "%", 0));
        addParam(choiceParam("route", "Routing", {"Serial", "Parallel"}, 0));
        addParam(floatParam("bal", "Balance", 0.0f, 100.0f, 50.0f, "%", 0));
        // Envelopes (times in ms)
        addParam(logParam("ampa", "Amp A", 1.0f, 5000.0f, 10.0f, "ms", 0));
        addParam(logParam("ampd", "Amp D", 5.0f, 5000.0f, 400.0f, "ms", 0));
        addParam(floatParam("amps", "Amp S", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(logParam("ampr", "Amp R", 5.0f, 8000.0f, 300.0f, "ms", 0));
        addParam(logParam("moda", "Mod A", 1.0f, 5000.0f, 10.0f, "ms", 0));
        addParam(logParam("modd", "Mod D", 5.0f, 5000.0f, 500.0f, "ms", 0));
        addParam(floatParam("mods", "Mod S", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(logParam("modr", "Mod R", 5.0f, 8000.0f, 300.0f, "ms", 0));
        // LFOs
        addParam(choiceParam("l1shape", "LFO1 Shape", shapes, 0));
        addParam(logParam  ("l1rate", "LFO1 Rate", 0.02f, 30.0f, 0.5f, "Hz", 2));
        addParam(choiceParam("l2shape", "LFO2 Shape", shapes, 1));
        addParam(logParam  ("l2rate", "LFO2 Rate", 0.02f, 30.0f, 4.0f, "Hz", 2));
        // FX
        addParam(floatParam("dtime", "Dly Time", 20.0f, 1200.0f, 280.0f, "ms", 0));
        addParam(floatParam("dfb", "Dly FB", 0.0f, 90.0f, 35.0f, "%", 0));
        addParam(floatParam("dmix", "Dly Mix", 0.0f, 100.0f, 15.0f, "%", 0));
        addParam(floatParam("rsize", "Rev Size", 0.3f, 6.0f, 2.0f, "s", 1));
        addParam(floatParam("rmix", "Rev Mix", 0.0f, 100.0f, 20.0f, "%", 0));
        addParam(intParam  ("bend", "Bend", 0, 24, 2, "st"));
        // Modulation matrix: one bipolar amount per (source, destination) cell
        {
            static const char* sn[kMxS] = {"LFO1", "LFO2", "Env2", "Vel", "Whl", "Key"};
            static const char* dn[kMxD] = {"O1Wav", "O2Wav", "O1Pit", "O2Pit", "Mut1", "Mut2", "Cut", "Res", "F2Cut", "Amp", "Drive"};
            for (int a = 0; a < kMxS; ++a)
                for (int b = 0; b < kMxD; ++b)
                {
                    char id[16], nm[24];
                    std::snprintf(id, sizeof id, "x%d_%d", a + 1, b + 1); std::snprintf(nm, sizeof nm, "%s>%s", sn[a], dn[b]);
                    addParam(floatParam(id, nm, -100.0f, 100.0f, 0.0f, "%", 0));
                }
        }
        if (numParams() != kNumParams) mpc::log("ULTRASYMPL: parameter count mismatch (%d vs %d)", numParams(), (int)kNumParams);
        buildPrograms();
    }

    void prepare(double sampleRate, int /*maxBlockSize*/) override
    {
        sr_ = (float)sampleRate;
        delay_.prepare((int)(sr_ * 1.3f) + 4);
        // Reverb: 4 combs + 2 allpasses per side, lengths scaled from 44.1 kHz.
        static const int combLen[2][4] = {{1557, 1617, 1491, 1422}, {1580, 1640, 1514, 1445}};
        static const int apLen[2][2]   = {{225, 556}, {248, 579}};
        for (int c = 0; c < 2; ++c)
        {
            for (int k = 0; k < 4; ++k)
            {
                comb_[c][k].len = std::max(8, (int)((float)combLen[c][k] * sr_ / 44100.0f));
                comb_[c][k].buf.assign((size_t)comb_[c][k].len, 0.0f);
            }
            for (int k = 0; k < 2; ++k)
            {
                ap_[c][k].len = std::max(8, (int)((float)apLen[c][k] * sr_ / 44100.0f));
                ap_[c][k].buf.assign((size_t)ap_[c][k].len, 0.0f);
            }
        }
        controllers_.prepare(sampleRate, 10.0f);
        reset();
    }

    void reset() override
    {
        for (auto& v : voices_) { v = Voice(); }
        alloc_.reset(); delay_.reset(); controllers_.reset();
        for (auto& c : comb_) for (auto& k : c) { std::fill(k.buf.begin(), k.buf.end(), 0.0f); k.idx = 0; k.lp = 0.0f; }
        for (auto& c : ap_) for (auto& k : c) { std::fill(k.buf.begin(), k.buf.end(), 0.0f); k.idx = 0; }
        l1_ = l2_ = 0.0f; sh1_ = sh2_ = 0.0f; dlyLp_ = 0.0f; dlySmp_ = 0.0f; delayInit_ = false;
    }

    void process(mpc::ProcessContext& ctx) override
    {
        updateBlock();
        float* L = ctx.outputs[0];
        float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : nullptr;
        for (int i = 0; i < ctx.numFrames; ++i) L[i] = 0.0f;

        int pos = 0;
        for (int e = 0; e < ctx.numMidiEvents; ++e)
        {
            const mpc::MidiEvent& ev = ctx.midi[e];
            if (ev.sampleOffset > pos) { render(L, pos, ev.sampleOffset); pos = ev.sampleOffset; }
            handleMidi(ev);
        }
        render(L, pos, ctx.numFrames);
        fxPass(L, R, ctx.numFrames);
    }

private:
    // ---------------------------------------------------------------- voices
    struct Voice
    {
        bool on = false; int note = 0; float vel = 0.8f;
        Env e1, e2;
        float ph[3] = {0, 0, 0}, mph[2] = {0, 0}, sy[2] = {0, 0}, sa[2] = {0.25f, 0.25f}, sb[2] = {0.5f, 0.5f};
        SvfState f1a, f1b, f2;
        // control-rate cache
        float inc[3] = {0, 0, 0}, pos[3] = {0, 0, 0}, mamt[2] = {0, 0};
        float g1 = 0.f, k1 = 2.f, g2 = 0.f, k2 = 2.f, drive = 0.f, ampMod = 1.f;
        int lv[3] = {0, 0, 0};
    };

    struct Settings
    {
        float vol, o1pos, o1semi, o1fine, o1lvl, o1mamt, o1mrat, o2pos, o2semi, o2fine, o2lvl, o2mamt, o2mrat;
        int o1mut, o2mut, o3wave;
        float o3semi, o3lvl, noise, ring, f1cut, f1res, f1drv, f1env, f1key, f2cut, f2res, bal;
        int f1type, f2type, route, l1shape, l2shape;
        float att1, dc1, rc1, s1, att2, dc2, rc2, s2;
        float l1inc, l2inc, dtime, dfb, dmix, rsize, rmix;
        int nmx = 0; unsigned char msrc[kMxS * kMxD], mdst[kMxS * kMxD]; float mamt[kMxS * kMxD];
    } s_{};

    void updateBlock()
    {
        auto P = [this](int i) { return get(i); };
        s_.vol = P(kVolume) * 0.01f;
        s_.o1pos = P(kO1Wave) * 0.01f; s_.o1semi = P(kO1Semi); s_.o1fine = P(kO1Fine) * 0.01f; s_.o1lvl = P(kO1Level) * 0.01f;
        s_.o1mut = getInt(kO1Mut); s_.o1mamt = P(kO1MutAmt) * 0.01f; s_.o1mrat = P(kO1MutRatio);
        s_.o2pos = P(kO2Wave) * 0.01f; s_.o2semi = P(kO2Semi); s_.o2fine = P(kO2Fine) * 0.01f; s_.o2lvl = P(kO2Level) * 0.01f;
        s_.o2mut = getInt(kO2Mut); s_.o2mamt = P(kO2MutAmt) * 0.01f; s_.o2mrat = P(kO2MutRatio);
        s_.o3wave = getInt(kO3Wave); s_.o3semi = P(kO3Semi); s_.o3lvl = P(kO3Level) * 0.01f;
        s_.noise = P(kNoise) * 0.01f; s_.ring = P(kRing) * 0.01f;
        s_.f1type = getInt(kF1Type); s_.f1cut = P(kF1Cut); s_.f1res = P(kF1Res) * 0.01f; s_.f1drv = P(kF1Drive) * 0.01f;
        s_.f1env = P(kF1Env); s_.f1key = P(kF1Key) * 0.01f;
        s_.f2type = getInt(kF2Type); s_.f2cut = P(kF2Cut); s_.f2res = P(kF2Res) * 0.01f;
        s_.route = getInt(kRoute); s_.bal = P(kBalance) * 0.01f;
        auto coef = [this](float ms) { return 1.0f - std::exp(-4.6f / (std::fmax(ms, 5.0f) * 0.001f * sr_)); };
        s_.att1 = 1.0f / (std::fmax(P(kAmpA), 1.0f) * 0.001f * sr_); s_.dc1 = coef(P(kAmpD)); s_.s1 = P(kAmpS) * 0.01f; s_.rc1 = coef(P(kAmpR));
        s_.att2 = 1.0f / (std::fmax(P(kModA), 1.0f) * 0.001f * sr_); s_.dc2 = coef(P(kModD)); s_.s2 = P(kModS) * 0.01f; s_.rc2 = coef(P(kModR));
        s_.l1shape = getInt(kL1Shape); s_.l2shape = getInt(kL2Shape);
        s_.l1inc = P(kL1Rate) / sr_; s_.l2inc = P(kL2Rate) / sr_;
        s_.dtime = P(kDlyTime); s_.dfb = P(kDlyFb) * 0.01f; s_.dmix = P(kDlyMix) * 0.01f;
        s_.rsize = P(kRevSize); s_.rmix = P(kRevMix) * 0.01f;
        s_.nmx = 0;
        for (int a = 0; a < kMxS; ++a)
            for (int b = 0; b < kMxD; ++b)
            {
                const float amt = P(kMxBase + a * kMxD + b) * 0.01f;
                if (amt == 0.0f) continue;
                s_.msrc[s_.nmx] = (unsigned char)(a + 1); s_.mdst[s_.nmx] = (unsigned char)(b + 1); s_.mamt[s_.nmx] = amt; ++s_.nmx;
            }
        alloc_.setBendRange((float)getInt(kBend));
    }

    void handleMidi(const mpc::MidiEvent& ev)
    {
        if (ev.isNoteOn())
        {
            const int vi = alloc_.noteOn(ev.note(), ev.velocity());
            if (vi < 0) return;
            Voice& v = voices_[vi];
            v = Voice();
            v.on = true; v.note = ev.note(); v.vel = (float)ev.velocity() / 127.0f;
            v.e1.st = 1; v.e2.st = 1;
        }
        else if (ev.isNoteOff())
        {
            const int vi = alloc_.noteOff(ev.note());
            if (vi >= 0) release(vi);
        }
        else if (ev.isAllNotesOff()) alloc_.allNotesOff([this](int vi) { release(vi); });
        else if (ev.isController() && ev.controller() == mpc::dsp::cc::Sustain)
        {
            controllers_.handle(ev);
            alloc_.setSustain(ev.controllerValue() >= 64, [this](int vi) { release(vi); });
        }
        else if (ev.isPitchBend()) alloc_.setPitchBend(ev.pitchBend());
        else controllers_.handle(ev);
    }
    void release(int vi) { Voice& v = voices_[vi]; if (v.e1.st != 0) { v.e1.st = 4; v.e2.st = 4; } }

    // ---------------------------------------------------------------- oscillators
    inline float rd(float ph, float pos, int lv) const
    {
        const float fp = pos * (float)(kFrames - 1);
        int i0 = (int)fp; if (i0 > kFrames - 2) i0 = kFrames - 2;
        const float fr = fp - (float)i0;
        const float x = ph * (float)kN; const int k = (int)x; const float f = x - (float)k;
        const float* t0 = tables_.at(i0, lv); const float* t1 = tables_.at(i0 + 1, lv);
        const float a = t0[k] + (t0[k + 1] - t0[k]) * f, b = t1[k] + (t1[k + 1] - t1[k]) * f;
        return a + (b - a) * fr;
    }
    inline float osc(Voice& v, int i, float inc, int lv, float pos, int mt, float ma, float mr)
    {
        float ph = v.ph[i], y;
        switch (mt)
        {
            case 1: {   // FM: internal sine modulator
                v.mph[i] += inc * mr; v.mph[i] -= std::floor(v.mph[i]);
                float pe = ph + fastSin01(v.mph[i]) * ma * ma * 1.5f; pe -= std::floor(pe);
                y = rd(pe, pos, lv); break; }
            case 2: {   // hard sync: slave runs faster, reset by the master
                y = rd(v.sy[i], pos, lv);
                v.sy[i] += inc * (1.0f + ma * 7.0f); v.sy[i] -= std::floor(v.sy[i]); break; }
            case 3: {   // PWM: difference of two phase-shifted reads
                float p2 = ph + 0.5f + ma * 0.45f; p2 -= std::floor(p2);
                y = (rd(ph, pos, lv) - rd(p2, pos, lv)) * 0.7f; break; }
            case 4: {   // WavStack: three detuned copies
                const float dt = ma * 0.02f;
                y = (rd(ph, pos, lv) + rd(v.sa[i], pos, lv) + rd(v.sb[i], pos, lv)) * 0.5f;
                v.sa[i] += inc * (1.0f + dt); v.sa[i] -= std::floor(v.sa[i]);
                v.sb[i] += inc * (1.0f - dt); v.sb[i] -= std::floor(v.sb[i]); break; }
            default: y = rd(ph, pos, lv);
        }
        ph += inc; if (ph >= 1.0f) { ph -= 1.0f; if (mt == 2) v.sy[i] = 0.0f; }
        v.ph[i] = ph;
        return y;
    }

    // Control-rate update of one voice: matrix, pitches, positions, filter coefficients.
    void control(Voice& v, float a1, float a2)
    {
        float m[kDstCount] = {0};
        for (int s = 0; s < s_.nmx; ++s)
        {
            float val = 0.0f;
            switch (s_.msrc[s])
            {
                case kSrcLfo1: val = a1; break; case kSrcLfo2: val = a2; break; case kSrcEnv2: val = v.e2.v; break;
                case kSrcVel: val = v.vel; break; case kSrcWheel: val = controllers_.modWheel(); break;
                case kSrcKey: val = ((float)v.note - 60.0f) / 36.0f; break;
            }
            m[s_.mdst[s]] += s_.mamt[s] * val;
        }
        const float hz = alloc_.noteToHz((float)v.note);   // includes pitch bend
        const float f1 = hz * std::exp2((s_.o1semi + s_.o1fine + m[kDstO1Pitch] * 12.0f) * (1.0f / 12.0f));
        const float f2 = hz * std::exp2((s_.o2semi + s_.o2fine + m[kDstO2Pitch] * 12.0f) * (1.0f / 12.0f));
        const float f3 = hz * std::exp2(s_.o3semi * (1.0f / 12.0f));
        v.inc[0] = f1 / sr_; v.inc[1] = f2 / sr_; v.inc[2] = f3 / sr_;
        v.lv[0] = levelFor(f1 * (s_.o1mut == 2 ? 1.0f + s_.o1mamt * 7.0f : 1.0f), sr_);
        v.lv[1] = levelFor(f2 * (s_.o2mut == 2 ? 1.0f + s_.o2mamt * 7.0f : 1.0f), sr_);
        v.lv[2] = levelFor(f3, sr_);
        v.pos[0] = mpc::clamp(s_.o1pos + m[kDstO1Pos], 0.0f, 1.0f);
        v.pos[1] = mpc::clamp(s_.o2pos + m[kDstO2Pos], 0.0f, 1.0f);
        v.pos[2] = (float)s_.o3wave / 7.0f;
        v.mamt[0] = mpc::clamp(s_.o1mamt + m[kDstMut1], 0.0f, 1.0f);
        v.mamt[1] = mpc::clamp(s_.o2mamt + m[kDstMut2], 0.0f, 1.0f);
        const float nyq = std::fmin(18000.0f, 0.45f * sr_);
        const float oct1 = m[kDstF1Cut] * 5.0f + s_.f1env * v.e2.v + s_.f1key * ((float)v.note - 60.0f) / 12.0f;
        const float fc1 = mpc::clamp(s_.f1cut * std::exp2(oct1), 20.0f, nyq);
        const float fc2 = mpc::clamp(s_.f2cut * std::exp2(m[kDstF2Cut] * 5.0f), 20.0f, nyq);
        v.g1 = std::tan((float)M_PI * fc1 / sr_); v.k1 = 2.0f * (1.0f - 0.98f * mpc::clamp(s_.f1res + m[kDstF1Res], 0.0f, 1.0f));
        v.g2 = std::tan((float)M_PI * fc2 / sr_); v.k2 = 2.0f * (1.0f - 0.98f * mpc::clamp(s_.f2res, 0.0f, 1.0f));
        v.drive = mpc::clamp(s_.f1drv + m[kDstDrive], 0.0f, 1.0f);
        v.ampMod = mpc::clamp(1.0f + m[kDstAmp], 0.0f, 2.0f);
    }

    static float lfoShape(float p, int shape, float held)
    {
        switch (shape)
        {
            case 0: return fastSin01(p);
            case 1: return 4.0f * std::fabs(p - 0.5f) - 1.0f;
            case 2: return 2.0f * p - 1.0f;
            case 3: return p < 0.5f ? 1.0f : -1.0f;
            default: return held;
        }
    }
    float rnd() { rng_ ^= rng_ << 13; rng_ ^= rng_ >> 17; rng_ ^= rng_ << 5; return (float)(rng_ & 0xFFFFFF) / 8388608.0f - 1.0f; }

    void render(float* out, int from, int to)
    {
        while (from < to)
        {
            const int n = (to - from) < kCtrl ? (to - from) : kCtrl;
            l1_ += s_.l1inc * (float)n; if (l1_ >= 1.0f) { l1_ -= std::floor(l1_); sh1_ = rnd(); }
            l2_ += s_.l2inc * (float)n; if (l2_ >= 1.0f) { l2_ -= std::floor(l2_); sh2_ = rnd(); }
            const float a1 = lfoShape(l1_, s_.l1shape, sh1_), a2 = lfoShape(l2_, s_.l2shape, sh2_);
            for (int i = 0; i < n; ++i) controllers_.tick();
            for (int vi = 0; vi < kVoices; ++vi)
            {
                Voice& v = voices_[vi];
                if (!v.on) continue;
                control(v, a1, a2);
                renderVoice(v, out + from, n);
                if (v.e1.st == 0) { v.on = false; alloc_.voiceFinished(vi); }
            }
            for (int i = 0; i < n; ++i)
                out[from + i] = fastTanh(out[from + i] * s_.vol * 0.25f);
            from += n;
        }
    }

    void renderVoice(Voice& v, float* out, int n)
    {
        const float dg = 1.0f + v.drive * 6.0f, dn = 1.0f / fastTanh(dg) * 1.2f;
        for (int i = 0; i < n; ++i)
        {
            const float en1 = envStep(v.e1, s_.att1, s_.dc1, s_.s1, s_.rc1);
            envStep(v.e2, s_.att2, s_.dc2, s_.s2, s_.rc2);
            const float s1 = osc(v, 0, v.inc[0], v.lv[0], v.pos[0], s_.o1mut, v.mamt[0], s_.o1mrat);
            const float s2 = osc(v, 1, v.inc[1], v.lv[1], v.pos[1], s_.o2mut, v.mamt[1], s_.o2mrat);
            float x = s1 * s_.o1lvl + s2 * s_.o2lvl + s1 * s2 * s_.ring * 2.0f;
            if (s_.o3lvl > 0.0f)
            {
                v.ph[2] += v.inc[2]; if (v.ph[2] >= 1.0f) v.ph[2] -= 1.0f;
                x += rd(v.ph[2], v.pos[2], v.lv[2]) * s_.o3lvl;
            }
            if (s_.noise > 0.0f) x += rnd() * s_.noise;
            x = fastTanh(x * dg) * dn;
            float y1;
            if (s_.f1type == 0) y1 = svfRun(v.f1a, x, v.g1, v.k1, 0);
            else if (s_.f1type == 1) y1 = svfRun(v.f1b, svfRun(v.f1a, x, v.g1, v.k1, 0), v.g1, v.k1, 0);
            else y1 = svfRun(v.f1a, x, v.g1, v.k1, s_.f1type == 2 ? 1 : 2);
            float y;
            if (s_.route == 0) y = svfRun(v.f2, y1, v.g2, v.k2, s_.f2type);
            else y = y1 * (1.0f - s_.bal) + svfRun(v.f2, x, v.g2, v.k2, s_.f2type) * s_.bal;
            out[i] += y * en1 * (0.5f + 0.5f * v.vel) * v.ampMod;
        }
    }

    // ---------------------------------------------------------------- effects (delay then reverb)
    struct Comb { std::vector<float> buf; int len = 0, idx = 0; float lp = 0.0f; };
    struct Allpass { std::vector<float> buf; int len = 0, idx = 0; };

    void fxPass(float* L, float* R, int n)
    {
        const float target = mpc::clamp(s_.dtime * 0.001f * sr_, 8.0f, sr_ * 1.25f);
        if (!delayInit_) { dlySmp_ = target; delayInit_ = true; }
        const float rt = std::fmax(s_.rsize, 0.2f);
        float g[2][4];
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 4; ++k)
            g[c][k] = std::pow(10.0f, -3.0f * (float)comb_[c][k].len / (rt * sr_));
        const bool useRev = s_.rmix > 0.001f, useDly = s_.dmix > 0.001f || s_.dfb > 0.001f;
        for (int i = 0; i < n; ++i)
        {
            const float dry = L[i];
            float wetD = 0.0f;
            if (useDly)
            {
                dlySmp_ += (target - dlySmp_) * 0.002f;
                wetD = delay_.readLinear(dlySmp_);
                dlyLp_ += 0.45f * (wetD - dlyLp_);
                delay_.write(dry + dlyLp_ * s_.dfb);
            }
            float rl = 0.0f, rr = 0.0f;
            if (useRev)
            {
                const float in = dry * 0.12f;
                for (int c = 0; c < 2; ++c)
                {
                    float sum = 0.0f;
                    for (int k = 0; k < 4; ++k)
                    {
                        Comb& cb = comb_[c][k];
                        const float y = cb.buf[(size_t)cb.idx];
                        cb.lp += 0.7f * (y - cb.lp);
                        cb.buf[(size_t)cb.idx] = in + cb.lp * g[c][k];
                        if (++cb.idx >= cb.len) cb.idx = 0;
                        sum += y;
                    }
                    for (int k = 0; k < 2; ++k)
                    {
                        Allpass& ap = ap_[c][k];
                        const float b = ap.buf[(size_t)ap.idx];
                        const float o = -sum + b;
                        ap.buf[(size_t)ap.idx] = sum + b * 0.5f;
                        if (++ap.idx >= ap.len) ap.idx = 0;
                        sum = o;
                    }
                    (c == 0 ? rl : rr) = sum;
                }
            }
            const float base = dry + wetD * s_.dmix;
            L[i] = base + rl * s_.rmix;
            if (R) R[i] = base + rr * s_.rmix;
        }
    }

    // ---------------------------------------------------------------- presets
    void buildPrograms()
    {
        auto program = [this](const char* name, std::initializer_list<std::pair<int, float>> o)
        {
            std::vector<float> v((size_t)numParams());
            for (int i = 0; i < numParams(); ++i) v[(size_t)i] = param(i).def;
            for (const auto& p : o) v[(size_t)p.first] = p.second;
            addProgram(name, std::move(v));
        };
        // 100 factory presets, generated by tools/gen_presets.py (families: bass, lead, pad, pluck, keys, strings, brass, bell, fx, rhythm, drone)
#include "ultrasympl_presets.inc"
    }

    // ---------------------------------------------------------------- state
    Wavetables tables_;
    Voice voices_[kVoices];
    VoiceAllocator<kVoices> alloc_;
    MidiControllers controllers_;
    DelayLine delay_;
    Comb comb_[2][4];
    Allpass ap_[2][2];
    float sr_ = 44100.0f;
    float l1_ = 0.f, l2_ = 0.f, sh1_ = 0.f, sh2_ = 0.f, dlyLp_ = 0.f, dlySmp_ = 0.f;
    bool delayInit_ = false;
    uint32_t rng_ = 22222u;
};

MPC_PLUGIN_ENTRY(ULTRASYMPL)
