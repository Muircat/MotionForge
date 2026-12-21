#pragma once
#include "Params.h"
#include "ShapeCurve.h"
#include <functional>

namespace mf
{
// Interface the preset recipes use to set things on the processor
struct PresetBuilder
{
    std::function<void (const juce::String&, float)> setParamFn;
    std::function<void (int, int, CurvePoints)> setCurveFn;

    // module param
    void P (int m, const char* id, float v) const { setParamFn (pid (m, id), v); }
    // global param
    void G (const char* id, float v) const { setParamFn (id, v); }
    // module on with a sync rate
    void on (int m, const char* rate) const { P (m, "on", 1); P (m, "rate", (float) syncRateNames().indexOf (rate)); }
    void off (int m) const { P (m, "on", 0); }
    // wave shape by library name, or explicit points
    void C (int m, int b, const char* shape) const { setCurveFn (m, b, curve::makePreset (shape)); }
    void C (int m, int b, CurvePoints pts) const { setCurveFn (m, b, std::move (pts)); }
    void allBands (int m, const char* shape) const { for (int b = 0; b < kMaxBands; ++b) C (m, b, shape); }
};

struct PresetDef
{
    const char* category;
    const char* name;
    std::function<void (const PresetBuilder&)> apply;
};

// Time "unit" indices
namespace tu { enum { Ms = 0, T32, T16, T8, T4, T2, Bar, Cycle, Cycle2 }; }

inline const std::vector<PresetDef>& factoryPresets()
{
    static const std::vector<PresetDef> list = {
        // ------------------------------------------------------------------ Basics
        { "Basics", "Init", [] (const PresetBuilder&) {} },

        // ------------------------------------------------------------------ Pump
        { "Pump", "Classic Pump 1/4", [] (const PresetBuilder& b) { b.on (Volume, "1/4"); b.C (Volume, 0, "Pump"); } },
        { "Pump", "Soft Pump 1/4", [] (const PresetBuilder& b) { b.on (Volume, "1/4"); b.C (Volume, 0, "Pump Soft"); b.P (Volume, "smooth", 4); } },
        { "Pump", "Hard Pump 1/4", [] (const PresetBuilder& b) { b.on (Volume, "1/4"); b.C (Volume, 0, "Pump Hard"); } },
        { "Pump", "Fast Pump 1/8", [] (const PresetBuilder& b) { b.on (Volume, "1/4"); b.C (Volume, 0, "Pump x2"); } },
        { "Pump", "Multiband Pump", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1/4"); b.P (Volume, "bands", 1); b.P (Volume, "xlo", 180); b.P (Volume, "xhi", 3000);
                b.C (Volume, 0, "Pump Hard"); b.C (Volume, 1, "Pump"); b.C (Volume, 2, "Pump Soft"); b.P (Volume, "amt1", 70); b.P (Volume, "amt2", 40);
            } },
        { "Pump", "Bass-Only Duck", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1/4"); b.P (Volume, "bands", 1); b.P (Volume, "xlo", 150); b.P (Volume, "xhi", 2000);
                b.allBands (Volume, "Pump Hard"); b.P (Volume, "amt1", 0); b.P (Volume, "amt2", 0);
            } },
        { "Pump", "Kick Ducker (Sidechain)", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1/4"); b.P (Volume, "mode", ModeAudio); b.C (Volume, 0, "Pump");
                b.G (gid::retrig, 1); b.G (gid::detSrc, 1); b.G (gid::trigThr, -20);
            } },
        { "Pump", "Self Duck (Envelope)", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1/4"); b.P (Volume, "source", 1); b.P (Volume, "atk", 1); b.P (Volume, "rel", 180);
                b.C (Volume, 0, { { 0, 1, 0 }, { 0.55f, 1, 0.5f }, { 1, 0.15f, 0 } });
            } },

        // ------------------------------------------------------------------ Rhythm
        { "Rhythm", "Trance Gate 1/16", [] (const PresetBuilder& b) { b.on (Volume, "1 Bar"); b.C (Volume, 0, "Trance Gate"); b.P (Volume, "smooth", 2); } },
        { "Rhythm", "Dotted Gate", [] (const PresetBuilder& b) { b.on (Volume, "1 Bar"); b.C (Volume, 0, "Dotted Gate"); b.P (Volume, "smooth", 2); } },
        { "Rhythm", "Tremolo 1/8T", [] (const PresetBuilder& b) { b.on (Volume, "1/8 T"); b.C (Volume, 0, "Sine"); b.P (Volume, "depth", 70); } },
        { "Rhythm", "Choppy Steps", [] (const PresetBuilder& b) { b.on (Volume, "1 Bar"); b.C (Volume, 0, "Random Steps"); b.P (Volume, "smooth", 3); } },
        { "Rhythm", "Gated Pan 1/16", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1 Bar"); b.C (Volume, 0, "Gate 1/16"); b.P (Volume, "depth", 80);
                b.on (Pan, "1/8"); b.C (Pan, 0, "Square"); b.P (Pan, "depth", 70); b.P (Pan, "smooth", 3);
            } },

        // ------------------------------------------------------------------ Time
        { "Time", "Half-Time", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/2"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Half-Time"); b.P (Time, "xfade", 12); } },
        { "Time", "Tape Stop (1 Bar)", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1 Bar"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Tape Stop"); b.P (Time, "tone", 60); b.P (Time, "xfade", 15); } },
        { "Time", "Vinyl Brake 1/2", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/2"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Tape Stop"); b.P (Time, "tone", 80); } },
        { "Time", "Tape Start", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/2"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Tape Start"); b.P (Time, "tone", 60); } },
        { "Time", "Stutter 1/16", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/4"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Stutter 4"); b.P (Time, "xfade", 4); } },
        { "Time", "Roll 1/32", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/4"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Stutter 8"); b.P (Time, "xfade", 3); } },
        { "Time", "Stutter Build (1 Bar)", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1 Bar"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Stutter Build"); b.P (Time, "xfade", 3); } },
        { "Time", "Reverse Beat", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/4"); b.P (Time, "unit", tu::Cycle2); b.C (Time, 0, "Saw Up"); b.P (Time, "xfade", 10); b.P (Time, "tone", 0); } },
        { "Time", "Double-Time", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Time, "1/4"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Saw Down"); b.P (Time, "xfade", 10); b.P (Time, "tone", 0); } },
        { "Time", "Tape Wow & Flutter", [] (const PresetBuilder& b)
            {
                b.off (Volume); b.on (Time, "1/2"); b.P (Time, "unit", tu::Ms); b.P (Time, "ms", 7); b.C (Time, 0, "Sine");
                b.P (Time, "tone", 25); b.P (Time, "smooth", 10);
                b.on (Filter, "1 Bar"); b.P (Filter, "type", 0); b.P (Filter, "lo", 6000); b.P (Filter, "hi", 9000); b.P (Filter, "res", 5); b.C (Filter, 0, "Sine");
            } },

        // ------------------------------------------------------------------ Filter
        { "Filter", "Filter Wobble 1/8", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Filter, "1/8"); b.P (Filter, "type", 1); b.P (Filter, "lo", 150); b.P (Filter, "hi", 3000); b.P (Filter, "res", 55); b.C (Filter, 0, "Sine"); } },
        { "Filter", "Growl Wobble 1/8T", [] (const PresetBuilder& b)
            {
                b.off (Volume); b.on (Filter, "1/8 T"); b.P (Filter, "type", 1); b.P (Filter, "lo", 120); b.P (Filter, "hi", 2500); b.P (Filter, "res", 70); b.C (Filter, 0, "Exp Down");
                b.on (Drive, "1/8 T"); b.P (Drive, "type", 0); b.P (Drive, "drive", 18); b.C (Drive, 0, "Flat Top"); b.P (Drive, "mix", 60);
            } },
        { "Filter", "Sweep Up (4 Bars)", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Filter, "4 Bars"); b.P (Filter, "type", 2); b.P (Filter, "lo", 20); b.P (Filter, "hi", 2500); b.P (Filter, "res", 40); b.C (Filter, 0, "Exp Up"); } },
        { "Filter", "Rhythmic Highpass 1/16", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Filter, "1 Bar"); b.P (Filter, "type", 3); b.P (Filter, "lo", 40); b.P (Filter, "hi", 1800); b.P (Filter, "res", 30); b.C (Filter, 0, "Trance Gate"); b.P (Filter, "smooth", 3); } },
        { "Filter", "Envelope Filter (Auto-Wah)", [] (const PresetBuilder& b)
            {
                b.off (Volume); b.on (Filter, "1/4"); b.P (Filter, "source", 1); b.P (Filter, "type", 0); b.P (Filter, "res", 60);
                b.P (Filter, "lo", 200); b.P (Filter, "hi", 6000); b.P (Filter, "atk", 2); b.P (Filter, "rel", 120); b.C (Filter, 0, "Saw Up");
            } },
        { "Filter", "Phaser Sweep", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Liquid, "2 Bars"); b.P (Liquid, "type", 2); b.P (Liquid, "lo", 5); b.P (Liquid, "hi", 85); b.P (Liquid, "fb", 60); b.C (Liquid, 0, "Triangle"); } },
        { "Filter", "Flanger Jet", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Liquid, "2 Bars"); b.P (Liquid, "type", 0); b.P (Liquid, "fb", 80); b.C (Liquid, 0, "Triangle"); } },

        // ------------------------------------------------------------------ Stereo
        { "Stereo", "Stereo Swirl", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Pan, "1 Bar"); b.P (Pan, "depth", 80); b.C (Pan, 0, "Sine");
                b.on (Width, "1/2"); b.P (Width, "min", 60); b.P (Width, "max", 180); b.C (Width, 0, "Triangle");
                b.on (Liquid, "2 Bars"); b.P (Liquid, "type", 1); b.P (Liquid, "mix", 50); b.C (Liquid, 0, "Triangle");
            } },
        { "Stereo", "Auto-Pan 1/8", [] (const PresetBuilder& b) { b.off (Volume); b.on (Pan, "1/4"); b.C (Pan, 0, "Sine"); b.P (Pan, "depth", 85); } },
        { "Stereo", "Width Breathe", [] (const PresetBuilder& b) { b.off (Volume); b.on (Width, "1 Bar"); b.P (Width, "min", 20); b.P (Width, "max", 190); b.C (Width, 0, "Sine"); } },
        { "Stereo", "Wide Chorus", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Liquid, "4 Bars"); b.P (Liquid, "type", 1); b.P (Liquid, "lo", 20); b.P (Liquid, "hi", 60); b.P (Liquid, "fb", 10); b.P (Liquid, "mix", 60); b.C (Liquid, 0, "Sine"); } },

        // ------------------------------------------------------------------ Lo-Fi
        { "Lo-Fi", "Lo-Fi Gate", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1 Bar"); b.C (Volume, 0, "Trance Gate"); b.P (Volume, "smooth", 2);
                b.on (Crush, "2 Bars"); b.P (Crush, "bits", 4); b.P (Crush, "down", 12); b.C (Crush, 0, "Saw Up");
            } },
        { "Lo-Fi", "Bitcrush Swells", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Crush, "1/2"); b.P (Crush, "bits", 3); b.P (Crush, "down", 20); b.C (Crush, 0, "Exp Up"); } },
        { "Lo-Fi", "Drive Swells", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Drive, "1/4"); b.P (Drive, "type", 3); b.P (Drive, "drive", 30); b.C (Drive, 0, "Saw Down"); } },
        { "Lo-Fi", "Fold Pulse 1/16", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Drive, "1 Bar"); b.P (Drive, "type", 2); b.P (Drive, "drive", 20); b.P (Drive, "mix", 70); b.C (Drive, 0, "Gate 1/16"); b.P (Drive, "smooth", 3); } },
        { "Lo-Fi", "Old Radio", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Filter, "2 Bars"); b.P (Filter, "type", 4); b.P (Filter, "lo", 700); b.P (Filter, "hi", 2200); b.P (Filter, "res", 35); b.C (Filter, 0, "Sine");
                b.on (Crush, "1 Bar"); b.P (Crush, "bits", 8); b.P (Crush, "down", 4); b.C (Crush, 0, "Flat Top"); b.P (Crush, "mix", 70);
                b.on (Noise, "1 Bar"); b.P (Noise, "level", -30); b.P (Noise, "color", 30); b.P (Noise, "follow", 60); b.C (Noise, 0, "Flat Top");
            } },

        // ------------------------------------------------------------------ Space
        { "Space", "Reverb Swells", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Reverb, "1/2"); b.P (Reverb, "size", 85); b.C (Reverb, 0, "Saw Up"); } },
        { "Space", "Dub Throws (Offbeat)", [] (const PresetBuilder& b)
            { b.off (Volume); b.on (Reverb, "1/2"); b.P (Reverb, "size", 90); b.P (Reverb, "damp", 55); b.P (Reverb, "level", 3); b.C (Reverb, 0, "Offbeat"); b.P (Reverb, "smooth", 5); } },
        { "Space", "Reverse Swell", [] (const PresetBuilder& b)
            {
                b.on (Volume, "1/2"); b.C (Volume, 0, "Exp Up"); b.P (Volume, "depth", 90);
                b.on (Reverb, "1/2"); b.P (Reverb, "size", 92); b.C (Reverb, 0, "Exp Up"); b.P (Reverb, "level", 4);
            } },

        // ------------------------------------------------------------------ Transition
        { "Transition", "Noise Riser (4 Bars)", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Noise, "4 Bars"); b.P (Noise, "level", -10); b.P (Noise, "color", 40); b.C (Noise, 0, "Exp Up");
                b.on (Filter, "4 Bars"); b.P (Filter, "type", 2); b.P (Filter, "lo", 20); b.P (Filter, "hi", 1500); b.C (Filter, 0, "Exp Up");
            } },
        { "Transition", "Build-Up (8 Bars)", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Filter, "8 Bars"); b.P (Filter, "type", 3); b.P (Filter, "lo", 20); b.P (Filter, "hi", 1200); b.P (Filter, "res", 45); b.C (Filter, 0, "Exp Up");
                b.on (Noise, "8 Bars"); b.P (Noise, "level", -14); b.P (Noise, "color", 50); b.C (Noise, 0, "Exp Up");
                b.on (Reverb, "8 Bars"); b.P (Reverb, "size", 80); b.C (Reverb, 0, "Exp Up");
            } },
        { "Transition", "Downlifter (2 Bars)", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Filter, "2 Bars"); b.P (Filter, "type", 1); b.P (Filter, "lo", 120); b.P (Filter, "hi", 18000); b.C (Filter, 0, "Exp Down");
                b.on (Time, "2 Bars"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Tape Stop"); b.P (Time, "tone", 50);
            } },
        { "Transition", "Stutter Drop (1 Bar)", [] (const PresetBuilder& b)
            {
                b.off (Volume);
                b.on (Time, "1 Bar"); b.P (Time, "unit", tu::Cycle); b.C (Time, 0, "Stutter Build"); b.P (Time, "xfade", 3);
                b.on (Filter, "1 Bar"); b.P (Filter, "type", 2); b.P (Filter, "lo", 20); b.P (Filter, "hi", 800);
                b.C (Filter, 0, { { 0, 0, 0 }, { 0.5f, 0, 0.5f }, { 1, 1, 0 } });
            } },
    };
    return list;
}
} // namespace mf
