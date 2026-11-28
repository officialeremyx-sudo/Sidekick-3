#include "../Source/SidekickDSP.h"
#include <cstdio>
#include <vector>
int main()
{
    const double sr = 48000.0;
    sk::Curve curve; sk::Engine e; e.prepare (sr);
    sk::Params p; p.atkMs = 0.5f; p.relMs = 2.0f; e.setParams (p);

    // 1) internal sync, 120 BPM, 1/4 note: cycle = 0.5 s
    const double inc = 1.0 / (0.5 * sr);
    float ph, gn, mn = 1, mx = 0; std::vector<float> g;
    for (int i = 0; i < (int) (0.5 * sr); ++i)
    {
        float l = 1, r = 1; double phase = i * inc;
        e.process (l, r, 0, false, phase, inc, curve, ph, gn); g.push_back (l); mn = std::min (mn, l); mx = std::max (mx, l);
    }
    std::printf ("internal: start %.3f  10%% %.3f  50%% %.3f  90%% %.3f  min %.3f max %.3f\n",
                 g[10], g[(int) (0.1 * g.size())], g[g.size() / 2], g[(int) (0.9 * g.size())], mn, mx);

    // 2) transport stopped -> must pass audio untouched
    float l = 1, r = 1; for (int i = 0; i < 2000; ++i) { l = r = 1; e.process (l, r, 0, false, -1.0, inc, curve, ph, gn); }
    std::printf ("stopped transport gain: %.3f (expect ~1)\n", l);

    // 3) sidechain trigger: 60 Hz kick burst at t=0.1s
    p.mode = 1; p.durMs = 250; e.setParams (p); e.reset();
    float gmin = 1; int firstDuck = -1;
    for (int i = 0; i < (int) (0.6 * sr); ++i)
    {
        double t = i / sr; float kick = (t >= 0.1 && t < 0.15) ? (float) std::sin (2 * 3.14159265 * 60 * (t - 0.1)) : 0.f;
        l = r = 1; e.process (l, r, kick, false, -1.0, 0.0, curve, ph, gn);
        if (l < 0.5f && firstDuck < 0) { firstDuck = i; }
        gmin = std::min (gmin, l);
    }
    std::printf ("sidechain: ducks at %.1f ms (kick starts at 100 ms), min gain %.3f, recovered gain %.3f\n", firstDuck * 1000.0 / sr, gmin, l);

    // 4) midi trigger
    p.mode = 2; e.setParams (p); e.reset(); gmin = 1;
    for (int i = 0; i < (int) (0.4 * sr); ++i) { l = r = 1; e.process (l, r, 0, i == 4800, -1.0, 0.0, curve, ph, gn); gmin = std::min (gmin, l); }
    std::printf ("midi: min gain %.3f, end gain %.3f\n", gmin, l);

    // 5) bass align with NO ducking: crossover must preserve level (all-pass behaviour)
    p.mode = 0; p.mix = 0; p.lowMix = 0; p.bass = true; p.zc = true; e.setParams (p); e.reset();
    double ei = 0, eo = 0; for (int i = 0; i < (int) sr; ++i)
    {
        float x = (float) (0.5 * std::sin (2 * 3.14159265 * 80.0 * i / sr) + 0.3 * std::sin (2 * 3.14159265 * 2000.0 * i / sr));
        l = r = x; e.process (l, r, 0, false, 0.5, inc, curve, ph, gn);
        if (i > 4800) { ei += x * x; eo += l * l; }
    }
    std::printf ("bass-align energy ratio (expect ~1.000): %.4f\n", eo / ei);

    // 6) bass align with ducking only on the highs (Low Mix 0): bass 80 Hz must stay intact
    p.mix = 1; p.lowMix = 0; e.setParams (p); e.reset(); ei = eo = 0;
    for (int i = 0; i < (int) sr; ++i)
    {
        float x = (float) std::sin (2 * 3.14159265 * 80.0 * i / sr);
        l = r = x; double phase = std::fmod (i * inc, 1.0); e.process (l, r, 0, false, phase, inc, curve, ph, gn);
        if (i > 4800) { ei += x * x; eo += l * l; }
    }
    std::printf ("80 Hz bass kept while highs duck (expect ~1): %.4f\n", eo / ei);
}
