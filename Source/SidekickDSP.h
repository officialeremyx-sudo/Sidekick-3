// Sidekick By Eremyx - DSP core (no JUCE dependency, so it can be unit-tested on its own)
#pragma once
#include <array>
#include <atomic>
#include <algorithm>
#include <cmath>

namespace sk
{
constexpr int kCurveSize = 256;
constexpr int kNumPresets = 9;
constexpr int kNumRates = 12;

// beats (quarter notes) per curve cycle for each Rate choice
constexpr double kRateBeats[kNumRates] = { 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125,
                                           2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0, 1.5, 0.75 };

inline float clamp01 (float v) { return std::min (1.0f, std::max (0.0f, v)); }

// Gain curve presets. x = position in the cycle (0..1), result = gain (0 = fully ducked, 1 = untouched)
inline float presetValue (int p, float x)
{
    float g = x;
    switch (p)
    {
        case 0: g = std::pow (clamp01 (x / 0.7f), 0.7f); break;                       // Classic Pump
        case 1: g = 1.0f - std::exp (-5.0f * x); break;                                // Smooth Exp
        case 2: g = x < 0.12f ? 0.0f : clamp01 ((x - 0.12f) / 0.38f); break;           // Hard Gate
        case 3: g = x; break;                                                          // Linear
        case 4: { float t = clamp01 (x / 0.8f); g = t * t * (3.0f - 2.0f * t); } break; // S-Curve
        case 5: g = 1.0f - std::pow (1.0f - x, 5.0f); break;                           // Snap
        case 6: { float d = (x - 0.5f) / 0.06f;                                        // Bounce
                  g = std::pow (x, 0.6f) * (1.0f - 0.6f * std::exp (-d * d)); } break;
        case 7: g = std::pow (x, 1.8f); break;                                         // Long Release
        case 8: g = (std::fmod (x * 4.0f, 1.0f) < 0.5f) ? 0.0f : 1.0f; break;          // Gate Chop
        default: break;
    }
    return clamp01 (g);
}

// Drawable gain curve, shared between GUI thread (writes) and audio thread (reads)
struct Curve
{
    std::array<std::atomic<float>, kCurveSize> v;

    Curve() { setPreset (0); }

    void setPreset (int p)
    {
        for (int i = 0; i < kCurveSize; ++i)
            v[(size_t) i].store (presetValue (p, (float) i / (float) (kCurveSize - 1)), std::memory_order_relaxed);
    }
    float get (int i) const { return v[(size_t) i].load (std::memory_order_relaxed); }
    void set (int i, float g) { v[(size_t) i].store (clamp01 (g), std::memory_order_relaxed); }

    float lookup (double x) const
    {
        x = std::min (1.0, std::max (0.0, x));
        const double f = x * (kCurveSize - 1);
        const int i0 = (int) f;
        const int i1 = std::min (i0 + 1, kCurveSize - 1);
        const float fr = (float) (f - i0);
        return get (i0) * (1.0f - fr) + get (i1) * fr;
    }
};

struct Params
{
    int mode = 0;            // 0 = Internal (host tempo), 1 = Sidechain/audio, 2 = MIDI
    float mix = 1.0f;        // 0..1
    float lowMix = 1.0f;     // 0..1 (bass band depth when Bass Align is on)
    float atkMs = 1.0f, relMs = 8.0f;
    float durMs = 300.0f;    // curve length for Sidechain / MIDI modes
    float threshDb = -30.0f;
    float xover = 120.0f;    // Hz
    float alignMs = 0.0f;    // bass band curve offset
    bool bass = false, zc = true, pol = false;
};

class Engine
{
public:
    void prepare (double sampleRate) { sr = sampleRate; reset(); setParams (P); }

    void reset()
    {
        for (auto& s : svf) s = {};
        pos = 10.0; armed = true; det = 0.0; gh = gl = al = 1.0; lastLm = 0.0;
    }

    void setParams (const Params& np)
    {
        P = np;
        durs = std::max (1.0, (double) P.durMs * 0.001 * sr);
        shift = (double) P.alignMs * 0.001 * sr;
        thr = std::pow (10.0, (double) P.threshDb / 20.0);
        ca = std::exp (-1.0 / (std::max (0.01, (double) P.atkMs) * 0.001 * sr));
        cr = std::exp (-1.0 / (std::max (0.01, (double) P.relMs) * 0.001 * sr));
        detCoef = 1.0 - std::exp (-6.283185307 * 200.0 / sr);
        czCoef = 1.0 - std::exp (-1.0 / (0.003 * sr));
        const double fc = std::min ((double) P.xover, sr * 0.45);
        const double g = std::tan (3.141592653589793 * fc / sr);
        k = 1.41421356237;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }

    // phase: host-synced cycle position 0..1 (negative = transport stopped). inc: phase advance per sample.
    // trig: mono trigger signal (sidechain). hit: MIDI note-on at this sample.
    // Returns the current duck phase via phaseOut (negative when idle) and the applied gain via gainOut.
    void process (float& l, float& r, float trig, bool hit, double phase, double inc,
                  const Curve& curve, float& phaseOut, float& gainOut)
    {
        double ph = 0.0, pl = 0.0;
        bool running = true, lowValid = true;

        if (P.mode == 0)
        {
            if (phase < 0.0) { running = false; lowValid = false; }
            else
            {
                ph = phase;
                pl = ph - shift * inc;
                pl -= std::floor (pl);
            }
        }
        else
        {
            if (P.mode == 1)
            {
                det += ((double) trig - det) * detCoef;       // low-passed so hats etc. don't trigger
                const double env = std::fabs (det);
                if (armed && env > thr) { pos = 0.0; armed = false; }
                if (! armed && env < thr * 0.5 && pos > 0.08) armed = true;
            }
            else if (hit)
                pos = 0.0;

            pos = std::min (pos + 1.0 / durs, 10.0);
            ph = std::min (pos, 1.0);
            running = pos < 1.0;
            pl = pos - shift / durs;
            lowValid = (pl >= 0.0 && pl < 1.0);
        }

        const double sh = curve.lookup (ph);
        const double sl = curve.lookup (pl);

        const double th = running  ? 1.0 - (double) P.mix    * (1.0 - sh) : 1.0;
        double       tl = lowValid ? 1.0 - (double) P.lowMix * (1.0 - sl) : 1.0;
        if (! P.bass) tl = th;

        gh = th + (gh - th) * (th < gh ? ca : cr);
        gl = tl + (gl - tl) * (tl < gl ? ca : cr);

        if (! P.bass)
        {
            l = (float) (l * gh);
            r = (float) (r * gh);
        }
        else
        {
            // Linkwitz-Riley 4th order split: low + high sums back to the original magnitude
            double lpL, hpL, lpR, hpR, lowL, highL, lowR, highR, d1, d2;
            svf[0].tick (l, a1, a2, a3, k, lpL, hpL);
            svf[1].tick (lpL, a1, a2, a3, k, lowL, d1);
            svf[2].tick (hpL, a1, a2, a3, k, d2, highL);
            svf[3].tick (r, a1, a2, a3, k, lpR, hpR);
            svf[4].tick (lpR, a1, a2, a3, k, lowR, d1);
            svf[5].tick (hpR, a1, a2, a3, k, d2, highR);

            // zero-crossing snap: the bass gain is only committed where the bass wave crosses zero
            const double lm = (lowL + lowR) * 0.5;
            const bool cross = (lm * lastLm) <= 0.0;
            lastLm = lm;
            if (P.zc) al = cross ? gl : al + (gl - al) * czCoef;
            else      al = gl;

            if (P.pol) { lowL = -lowL; lowR = -lowR; }

            l = (float) (highL * gh + lowL * al);
            r = (float) (highR * gh + lowR * al);
        }

        phaseOut = running ? (float) ph : -1.0f;
        gainOut = (float) gh;
    }

private:
    struct Svf
    {
        double ic1 = 0.0, ic2 = 0.0;
        inline void tick (double x, double a1, double a2, double a3, double k, double& lp, double& hp)
        {
            const double v3 = x - ic2;
            const double v1 = a1 * ic1 + a2 * v3;
            const double v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0 * v1 - ic1;
            ic2 = 2.0 * v2 - ic2;
            lp = v2;
            hp = x - k * v1 - v2;
        }
    };

    Params P;
    double sr = 44100.0;
    double durs = 1.0, shift = 0.0, thr = 0.03, ca = 0.0, cr = 0.0, detCoef = 0.0, czCoef = 0.0;
    double k = 1.414, a1 = 0.0, a2 = 0.0, a3 = 0.0;
    double pos = 10.0, det = 0.0, gh = 1.0, gl = 1.0, al = 1.0, lastLm = 0.0;
    bool armed = true;
    Svf svf[6];
};
} // namespace sk
