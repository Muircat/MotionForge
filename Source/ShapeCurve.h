#pragma once
#include "Common.h"

namespace mf
{
struct CurvePoint
{
    float x = 0, y = 0;
    float tension = 0; // shapes the segment that starts at this point, -1..1
};
using CurvePoints = std::vector<CurvePoint>;

namespace curve
{
    inline float shapeT (float t, float k)
    {
        if (std::abs (k) < 1.0e-3f) return t;
        const float a = k * 7.0f;
        return (std::exp (a * t) - 1.0f) / (std::exp (a) - 1.0f);
    }

    inline float evalPoints (const CurvePoints& p, float x)
    {
        if (p.empty()) return 0.0f;
        if (x <= p.front().x) return p.front().y;
        for (size_t i = 0; i + 1 < p.size(); ++i)
        {
            const auto& a = p[i];
            const auto& b = p[i + 1];
            if (x < b.x)
            {
                const float w = b.x - a.x;
                if (w <= 1.0e-6f) continue;
                const float t = juce::jlimit (0.0f, 1.0f, (x - a.x) / w);
                return a.y + (b.y - a.y) * shapeT (t, a.tension);
            }
        }
        return p.back().y;
    }

    inline juce::String toString (const CurvePoints& p)
    {
        juce::StringArray s;
        for (auto& c : p)
            s.add (juce::String (c.x, 5) + "," + juce::String (c.y, 5) + "," + juce::String (c.tension, 4));
        return s.joinIntoString (";");
    }

    inline CurvePoints fromString (const juce::String& str)
    {
        CurvePoints out;
        for (auto& tok : juce::StringArray::fromTokens (str, ";", ""))
        {
            auto f = juce::StringArray::fromTokens (tok, ",", "");
            if (f.size() >= 2)
                out.push_back ({ juce::jlimit (0.f, 1.f, f[0].getFloatValue()),
                                 juce::jlimit (0.f, 1.f, f[1].getFloatValue()),
                                 f.size() > 2 ? juce::jlimit (-1.f, 1.f, f[2].getFloatValue()) : 0.f });
        }
        std::stable_sort (out.begin(), out.end(), [] (auto& a, auto& b) { return a.x < b.x; });
        if (out.size() < 2) out = { { 0, 1, 0 }, { 1, 1, 0 } };
        out.front().x = 0; out.back().x = 1;
        return out;
    }

    // ---------------- shape library ----------------
    inline juce::StringArray presetNames()
    {
        return { "Flat Top", "Flat Bottom", "Sine", "Sine x2", "Sine x4", "Triangle", "Saw Up", "Saw Down",
                 "Exp Up", "Exp Down", "Square", "Offbeat",
                 "Pump", "Pump Soft", "Pump Hard", "Pump x2", "Pump x4",
                 "Gate 1/16", "Trance Gate", "Dotted Gate", "Stairs Up",
                 "Stutter 2", "Stutter 4", "Stutter 8", "Stutter 16", "Stutter Build",
                 "Half-Time", "Tape Stop", "Tape Start", "Bounce", "Random Steps", "Random Smooth" };
    }

    inline CurvePoints makePreset (const juce::String& name)
    {
        CurvePoints p;
        auto sine = [&p] (float off, int cycles = 1)
        {
            const int n = 32 * cycles;
            for (int i = 0; i <= n; ++i)
            {
                const float x = (float) i / n;
                p.push_back ({ x, 0.5f + 0.5f * std::sin (juce::MathConstants<float>::twoPi * (x * cycles + off)), 0 });
            }
        };
        auto sampled = [&p] (auto fn, int n = 24)
        {
            for (int i = 0; i <= n; ++i) { const float x = (float) i / n; p.push_back ({ x, fn (x), 0 }); }
        };
        // N equal steps with heights k/N: with the Time module's "Cycle" range each step
        // replays the first slice -> a tempo-locked stutter/repeat
        auto stutter = [&p] (int steps)
        {
            for (int k = 0; k < steps; ++k)
            {
                const float v = (float) k / steps;
                p.push_back ({ (float) k / steps, v, 0 });
                p.push_back ({ (float) (k + 1) / steps, v, 0 });
            }
        };
        auto pump = [&p] (int count, float rise, float k)
        {
            for (int c = 0; c < count; ++c)
            {
                const float x0 = (float) c / count, w = 1.0f / count;
                p.push_back ({ x0, 0, k });
                p.push_back ({ x0 + w * rise, 1, 0 });
                if (c == count - 1) p.push_back ({ 1, 1, 0 });
                else p.push_back ({ x0 + w, 1, 0 });
            }
        };
        auto gate = [&p] (int steps, float duty, const std::vector<int>& pattern)
        {
            for (int s = 0; s < steps; ++s)
            {
                const float x0 = (float) s / steps, x1 = x0 + duty / steps, x2 = (float) (s + 1) / steps;
                const float on = pattern.empty() ? 1.f : (float) pattern[(size_t) s % pattern.size()];
                p.push_back ({ x0, on, 0 });
                p.push_back ({ x1, on, 0 });
                p.push_back ({ x1, 0, 0 });
                if (s == steps - 1) p.push_back ({ x2, 0, 0 });
            }
        };

        if (name == "Flat Top")         p = { { 0, 1, 0 }, { 1, 1, 0 } };
        else if (name == "Flat Bottom") p = { { 0, 0, 0 }, { 1, 0, 0 } };
        else if (name == "Sine")        sine (-0.25f);
        else if (name == "Sine x2")     sine (-0.25f, 2);
        else if (name == "Sine x4")     sine (-0.25f, 4);
        else if (name == "Exp Up")      p = { { 0, 0, 0.6f }, { 1, 1, 0 } };
        else if (name == "Exp Down")    p = { { 0, 1, -0.6f }, { 1, 0, 0 } };
        else if (name == "Offbeat")     p = { { 0, 0, 0 }, { 0.5f, 0, 0 }, { 0.5f, 1, 0 }, { 0.9f, 1, 0 }, { 0.9f, 0, 0 }, { 1, 0, 0 } };
        else if (name == "Pump Soft")   p = { { 0, 0.35f, -0.4f }, { 0.7f, 1, 0 }, { 1, 1, 0 } };
        else if (name == "Pump x4")     pump (4, 0.6f, -0.55f);
        else if (name == "Dotted Gate") gate (16, 0.8f, { 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 1, 0 });
        else if (name == "Stutter 2")   stutter (2);
        else if (name == "Stutter 4")   stutter (4);
        else if (name == "Stutter 8")   stutter (8);
        else if (name == "Stutter 16")  stutter (16);
        else if (name == "Stutter Build")
        {
            // plays normally for the first half, then repeats ever-shorter slices
            p = { { 0, 0, 0 }, { 0.5f, 0, 0 } };
            const float xs[] = { 0.5f, 0.625f, 0.75f, 0.8125f, 0.875f, 0.90625f, 0.9375f, 0.96875f, 1.0f };
            for (int k = 0; k < 8; ++k)
            {
                const float v = xs[k] - 0.5f; // after each cut, replay from the same point
                p.push_back ({ xs[k], v, 0 });
                p.push_back ({ xs[k + 1], v + (xs[k + 1] - xs[k]) * 0.0f, 0 });
            }
        }
        else if (name == "Triangle")    p = { { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } };
        else if (name == "Saw Up")      p = { { 0, 0, 0 }, { 1, 1, 0 } };
        else if (name == "Saw Down")    p = { { 0, 1, 0 }, { 1, 0, 0 } };
        else if (name == "Square")      p = { { 0, 1, 0 }, { 0.5f, 1, 0 }, { 0.5f, 0, 0 }, { 1, 0, 0 } };
        else if (name == "Pump")        p = { { 0, 0, -0.55f }, { 0.55f, 1, 0 }, { 1, 1, 0 } };
        else if (name == "Pump Hard")   p = { { 0, 0, 0 }, { 0.08f, 0, -0.5f }, { 0.45f, 1, 0 }, { 1, 1, 0 } };
        else if (name == "Pump x2")     pump (2, 0.56f, -0.55f);
        else if (name == "Gate 1/16")   gate (16, 0.6f, {});
        else if (name == "Trance Gate") gate (16, 0.75f, { 1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 0 });
        else if (name == "Stairs Up")
        {
            for (int s = 0; s < 8; ++s)
            {
                const float v = (float) s / 7.f;
                p.push_back ({ s / 8.f, v, 0 });
                p.push_back ({ (s + 1) / 8.f, v, 0 });
            }
        }
        // Time shapes, designed for Range = "Cycle": slope 1 = frozen, slope 0.5 = half speed
        else if (name == "Tape Stop")   sampled ([] (float x) { return 0.5f * x * x; });        // speed 1 -> 0
        else if (name == "Tape Start")  sampled ([] (float x) { return x - 0.5f * x * x; });    // speed 0 -> 1
        else if (name == "Half-Time")   p = { { 0, 0, 0 }, { 1, 0.5f, 0 } };
        else if (name == "Bounce")      p = { { 0, 1, 0.5f }, { 0.25f, 0, -0.5f }, { 0.5f, 0.7f, 0.5f }, { 0.75f, 0, -0.5f }, { 1, 0.4f, 0 } };
        else if (name == "Random Steps" || name == "Random Smooth")
        {
            juce::Random r;
            const bool smooth = name == "Random Smooth";
            const int n = 16;
            float first = r.nextFloat();
            for (int s = 0; s < n; ++s)
            {
                const float v = s == 0 ? first : r.nextFloat();
                if (smooth) p.push_back ({ (float) s / n, v, 0 });
                else { p.push_back ({ (float) s / n, v, 0 }); p.push_back ({ (float) (s + 1) / n, v, 0 }); }
            }
            if (smooth) p.push_back ({ 1, first, 0 });
        }
        else p = { { 0, 1, 0 }, { 1, 1, 0 } };

        p.front().x = 0; p.back().x = 1;
        return p;
    }
} // namespace curve

// ---------------------------------------------------------------------------------------------
// A wave shape. The point list is owned by the UI side (protected by a lock the audio thread
// never takes). It is rendered into a lookup table that the audio thread reads lock-free.
// ---------------------------------------------------------------------------------------------
class ShapeCurve
{
public:
    static constexpr int kTableSize = 2048;

    ShapeCurve() { setPoints (curve::makePreset ("Flat Top")); }

    void setPoints (CurvePoints p)
    {
        const juce::ScopedLock sl (lock);
        points = std::move (p);
        rebuild();
    }

    CurvePoints getPoints() const
    {
        const juce::ScopedLock sl (lock);
        return points;
    }

    // audio thread: grab the table pointer once per block
    const float* table() const noexcept { return tables[(size_t) front.load (std::memory_order_acquire)].data(); }

    static inline float lookup (const float* t, float x) noexcept
    {
        const float fx = juce::jlimit (0.0f, 1.0f, x) * (float) kTableSize;
        const int i = juce::jmin ((int) fx, kTableSize - 1);
        const float f = fx - (float) i;
        return t[i] + (t[i + 1] - t[i]) * f;
    }

private:
    void rebuild()
    {
        const int back = 1 - front.load();
        auto& t = tables[(size_t) back];
        for (int j = 0; j <= kTableSize; ++j)
            t[(size_t) j] = curve::evalPoints (points, (float) j / (float) kTableSize);
        front.store (back, std::memory_order_release);
    }

    juce::CriticalSection lock;
    CurvePoints points;
    std::array<std::array<float, kTableSize + 1>, 2> tables {};
    std::atomic<int> front { 0 };
};
} // namespace mf
