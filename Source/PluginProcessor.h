#pragma once
#include "ShaperDsp.h"
#include "ShapeCurve.h"
#include "Presets.h"

namespace mf
{
struct Slot
{
    int type = 0;
    std::unique_ptr<ShaperDsp> dsp[kMaxBands];
    ShapeCurve curves[kMaxBands];

    juce::dsp::LinkwitzRileyFilter<float> split1, split2, apHi;
    juce::AudioBuffer<float> band, raw; // band b uses channels 2b, 2b+1

    float modSm[kMaxBands] {};
    float env = 0;
    double hzPhase = 0, trigPhase = 1.0;
    bool trigRunning = false;
    juce::LinearSmoothedValue<float> wet;

    // parameter pointers
    std::atomic<float>* on {}, *mix {}, *mode {}, *rate {}, *hz {}, *phase {}, *smooth {}, *source {},
        *atk {}, *rel {}, *egain {}, *bands {}, *xlo {}, *xhi {};
    std::atomic<float>* amt[kMaxBands] {};
    std::atomic<float>* sp[kNumSpecific] {};

    // visual feedback (written by audio thread, read by UI)
    std::array<std::atomic<float>, kScopeBins> scopeIn {}, scopeOut {};
    int lastBin = -1;
    std::atomic<float> xNow { 0 }, modNow[kMaxBands] {};
    std::atomic<bool> active { false };

    std::vector<float> ph, envX, mod;
};

class Processor : public juce::AudioProcessor
{
public:
    Processor();
    ~Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MotionForge"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return currentProgram; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- API for the editor ----
    juce::AudioProcessorValueTreeState apvts;
    Slot& slot (int i) { return slots[(size_t) i]; }
    CurvePoints getCurve (int s, int b) const { return slots[(size_t) s].curves[b].getPoints(); }
    void setCurve (int s, int b, CurvePoints p) { slots[(size_t) s].curves[b].setPoints (std::move (p)); }
    int orderAt (int pos) const { return order[(size_t) pos].load(); }
    void moveModule (int pos, int delta);
    int numBands (int s) const { return slots[(size_t) s].bands->load() > 0.5f ? 3 : 1; }
    std::atomic<int> curveEditCounter { 0 }; // bumped when curves change from outside the editor

    static juce::StringArray factoryPresetNames();
    void setParam (const juce::String& id, float value);
    std::unique_ptr<juce::XmlElement> createStateXml();
    void loadStateXml (const juce::XmlElement& xml);
    juce::String presetName { "Init" };
    void randomizeModule (int slot);

private:
    void processChunk (float* L, float* R, const float* scL, const float* scR, int n,
                       const std::vector<int>& noteTrigs, double ppqStart, bool ppqValid, double bpm);
    void processSlot (Slot& s, float* L, float* R, int n, double ppqStart, double bpm,
                      const uint8_t* trig, const float* det);
    void resetToDefaults();
    void applyPreset (int index);

    std::array<Slot, kNumModules> slots;
    std::array<std::atomic<int>, kNumModules> order;

    static constexpr int kChunk = 256;
    juce::AudioBuffer<float> work, dry, side;
    std::vector<float> det;
    std::vector<uint8_t> trig;
    std::vector<int> midiTrigs;
    float detFast = 0, detSlow = 0;
    int holdoff = 0;
    bool armed = true;
    double internalPpq = 0;
    double sr = 44100;
    juce::LinearSmoothedValue<float> inG, outG, gMix;
    int currentProgram = 0;

    std::atomic<float>* pIn {}, *pOut {}, *pMix {}, *pThr {}, *pDet {}, *pRetrig {}, *pClip {};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Processor)
};
} // namespace mf
