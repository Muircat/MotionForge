#pragma once
#include "Params.h"

namespace mf
{
struct ModContext
{
    double sampleRate = 44100.0;
    double bpm = 120.0;
    double cycleBeats = 1.0; // length of one wave cycle in beats
    float smoothCoef = 1.0f; // used by modules that do their own smoothing (Time)
    float p[kNumSpecific] {}; // raw module-specific parameter values
};

// One instance per band. Processes stereo in place. mod[] is the wave value (0..1) per sample.
struct ShaperDsp
{
    virtual ~ShaperDsp() = default;
    virtual void prepare (double sr, int maxBlock) = 0;
    virtual void reset() = 0;
    virtual void process (float* L, float* R, const float* mod, int n, const ModContext& c) = 0;
};

namespace dsp
{
    inline float dbToGain (float db) { return std::pow (10.0f, db * 0.05f); }

    struct OnePole
    {
        float z = 0;
        static float coef (float fc, double sr) { return 1.0f - std::exp (-juce::MathConstants<float>::twoPi * fc / (float) sr); }
        inline float lp (float x, float a) { z += a * (x - z); return z; }
    };

    struct DcBlock
    {
        float x1 = 0, y1 = 0;
        inline float process (float x) { const float y = x - x1 + 0.995f * y1; x1 = x; y1 = y; return y; }
    };

    // Topology-preserving state variable filter (Simper)
    struct Svf
    {
        float ic1 = 0, ic2 = 0;
        inline void tick (float v0, float g, float k, float& lp, float& bp, float& hp)
        {
            const float a1 = 1.0f / (1.0f + g * (g + k));
            const float a2 = g * a1, a3 = g * a2;
            const float v3 = v0 - ic2;
            const float v1 = a1 * ic1 + a2 * v3;
            const float v2 = ic2 + a2 * ic1 + a3 * v3;
            ic1 = 2.0f * v1 - ic1;
            ic2 = 2.0f * v2 - ic2;
            lp = v2; bp = v1; hp = v0 - k * v1 - v2;
        }
        void reset() { ic1 = ic2 = 0; }
    };

    // fractional delay line with cubic (Hermite) interpolation
    struct DelayLine
    {
        std::vector<float> buf;
        int w = 0, mask = 0;
        void prepare (int minSize)
        {
            int s = 1;
            while (s < minSize + 4) s <<= 1;
            buf.assign ((size_t) s, 0.0f);
            mask = s - 1; w = 0;
        }
        void reset() { std::fill (buf.begin(), buf.end(), 0.0f); w = 0; }
        inline void push (float x) { buf[(size_t) w] = x; w = (w + 1) & mask; }
        inline float read (float delaySamples) const
        {
            const float d = juce::jlimit (1.0f, (float) (mask - 3), delaySamples);
            const float rp = (float) w - d;
            int i = (int) std::floor (rp);
            const float f = rp - (float) i;
            auto at = [this] (int k) { return buf[(size_t) (k & mask)]; };
            const float y0 = at (i - 1), y1 = at (i), y2 = at (i + 1), y3 = at (i + 2);
            const float c1 = 0.5f * (y2 - y0);
            const float c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3;
            const float c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
            return ((c3 * f + c2) * f + c1) * f + y1;
        }
    };

    struct Rng
    {
        juce::uint32 s;
        explicit Rng (juce::uint32 seed) : s (seed ? seed : 0x1234567u) {}
        inline float next() // -1..1
        {
            s ^= s << 13; s ^= s >> 17; s ^= s << 5;
            return (float) s * (2.0f / 4294967295.0f) - 1.0f;
        }
    };
} // namespace dsp

// =============================================================================================
struct VolumeDsp : ShaperDsp
{
    void prepare (double, int) override {}
    void reset() override {}
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const float depth = c.p[0] * 0.01f;
        for (int i = 0; i < n; ++i)
        {
            // square law makes the wave feel linear in loudness
            const float v = mod[i];
            const float g = 1.0f - depth * (1.0f - v * v);
            L[i] *= g; R[i] *= g;
        }
    }
};

// =============================================================================================
struct FilterDsp : ShaperDsp
{
    dsp::Svf s[2][2];
    double sr = 44100;
    void prepare (double rate, int) override { sr = rate; reset(); }
    void reset() override { for (auto& a : s) for (auto& f : a) f.reset(); }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const int type = (int) c.p[0];
        const float lo = c.p[1], hi = c.p[2];
        const float k = 2.0f * (1.0f - juce::jlimit (0.0f, 1.0f, c.p[3] * 0.01f) * 0.96f);
        const float nyq = (float) sr * 0.45f;
        const bool steep = type == 1 || type == 3;
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            const float fc = juce::jlimit (20.0f, nyq, lo * std::pow (hi / lo, mod[i]));
            const float g = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
            for (int cI = 0; cI < 2; ++cI)
            {
                float x = ch[cI][i], lp, bp, hp, y = x;
                s[cI][0].tick (x, g, k, lp, bp, hp);
                switch (type)
                {
                    case 0: y = lp; break;
                    case 1: { s[cI][1].tick (lp, g, juce::jmax (k, 1.0f), lp, bp, hp); y = lp; break; }
                    case 2: y = hp; break;
                    case 3: { s[cI][1].tick (hp, g, juce::jmax (k, 1.0f), lp, bp, hp); y = hp; break; }
                    case 4: y = bp * k; break;
                    case 5: y = x - k * bp; break;
                    case 6: y = x + 3.0f * k * bp; break;
                    default: break;
                }
                juce::ignoreUnused (steep);
                ch[cI][i] = y;
            }
        }
    }
};

// =============================================================================================
struct PanDsp : ShaperDsp
{
    void prepare (double, int) override {}
    void reset() override {}
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const float depth = c.p[0] * 0.01f;
        for (int i = 0; i < n; ++i)
        {
            const float p = (mod[i] * 2.0f - 1.0f) * depth; // -1..1
            const float th = (p + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
            const float gl = juce::jmin (1.0f, juce::MathConstants<float>::sqrt2 * std::cos (th));
            const float gr = juce::jmin (1.0f, juce::MathConstants<float>::sqrt2 * std::sin (th));
            // balance + cross-feed so a hard pan keeps both channels' content
            const float l = L[i], r = R[i];
            if (p < 0) { L[i] = l + r * (-p) * 0.5f; R[i] = r * gr; }
            else       { R[i] = r + l * p * 0.5f;    L[i] = l * gl; }
        }
    }
};

// =============================================================================================
struct WidthDsp : ShaperDsp
{
    void prepare (double, int) override {}
    void reset() override {}
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const float a = c.p[0] * 0.01f, b = c.p[1] * 0.01f;
        for (int i = 0; i < n; ++i)
        {
            const float w = a + (b - a) * mod[i];
            const float m = 0.5f * (L[i] + R[i]);
            const float s = 0.5f * (L[i] - R[i]) * w;
            L[i] = m + s; R[i] = m - s;
        }
    }
};

// =============================================================================================
struct TimeDsp : ShaperDsp
{
    // The wave sets how far behind real time the output plays. Continuous slopes bend pitch
    // like tape. Any sudden jump (stutter step, wave reset, loop, tempo change) is handled
    // by a constant-power crossfade between two read heads instead of a hard jump, so
    // it doesn't click.
    static constexpr double kMaxSeconds = 8.0;
    dsp::DelayLine dl[2];
    double sr = 44100;
    float headA = 0, headB = 0, prevTarget = 0, fadePos = 0, lastHead = 0, speedSm = 1.0f;
    float rawPrev = 0, targetSm = 0;
    bool fading = false, pending = false;
    dsp::OnePole toneLp[2];

    void prepare (double rate, int) override
    {
        sr = rate;
        for (auto& d : dl) d.prepare ((int) (rate * kMaxSeconds) + 8);
        reset();
    }
    void reset() override
    {
        for (auto& d : dl) d.reset();
        headA = headB = prevTarget = lastHead = rawPrev = targetSm = 0; fadePos = 0; fading = false; pending = false; speedSm = 1.0f;
        toneLp[0].z = toneLp[1].z = 0;
    }

    inline float tap (int ch, float d, float dry) const
    {
        // below 2 samples blend toward the dry input: zero delay is exactly the input (no comb)
        if (d < 2.0f) return dry + (dl[ch].read (2.0f) - dry) * (d * 0.5f);
        return dl[ch].read (d);
    }

    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const int unit = (int) c.p[0];
        double rangeSec = unit == 0 ? c.p[1] * 0.001
                                    : timeUnitBeats (unit, c.cycleBeats) * 60.0 / juce::jmax (20.0, c.bpm);
        rangeSec = juce::jlimit (0.0, kMaxSeconds - 0.05, rangeSec);
        const float range = (float) (rangeSec * sr);
        const float fadeInc = 1.0f / juce::jmax (16.0f, c.p[2] * 0.001f * (float) sr);
        const float toneAmt = c.p[3] * 0.01f;
        constexpr float jump = 4.0f; // samples per sample: anything faster is treated as a cut
        const float aSpeed = dsp::OnePole::coef (30.0f, sr);
        const float halfPi = juce::MathConstants<float>::halfPi;

        for (int i = 0; i < n; ++i)
        {
            const float xl = L[i], xr = R[i];
            dl[0].push (xl); dl[1].push (xr);

            // Smooth knob rounds off gradual movement only; jumps pass straight to the crossfader
            const float raw = juce::jlimit (0.0f, range, mod[i] * range);
            if (std::abs (raw - rawPrev) > jump) targetSm = raw;
            else targetSm += c.smoothCoef * (raw - targetSm);
            rawPrev = raw;
            const float target = targetSm;
            const float delta = target - prevTarget;
            prevTarget = target;

            // While the wave is mid-jump (moving faster than tape could), keep playing the
            // current head. Once it lands, crossfade to the new position. A head never sweeps
            // through the buffer at extreme speed, which would sound garbled.
            const bool moving = std::abs (delta) > jump;
            if (! fading)
            {
                if (moving) pending = true;
                else if (pending || std::abs (target - headA) > jump)
                {
                    headB = target; fading = true; fadePos = 0.0f; pending = false;
                }
                else headA = target;
            }
            else if (! moving) headB = target;

            float yl, yr, head;
            if (fading)
            {
                const float ga = std::cos (fadePos * halfPi), gb = std::sin (fadePos * halfPi);
                yl = tap (0, headA, xl) * ga + tap (0, headB, xl) * gb;
                yr = tap (1, headA, xr) * ga + tap (1, headB, xr) * gb;
                head = fadePos < 0.5f ? headA : headB;
                fadePos += fadeInc;
                if (fadePos >= 1.0f) { fading = false; headA = headB; }
            }
            else
            {
                yl = tap (0, headA, xl);
                yr = tap (1, headA, xr);
                head = headA;
            }

            // tape tone: darker as playback speed falls toward zero (or runs backwards)
            const float dh = head - lastHead;
            lastHead = head;
            if (std::abs (dh) <= jump) speedSm += aSpeed * ((1.0f - dh) - speedSm);
            if (toneAmt > 0.001f)
            {
                const float spd = juce::jlimit (0.03f, 1.0f, std::abs (speedSm));
                const float fc = 18000.0f + (18000.0f * std::pow (spd, 1.7f) - 18000.0f) * toneAmt;
                const float a = dsp::OnePole::coef (juce::jlimit (60.0f, (float) sr * 0.45f, fc), sr);
                yl = toneLp[0].lp (yl, a);
                yr = toneLp[1].lp (yr, a);
            }
            else { toneLp[0].z = yl; toneLp[1].z = yr; }

            L[i] = yl; R[i] = yr;
        }
    }
};

// =============================================================================================
struct NoiseDsp : ShaperDsp
{
    dsp::Rng r0 { 0x9e3779b9u }, r1 { 0x85ebca6bu };
    dsp::OnePole lp[2], hp[2], env;
    double sr = 44100;
    void prepare (double rate, int) override { sr = rate; reset(); }
    void reset() override { for (auto& f : lp) f.z = 0; for (auto& f : hp) f.z = 0; env.z = 0; }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const float level = dsp::dbToGain (c.p[0]);
        const float col = c.p[1] * 0.01f;
        const float follow = c.p[2] * 0.01f;
        const float width = c.p[3] * 0.01f;
        const float fLp = 20000.0f * std::pow (0.012f, juce::jmax (0.0f, -col));
        const float fHp = 20.0f * std::pow (250.0f, juce::jmax (0.0f, col));
        const float aLp = dsp::OnePole::coef (juce::jmin (fLp, (float) sr * 0.45f), sr);
        const float aHp = dsp::OnePole::coef (fHp, sr);
        const float aEnvUp = dsp::OnePole::coef (200.0f, sr), aEnvDn = dsp::OnePole::coef (8.0f, sr);
        for (int i = 0; i < n; ++i)
        {
            const float in = 0.5f * (std::abs (L[i]) + std::abs (R[i]));
            env.z += (in > env.z ? aEnvUp : aEnvDn) * (in - env.z);
            const float nA = r0.next(), nB = r1.next();
            float nl = nA, nr = nA + (nB - nA) * width;
            nl = lp[0].lp (nl, aLp); nr = lp[1].lp (nr, aLp);
            nl -= hp[0].lp (nl, aHp); nr -= hp[1].lp (nr, aHp);
            const float g = level * mod[i] * (1.0f - follow + follow * juce::jmin (1.0f, env.z * 2.0f)) * 0.5f;
            L[i] += nl * g; R[i] += nr * g;
        }
    }
};

// =============================================================================================
struct CrushDsp : ShaperDsp
{
    float held[2] {}, ph = 1.0f;
    dsp::OnePole tame[2];
    double sr = 44100;
    void prepare (double rate, int) override { sr = rate; reset(); }
    void reset() override { held[0] = held[1] = 0; ph = 1; tame[0].z = tame[1].z = 0; }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const float bitsMin = c.p[0], dsMax = c.p[1], treble = c.p[2] * 0.01f;
        for (int i = 0; i < n; ++i)
        {
            const float v = mod[i];
            const float bits = 16.0f - v * (16.0f - bitsMin);
            const float steps = std::pow (2.0f, bits - 1.0f);
            const float ds = 1.0f + v * (dsMax - 1.0f);
            ph += 1.0f / ds;
            if (ph >= 1.0f)
            {
                ph -= std::floor (ph);
                held[0] = std::round (L[i] * steps) / steps;
                held[1] = std::round (R[i] * steps) / steps;
            }
            // dynamic treble: the harder the crush, the more the hash is smoothed
            const float fc = 20000.0f * std::pow (0.08f, treble * v);
            const float a = dsp::OnePole::coef (juce::jmin (fc, (float) sr * 0.45f), sr);
            L[i] = tame[0].lp (held[0], a);
            R[i] = tame[1].lp (held[1], a);
        }
    }
};

// =============================================================================================
struct DriveDsp : ShaperDsp
{
    dsp::OnePole split[2];
    dsp::DcBlock dc[2];
    double sr = 44100;
    void prepare (double rate, int) override { sr = rate; reset(); }
    void reset() override { for (auto& s : split) s.z = 0; dc[0] = {}; dc[1] = {}; }
    static inline float shape (float x, int type)
    {
        switch (type)
        {
            case 0: return std::tanh (x);
            case 1: return juce::jlimit (-1.0f, 1.0f, x);
            case 2: { const float t = 0.25f * x + 0.25f; return 4.0f * std::abs (t - std::round (t)) - 1.0f; }
            case 3: return x >= 0 ? std::tanh (x) : std::tanh (x * 0.6f) / 0.6f * 0.8f;
            case 4: return std::tanh (std::abs (x) * 1.2f) * 0.9f + 0.1f * std::tanh (x);
            default: return x;
        }
    }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const int type = (int) c.p[0];
        const float maxDb = c.p[1];
        const float tone = c.p[2] * 0.01f;
        const float outG = dsp::dbToGain (c.p[3]);
        const float lowG = dsp::dbToGain (-tone * 6.0f), highG = dsp::dbToGain (tone * 6.0f);
        const float aSplit = dsp::OnePole::coef (1200.0f, sr);
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            const float g = dsp::dbToGain (mod[i] * maxDb);
            const float comp = 1.0f / std::sqrt (g);
            for (int k = 0; k < 2; ++k)
            {
                const float x = ch[k][i];
                float y = shape (x * g, type) * comp;
                y = dc[k].process (y);
                const float lo = split[k].lp (y, aSplit);
                ch[k][i] = (lo * lowG + (y - lo) * highG) * outG;
            }
        }
    }
};

// =============================================================================================
struct LiquidDsp : ShaperDsp
{
    dsp::DelayLine dl[2];
    float fbState[2] {};
    float apZ[2][6] {};
    float cSm = 0;
    double sr = 44100;
    void prepare (double rate, int) override { sr = rate; for (auto& d : dl) d.prepare ((int) (rate * 0.06) + 8); reset(); }
    void reset() override
    {
        for (auto& d : dl) d.reset();
        fbState[0] = fbState[1] = 0;
        for (auto& a : apZ) for (auto& z : a) z = 0;
    }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        const int type = (int) c.p[0];
        const float lo = c.p[1] * 0.01f, hi = c.p[2] * 0.01f;
        const float fb = c.p[3] * 0.01f;
        const float a = dsp::OnePole::coef (400.0f, sr);
        float* ch[2] = { L, R };
        for (int i = 0; i < n; ++i)
        {
            cSm += a * ((lo + (hi - lo) * mod[i]) - cSm);
            const float centre = juce::jlimit (0.0f, 1.0f, cSm);
            if (type == 2) // phaser
            {
                for (int k = 0; k < 2; ++k)
                {
                    const float fc = juce::jmin ((float) sr * 0.45f, 80.0f * std::pow (100.0f, centre) * (k ? 1.12f : 1.0f));
                    const float t = std::tan (juce::MathConstants<float>::pi * fc / (float) sr);
                    const float coef = (t - 1.0f) / (t + 1.0f);
                    float x = ch[k][i] + fbState[k] * fb * 0.9f;
                    for (int s = 0; s < 6; ++s)
                    {
                        const float y = coef * x + apZ[k][s];
                        apZ[k][s] = x - coef * y;
                        x = y;
                    }
                    fbState[k] = x;
                    ch[k][i] = 0.6f * (ch[k][i] + x);
                }
            }
            else
            {
                const bool chorus = type == 1;
                const float ms = chorus ? 4.0f + centre * 21.0f : 0.1f + centre * 7.9f;
                for (int k = 0; k < 2; ++k)
                {
                    const float d = (float) (ms * 0.001 * sr) * (chorus && k ? 1.27f : 1.0f);
                    const float x = ch[k][i];
                    const float wet = dl[k].read (d);
                    dl[k].push (x + wet * fb * (chorus ? 0.35f : 0.95f));
                    ch[k][i] = 0.7f * (x + wet);
                }
            }
        }
    }
};

// =============================================================================================
struct ReverbDsp : ShaperDsp
{
    juce::Reverb rev;
    std::vector<float> sL, sR;
    float lastP[3] { -100, -100, -100 };
    void prepare (double rate, int maxBlock) override
    {
        rev.setSampleRate (rate);
        sL.assign ((size_t) maxBlock, 0); sR.assign ((size_t) maxBlock, 0);
        lastP[0] = -100;
    }
    void reset() override { rev.reset(); }
    void process (float* L, float* R, const float* mod, int n, const ModContext& c) override
    {
        if (std::abs (c.p[0] - lastP[0]) > 1.0e-4f || std::abs (c.p[1] - lastP[1]) > 1.0e-4f || std::abs (c.p[2] - lastP[2]) > 1.0e-4f)
        {
            juce::Reverb::Parameters p;
            p.roomSize = 0.3f + 0.69f * c.p[0] * 0.01f;
            p.damping = c.p[1] * 0.01f;
            p.width = c.p[2] * 0.01f;
            p.wetLevel = 1.0f; p.dryLevel = 0.0f; p.freezeMode = 0.0f;
            rev.setParameters (p);
            lastP[0] = c.p[0]; lastP[1] = c.p[1]; lastP[2] = c.p[2];
        }
        const float lvl = dsp::dbToGain (c.p[3]) * 0.5f;
        for (int i = 0; i < n; ++i) { sL[(size_t) i] = L[i] * mod[i]; sR[(size_t) i] = R[i] * mod[i]; }
        rev.processStereo (sL.data(), sR.data(), n);
        for (int i = 0; i < n; ++i) { L[i] += sL[(size_t) i] * lvl; R[i] += sR[(size_t) i] * lvl; }
    }
};

inline std::unique_ptr<ShaperDsp> createDsp (int type)
{
    switch (type)
    {
        case Volume: return std::make_unique<VolumeDsp>();
        case Filter: return std::make_unique<FilterDsp>();
        case Pan:    return std::make_unique<PanDsp>();
        case Width:  return std::make_unique<WidthDsp>();
        case Time:   return std::make_unique<TimeDsp>();
        case Noise:  return std::make_unique<NoiseDsp>();
        case Crush:  return std::make_unique<CrushDsp>();
        case Drive:  return std::make_unique<DriveDsp>();
        case Liquid: return std::make_unique<LiquidDsp>();
        case Reverb: return std::make_unique<ReverbDsp>();
        default:     return std::make_unique<VolumeDsp>();
    }
}

inline const char* defaultShapeFor (int type)
{
    switch (type)
    {
        case Volume: return "Pump";
        case Filter: return "Sine";
        case Pan:    return "Sine";
        case Width:  return "Triangle";
        case Time:   return "Half-Time";
        case Noise:  return "Saw Down";
        case Crush:  return "Square";
        case Drive:  return "Saw Down";
        case Liquid: return "Triangle";
        case Reverb: return "Saw Up";
        default:     return "Flat Top";
    }
}
} // namespace mf
