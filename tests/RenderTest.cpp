// Offline test: renders audio through every preset and an "everything on" stress setting,
// checks output is finite and sane, round-trips state, and snapshots the editor to PNG.
#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace mf;

static void fillTestSignal (juce::AudioBuffer<float>& b, int64_t& t, double sr)
{
    for (int i = 0; i < b.getNumSamples(); ++i, ++t)
    {
        const double sec = (double) t / sr;
        const double beat = std::fmod (sec * 2.0, 1.0); // 120 bpm kick
        const float kick = (float) (std::sin (2 * juce::MathConstants<double>::pi * 55 * sec) * std::exp (-beat * 18.0));
        const float pad = 0.2f * (float) std::sin (2 * juce::MathConstants<double>::pi * 220 * sec)
                        + 0.1f * (float) std::sin (2 * juce::MathConstants<double>::pi * 331 * sec);
        b.setSample (0, i, 0.6f * kick + pad);
        b.setSample (1, i, 0.6f * kick + pad * 0.8f);
    }
}

static bool render (Processor& p, double seconds, const char* label, bool midi = false)
{
    const double sr = 48000; const int bs = 480;
    juce::AudioBuffer<float> buf (4, bs); // main stereo + sidechain stereo
    juce::MidiBuffer mb;
    int64_t t = 0;
    double sumSq = 0; float peak = 0; long count = 0; bool ok = true;
    const int blocks = (int) (seconds * sr / bs);
    for (int k = 0; k < blocks; ++k)
    {
        juce::AudioBuffer<float> main (buf.getArrayOfWritePointers(), 2, bs);
        fillTestSignal (main, t, sr);
        buf.copyFrom (2, 0, buf, 0, 0, bs); buf.copyFrom (3, 0, buf, 1, 0, bs);
        mb.clear();
        if (midi && k % 25 == 0) mb.addEvent (juce::MidiMessage::noteOn (1, 36, 1.0f), 10);
        p.processBlock (buf, mb);
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < bs; ++i)
            {
                const float v = buf.getSample (c, i);
                if (! std::isfinite (v)) ok = false;
                sumSq += (double) v * v; peak = juce::jmax (peak, std::abs (v)); ++count;
            }
    }
    const double rms = std::sqrt (sumSq / (double) juce::jmax (1L, count));
    std::printf ("  %-28s rms %.4f  peak %.3f  %s\n", label, rms, peak, ok && peak < 20.0f && rms > 1e-4 ? "OK" : "FAIL");
    return ok && peak < 20.0f && rms > 1e-4;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::String outDir = argc > 1 ? juce::String (argv[1]) : juce::String ("/tmp");
    bool allOk = true;

    auto p = std::make_unique<Processor>();
    juce::AudioProcessor::BusesLayout layout;
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.inputBuses.add (juce::AudioChannelSet::stereo());
    layout.outputBuses.add (juce::AudioChannelSet::stereo());
    std::printf ("sidechain layout accepted: %d\n", (int) p->setBusesLayout (layout));
    p->setRateAndBufferSizeDetails (48000, 480);
    p->prepareToPlay (48000, 480);

    std::printf ("Presets:\n");
    for (int i = 0; i < p->getNumPrograms(); ++i)
    {
        p->setCurrentProgram (i);
        allOk &= render (*p, 4.0, p->getProgramName (i).toRawUTF8());
    }

    std::printf ("Stress (all 10 modules, 3 bands, random shapes, all modes):\n");
    p->setCurrentProgram (0);
    juce::Random rnd (42);
    for (int m = 0; m < kNumModules; ++m)
    {
        auto set = [&] (const char* id, float v)
        {
            auto* prm = dynamic_cast<juce::RangedAudioParameter*> (p->apvts.getParameter (pid (m, id)));
            prm->setValueNotifyingHost (prm->convertTo0to1 (v));
        };
        set ("on", 1); set ("bands", 1); set ("mix", 70);
        set ("mode", (float) (m % 4)); set ("source", (float) (m % 3 == 0));
        for (int b = 0; b < kMaxBands; ++b) p->setCurve (m, b, curve::makePreset ("Random Smooth"));
    }
    allOk &= render (*p, 6.0, "everything on", true);

    // reorder + state round trip
    p->moveModule (0, 5);
    juce::MemoryBlock state;
    p->getStateInformation (state);
    auto p2 = std::make_unique<Processor>();
    p2->setStateInformation (state.getData(), (int) state.getSize());
    const bool sameCurve = curve::toString (p->getCurve (3, 2)) == curve::toString (p2->getCurve (3, 2));
    const bool sameOrder = p->orderAt (5) == p2->orderAt (5);
    const bool sameParam = p->apvts.getRawParameterValue ("m4_on")->load() == p2->apvts.getRawParameterValue ("m4_on")->load();
    std::printf ("State round-trip: curves %s, order %s, params %s\n", sameCurve ? "OK" : "FAIL", sameOrder ? "OK" : "FAIL", sameParam ? "OK" : "FAIL");
    allOk &= sameCurve && sameOrder && sameParam;

    // UI snapshots
    {
        p->setCurrentProgram (2); // multiband pump
        render (*p, 2.0, "pre-snapshot audio");
        std::unique_ptr<juce::AudioProcessorEditor> ed (p->createEditor());
        ed->setSize (1140, 720);
        auto shot = [&] (const juce::String& name)
        {
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
            juce::File f (outDir + "/" + name + ".png");
            f.deleteFile();
            juce::FileOutputStream os (f);
            juce::PNGImageFormat().writeImageToStream (img, os);
            std::printf ("wrote %s\n", f.getFullPathName().toRawUTF8());
        };
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        shot ("ui_volume_multiband");
        p->setCurrentProgram (5);
        render (*p, 2.0, "pre-snapshot audio");
        if (auto* e = dynamic_cast<Editor*> (ed.get())) juce::ignoreUnused (e);
        juce::MessageManager::getInstance()->runDispatchLoopUntil (300);
        shot ("ui_after_filter_preset");
    }

    std::printf ("\n%s\n", allOk ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return allOk ? 0 : 1;
}
