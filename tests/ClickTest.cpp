// Measures discontinuities ("clicks") from the Time module: a pure sine goes in; a click shows up
// as a spike in the second difference of the output. A clean sine at 220 Hz has max |d2| ~ 0.0004.
#include "PluginProcessor.h"
using namespace mf;

static void setP (Processor& p, const juce::String& id, float v)
{
    auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p.apvts.getParameter (id));
    prm->setValueNotifyingHost (prm->convertTo0to1 (v));
}

static float run (Processor& p, int rateIdx, int unitIdx, CurvePoints curve, float smooth)
{
    p.prepareToPlay (48000, 512);
    setP (p, "m0_on", 0); setP (p, "m4_on", 1); setP (p, "m4_rate", (float) rateIdx);
    setP (p, "m4_unit", (float) unitIdx); setP (p, "m4_smooth", smooth);
    p.setCurve (4, 0, curve);
    juce::AudioBuffer<float> buf (4, 512); juce::MidiBuffer mb;
    long t = 0; float maxD2 = 0, y1 = 0, y2 = 0; long idx = 0, at = 0;
    for (int k = 0; k < 48000 * 8 / 512; ++k)
    {
        buf.clear();
        for (int i = 0; i < 512; ++i, ++t)
        {
            const float v = 0.5f * (float) std::sin (2 * juce::MathConstants<double>::pi * 220.0 * t / 48000.0);
            buf.setSample (0, i, v); buf.setSample (1, i, v);
        }
        p.processBlock (buf, mb);
        for (int i = 0; i < 512; ++i, ++idx)
        {
            const float y = buf.getSample (0, i);
            if (idx > 48000 && std::abs (y - 2 * y1 + y2) > maxD2) { maxD2 = std::abs (y - 2 * y1 + y2); at = idx; }
            y2 = y1; y1 = y;
        }
    }
    std::printf ("   [at sample %ld, pos in 2-beat cycle %.4f]\n", at, std::fmod (at / 48000.0, 1.0));
    return maxD2;
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int r12 = syncRateNames().indexOf ("1/2"), r14 = syncRateNames().indexOf ("1/4");
    CurvePoints saw { { 0, 0, 0 }, { 1, 1, 0 } };                     // with unit 1 beat @ 1/2 = half-time
    CurvePoints st4;                                                  // stutter 1/16 repeats @ 1/4, unit 1 beat
    for (int k = 0; k < 4; ++k) { st4.push_back ({ k / 4.f, k / 16.f, 0 }); st4.push_back ({ (k + 1) / 4.f, k / 16.f, 0 }); }
    struct C { const char* name; int rate; CurvePoints c; } cases[] = { { "half-time", r12, saw }, { "stutter 1/16", r14, st4 } };
    for (auto& c : cases)
        for (float sm : { 0.0f, 1.5f })
        {
            Processor p;
            std::printf ("%-14s smooth %.1fms : max click %.4f\n", c.name, sm, run (p, c.rate, 4, c.c, sm));
        }
    return 0;
}
