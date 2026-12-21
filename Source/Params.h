#pragma once
#include "Common.h"
#include <map>

namespace mf
{
// ---------------------------------------------------------------------------------------------
// Module ("shaper") types. Every module is an effect whose main control is driven by a
// user-drawn wave (LFO), or by an envelope follower mapped through the same wave.
// ---------------------------------------------------------------------------------------------
enum ModuleType
{
    Volume = 0, Filter, Pan, Width, Time, Noise, Crush, Drive, Liquid, Reverb,
    kNumModules
};

constexpr int kMaxBands    = 3;
constexpr int kNumSpecific = 4;
constexpr int kScopeBins   = 256;

inline const char* moduleName (int t)
{
    static const char* n[] = { "Volume", "Filter", "Pan", "Width", "Time",
                               "Noise", "Crush", "Drive", "Liquid", "Reverb" };
    return n[t];
}

inline const char* moduleBlurb (int t)
{
    static const char* n[] = {
        "Wave = gain. Pumping, gating, sidechain ducking.",
        "Wave = cutoff. Wobbles, sweeps, rhythmic filtering.",
        "Wave = pan position. Auto-pan and stereo movement.",
        "Wave = stereo width. Mono-to-wide motion.",
        "Wave = time offset. Tape stops, half-time, stutters.",
        "Wave = noise level. Risers, texture, vinyl air.",
        "Wave = crush amount. Bit depth + sample-rate reduction.",
        "Wave = drive amount. Saturation and distortion swells.",
        "Wave = centre. Flanger, chorus and phaser sweeps.",
        "Wave = reverb send. Swells, throws and dub tails."
    };
    return n[t];
}

inline juce::Colour moduleColour (int t)
{
    static const juce::uint32 c[] = { 0xff4fc3f7, 0xffffb74d, 0xff81c784, 0xffba68c8, 0xffe57373,
                                      0xffa1887f, 0xfff06292, 0xffff8a65, 0xff4dd0e1, 0xff9575cd };
    return juce::Colour (c[t]);
}

// ---------------------------------------------------------------------------------------------
// Module-specific parameters (up to 4 per module)
// ---------------------------------------------------------------------------------------------
struct SpecParam
{
    const char* id;
    const char* name;
    float min, max, def, centre; // centre < 0 => linear
    const char* unit;
    std::vector<const char*> choices; // non-empty => choice parameter
};

inline const std::vector<SpecParam>& specificParams (int t)
{
    static const std::vector<SpecParam> table[kNumModules] = {
        // Volume
        { { "depth", "Depth", 0, 100, 100, -1, "%", {} } },
        // Filter
        { { "type", "Type", 0, 6, 0, -1, "", { "LP 12", "LP 24", "HP 12", "HP 24", "Band", "Notch", "Peak" } },
          { "lo", "Low", 20, 20000, 150, 1000, "Hz", {} },
          { "hi", "High", 20, 20000, 8000, 1000, "Hz", {} },
          { "res", "Reso", 0, 100, 30, -1, "%", {} } },
        // Pan
        { { "depth", "Depth", 0, 100, 100, -1, "%", {} } },
        // Width
        { { "min", "Min", 0, 200, 0, -1, "%", {} },
          { "max", "Max", 0, 200, 200, -1, "%", {} } },
        // Time
        { { "unit", "Range", 0, 8, 7, -1, "", { "ms", "1/32", "1/16", "1/8", "1/4", "1/2", "1 Bar", "Cycle", "2x Cycle" } },
          { "ms", "Range ms", 1, 4000, 250, 250, "ms", {} },
          { "xfade", "Crossfade", 0.5f, 50, 8, 8, "ms", {} },
          { "tone", "Tape Tone", 0, 100, 30, -1, "%", {} } },
        // Noise
        { { "level", "Level", -60, 6, -12, -1, "dB", {} },
          { "color", "Color", -100, 100, 0, -1, "%", {} },
          { "follow", "Follow", 0, 100, 0, -1, "%", {} },
          { "width", "Stereo", 0, 100, 100, -1, "%", {} } },
        // Crush
        { { "bits", "Bits", 1, 16, 4, -1, "bit", {} },
          { "down", "Downsample", 1, 64, 8, 8, "x", {} },
          { "treble", "Treble Tame", 0, 100, 30, -1, "%", {} } },
        // Drive
        { { "type", "Type", 0, 4, 0, -1, "", { "Soft", "Hard", "Fold", "Tube", "Rectify" } },
          { "drive", "Drive", 0, 48, 24, -1, "dB", {} },
          { "tone", "Tone", -100, 100, 0, -1, "%", {} },
          { "out", "Output", -24, 12, 0, -1, "dB", {} } },
        // Liquid
        { { "type", "Type", 0, 2, 0, -1, "", { "Flanger", "Chorus", "Phaser" } },
          { "lo", "Centre Lo", 0, 100, 10, -1, "%", {} },
          { "hi", "Centre Hi", 0, 100, 80, -1, "%", {} },
          { "fb", "Feedback", -95, 95, 50, -1, "%", {} } },
        // Reverb
        { { "size", "Size", 0, 100, 70, -1, "%", {} },
          { "damp", "Damping", 0, 100, 40, -1, "%", {} },
          { "width", "Width", 0, 100, 100, -1, "%", {} },
          { "level", "Level", -24, 6, 0, -1, "dB", {} } },
    };
    return table[t];
}

// ---------------------------------------------------------------------------------------------
// Tempo-synced rates
// ---------------------------------------------------------------------------------------------
struct SyncRate { const char* name; double beats; };

inline const std::vector<SyncRate>& syncRates()
{
    static const std::vector<SyncRate> r = {
        { "8 Bars", 32.0 }, { "4 Bars", 16.0 }, { "2 Bars", 8.0 }, { "1 Bar", 4.0 },
        { "1/2 D", 3.0 },   { "1/2", 2.0 },     { "1/2 T", 4.0 / 3.0 },
        { "1/4 D", 1.5 },   { "1/4", 1.0 },     { "1/4 T", 2.0 / 3.0 },
        { "1/8 D", 0.75 },  { "1/8", 0.5 },     { "1/8 T", 1.0 / 3.0 },
        { "1/16 D", 0.375 },{ "1/16", 0.25 },   { "1/16 T", 1.0 / 6.0 },
        { "1/32", 0.125 },  { "1/32 T", 1.0 / 12.0 }
    };
    return r;
}
constexpr int kDefaultRateIndex = 8; // 1/4

inline juce::StringArray syncRateNames()
{
    juce::StringArray s;
    for (auto& r : syncRates()) s.add (r.name);
    return s;
}

// Range choices for Time module's "unit" param (index 0 = ms; 7/8 = relative to the wave's cycle)
inline double timeUnitBeats (int idx, double cycleBeats)
{
    static const double b[] = { 0.0, 0.125, 0.25, 0.5, 1.0, 2.0, 4.0 };
    if (idx == 7) return cycleBeats;
    if (idx == 8) return 2.0 * cycleBeats;
    return b[juce::jlimit (0, 6, idx)];
}

// ---------------------------------------------------------------------------------------------
// Parameter IDs
// ---------------------------------------------------------------------------------------------
inline juce::String pid (int slot, const char* s) { return "m" + juce::String (slot) + "_" + s; }
inline juce::String spid (int slot, int i)        { return pid (slot, specificParams (slot)[(size_t) i].id); }

namespace gid
{
    static constexpr const char* in      = "in";
    static constexpr const char* out     = "out";
    static constexpr const char* mix     = "mix";
    static constexpr const char* trigThr = "trigThr";
    static constexpr const char* detSrc  = "detSrc";
    static constexpr const char* retrig  = "retrig";
    static constexpr const char* clip    = "clip";
}

enum RateMode { ModeSync = 0, ModeHz, ModeMidi, ModeAudio };
enum SourceMode { SourceLfo = 0, SourceEnv };

// Short help text shown when hovering a control
inline juce::String tipFor (int module, const juce::String& id)
{
    static const std::map<juce::String, juce::String> generic = {
        { "mode", "Sync: follows DAW tempo. Hz: free-running. MIDI Trig: a note restarts the wave. Audio Trig: a hit restarts the wave." },
        { "rate", "How long one pass of the wave lasts, in musical time." },
        { "hz", "Wave speed in cycles per second." },
        { "phase", "Shifts the wave in time. 50% = start halfway through." },
        { "smooth", "Rounds off sharp edges in the wave to avoid clicks. Higher = softer." },
        { "source", "LFO Wave: the wave plays over time. Envelope: the wave maps input loudness (left = quiet, right = loud) to the effect." },
        { "atk", "Envelope: how fast it reacts to rising level." },
        { "rel", "Envelope: how fast it falls back." },
        { "egain", "Envelope: boosts the detected level (moves it right on the wave)." },
        { "bands", "Split into Low/Mid/High, each with its own wave." },
        { "xlo", "Low/Mid crossover frequency." },
        { "xhi", "Mid/High crossover frequency." },
        { "amt0", "How much this module affects the band (or the whole signal in 1-band mode)." },
        { "amt1", "How much this module affects the mid band." },
        { "amt2", "How much this module affects the high band." },
        { "mix", "Blend between dry and processed signal for this module." },
    };
    if (auto it = generic.find (id); it != generic.end()) return it->second;
    static const std::map<juce::String, juce::String> spec = {
        { "0depth", "How far the volume dips at the bottom of the wave." },
        { "1type", "Filter shape." }, { "1lo", "Cutoff at the bottom of the wave." }, { "1hi", "Cutoff at the top of the wave." }, { "1res", "Resonance: a peak at the cutoff." },
        { "2depth", "How far left/right the wave pans." },
        { "3min", "Stereo width at the bottom of the wave (0% = mono)." }, { "3max", "Stereo width at the top of the wave." },
        { "4unit", "What the top of the wave means. Cycle = one full wave length (easiest: stutters and half-time stay in time). 2x Cycle lets a saw play audio backwards." },
        { "4ms", "Range in milliseconds when Range = ms. Small values give tape wobble and vibrato." },
        { "4xfade", "Crossfade used whenever the wave jumps, which removes clicks on stutters and loops. Longer = smoother." },
        { "4tone", "Darkens the sound as playback slows, like real tape." },
        { "5level", "Noise level at the top of the wave." }, { "5color", "Dark (left) to bright (right) noise." }, { "5follow", "Noise follows the loudness of the input." }, { "5width", "Stereo spread of the noise." },
        { "6bits", "Bit depth at full crush." }, { "6down", "Sample-rate reduction at full crush." }, { "6treble", "Smooths the harsh fizz as the crush increases." },
        { "7type", "Distortion character." }, { "7drive", "Drive at the top of the wave." }, { "7tone", "Darker (left) or brighter (right)." }, { "7out", "Output level after drive." },
        { "8type", "Effect type." }, { "8lo", "Sweep position at the bottom of the wave." }, { "8hi", "Sweep position at the top of the wave." }, { "8fb", "Feedback: more intense, metallic sound." },
        { "9size", "Room size." }, { "9damp", "Damping: darker tail." }, { "9width", "Stereo width of the tail." }, { "9level", "Reverb return level." },
    };
    if (auto it = spec.find (juce::String (module) + id); it != spec.end()) return it->second;
    return {};
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = [] (float v, int) { return String (v, 0) + " %"; };

    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { gid::in, 1 }, "Input", NormalisableRange<float> (-24.f, 24.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { gid::out, 1 }, "Output", NormalisableRange<float> (-24.f, 24.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { gid::mix, 1 }, "Global Mix", NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { gid::trigThr, 1 }, "Trigger Threshold", NormalisableRange<float> (-60.f, 0.f, 0.1f), -24.f, AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { gid::detSrc, 1 }, "Detector Source", StringArray { "Main Input", "Sidechain" }, 0));
    layout.add (std::make_unique<AudioParameterChoice> (ParameterID { gid::retrig, 1 }, "Trigger Mode", StringArray { "Loop", "One-shot" }, 0));
    layout.add (std::make_unique<AudioParameterBool> (ParameterID { gid::clip, 1 }, "Soft Clip", true));

    for (int m = 0; m < kNumModules; ++m)
    {
        const String nm (moduleName (m));
        auto group = std::make_unique<AudioProcessorParameterGroup> ("grp" + String (m), nm, " | ");

        group->addChild (std::make_unique<AudioParameterBool> (ParameterID { pid (m, "on"), 1 }, nm + " On", m == Volume));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "mix"), 1 }, nm + " Mix", NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (m, "mode"), 1 }, nm + " Rate Mode", StringArray { "Sync", "Hz", "MIDI Trig", "Audio Trig" }, 0));
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (m, "rate"), 1 }, nm + " Rate", syncRateNames(), kDefaultRateIndex));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "hz"), 1 }, nm + " Rate Hz", NormalisableRange<float> (0.01f, 30.f, 0.001f, 0.3f), 1.f, AudioParameterFloatAttributes().withLabel ("Hz")));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "phase"), 1 }, nm + " Phase", NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "smooth"), 1 }, nm + " Smooth", NormalisableRange<float> (0.f, 100.f, 0.01f, 0.4f), 1.5f, AudioParameterFloatAttributes().withLabel ("ms")));
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (m, "source"), 1 }, nm + " Source", StringArray { "LFO Wave", "Envelope" }, 0));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "atk"), 1 }, nm + " Env Attack", NormalisableRange<float> (0.1f, 200.f, 0.01f, 0.4f), 5.f, AudioParameterFloatAttributes().withLabel ("ms")));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "rel"), 1 }, nm + " Env Release", NormalisableRange<float> (5.f, 2000.f, 0.1f, 0.4f), 150.f, AudioParameterFloatAttributes().withLabel ("ms")));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "egain"), 1 }, nm + " Env Gain", NormalisableRange<float> (-24.f, 24.f, 0.01f), 0.f, AudioParameterFloatAttributes().withLabel ("dB")));
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { pid (m, "bands"), 1 }, nm + " Bands", StringArray { "1 Band", "3 Bands" }, 0));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "xlo"), 1 }, nm + " Crossover Low", NormalisableRange<float> (40.f, 2000.f, 0.1f, 0.4f), 200.f, AudioParameterFloatAttributes().withLabel ("Hz")));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, "xhi"), 1 }, nm + " Crossover High", NormalisableRange<float> (500.f, 15000.f, 1.f, 0.4f), 2500.f, AudioParameterFloatAttributes().withLabel ("Hz")));
        for (int b = 0; b < kMaxBands; ++b)
        {
            static const char* bn[] = { "Low", "Mid", "High" };
            group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { pid (m, ("amt" + String (b)).toRawUTF8()), 1 }, nm + " " + bn[b] + " Amount", NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, AudioParameterFloatAttributes().withStringFromValueFunction (pct)));
        }

        const auto& sp = specificParams (m);
        for (size_t i = 0; i < sp.size(); ++i)
        {
            const auto& s = sp[i];
            const String id = pid (m, s.id);
            if (! s.choices.empty())
            {
                StringArray ch;
                for (auto* c : s.choices) ch.add (c);
                group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, nm + " " + s.name, ch, (int) s.def));
            }
            else
            {
                NormalisableRange<float> r (s.min, s.max, 0.f);
                if (s.centre > 0) r.setSkewForCentre (s.centre);
                const int decimals = (s.max - s.min) >= 100.0f ? 0 : 1;
                const String unit (s.unit);
                auto fmt = [decimals, unit] (float v, int) { return String (v, decimals) + (unit.isNotEmpty() ? " " + unit : String()); };
                group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, nm + " " + s.name, r, s.def,
                                                                        AudioParameterFloatAttributes().withLabel (s.unit).withStringFromValueFunction (fmt)));
            }
        }
        layout.add (std::move (group));
    }
    return layout;
}
} // namespace mf
