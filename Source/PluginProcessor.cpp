#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace mf
{
Processor::Processor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)
                          .withInput ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    pIn = apvts.getRawParameterValue (gid::in);
    pOut = apvts.getRawParameterValue (gid::out);
    pMix = apvts.getRawParameterValue (gid::mix);
    pThr = apvts.getRawParameterValue (gid::trigThr);
    pDet = apvts.getRawParameterValue (gid::detSrc);
    pRetrig = apvts.getRawParameterValue (gid::retrig);
    pClip = apvts.getRawParameterValue (gid::clip);

    for (int m = 0; m < kNumModules; ++m)
    {
        auto& s = slots[(size_t) m];
        s.type = m;
        order[(size_t) m].store (m);
        for (int b = 0; b < kMaxBands; ++b)
        {
            s.dsp[b] = createDsp (m);
            s.curves[b].setPoints (curve::makePreset (defaultShapeFor (m)));
        }
        auto get = [&] (const char* id) { return apvts.getRawParameterValue (pid (m, id)); };
        s.on = get ("on"); s.mix = get ("mix"); s.mode = get ("mode"); s.rate = get ("rate");
        s.hz = get ("hz"); s.phase = get ("phase"); s.smooth = get ("smooth"); s.source = get ("source");
        s.atk = get ("atk"); s.rel = get ("rel"); s.egain = get ("egain"); s.bands = get ("bands");
        s.xlo = get ("xlo"); s.xhi = get ("xhi");
        for (int b = 0; b < kMaxBands; ++b) s.amt[b] = get (("amt" + juce::String (b)).toRawUTF8());
        const auto& sp = specificParams (m);
        for (size_t i = 0; i < sp.size(); ++i) s.sp[i] = get (sp[i].id);
    }
}

bool Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    if (in != out) return false;
    if (layouts.inputBuses.size() > 1)
    {
        const auto sc = layouts.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::mono() && sc != juce::AudioChannelSet::stereo())
            return false;
    }
    return true;
}

void Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    work.setSize (2, kChunk);
    dry.setSize (2, kChunk);
    side.setSize (2, kChunk);
    det.assign (kChunk, 0.0f);
    trig.assign (kChunk, 0);
    midiTrigs.clear();
    midiTrigs.reserve (1024);

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) kChunk, 2 };
    for (auto& s : slots)
    {
        for (auto& d : s.dsp) { d->prepare (sampleRate, kChunk); d->reset(); }
        s.split1.prepare (spec); s.split1.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        s.split2.prepare (spec); s.split2.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        s.apHi.prepare (spec);   s.apHi.setType (juce::dsp::LinkwitzRileyFilterType::allpass);
        s.band.setSize (2 * kMaxBands, kChunk);
        s.raw.setSize (2 * kMaxBands, kChunk);
        s.ph.assign (kChunk, 0.0f); s.envX.assign (kChunk, 0.0f); s.mod.assign (kChunk, 0.0f);
        s.wet.reset (sampleRate, 0.02);
        s.wet.setCurrentAndTargetValue (s.on->load() > 0.5f ? s.mix->load() * 0.01f : 0.0f);
        s.env = 0; s.hzPhase = 0; s.trigPhase = 1.0;
        for (auto& m : s.modSm) m = 0;
    }
    inG.reset (sampleRate, 0.02);  inG.setCurrentAndTargetValue (dsp::dbToGain (pIn->load()));
    outG.reset (sampleRate, 0.02); outG.setCurrentAndTargetValue (dsp::dbToGain (pOut->load()));
    gMix.reset (sampleRate, 0.02); gMix.setCurrentAndTargetValue (pMix->load() * 0.01f);
    detFast = detSlow = 0; holdoff = 0; armed = true;
}

void Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    auto mainBuf = getBusBuffer (buffer, true, 0);
    const int nch = mainBuf.getNumChannels();
    if (nch == 0 || total == 0) return;

    const float* scPtr[2] = { nullptr, nullptr };
    if (getBusCount (true) > 1 && getBus (true, 1)->isEnabled())
    {
        auto scBuf = getBusBuffer (buffer, true, 1);
        if (scBuf.getNumChannels() > 0)
        {
            scPtr[0] = scBuf.getReadPointer (0);
            scPtr[1] = scBuf.getReadPointer (juce::jmin (1, scBuf.getNumChannels() - 1));
        }
    }

    double bpm = 120.0, ppq = 0.0;
    bool ppqValid = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = juce::jlimit (20.0, 999.0, *b);
            if (pos->getIsPlaying())
                if (auto p = pos->getPpqPosition()) { ppq = *p; ppqValid = true; }
        }
    }
    const double bps = bpm / 60.0 / sr;


    for (int start = 0; start < total; start += kChunk)
    {
        const int n = juce::jmin (kChunk, total - start);
        float* L = work.getWritePointer (0);
        float* R = work.getWritePointer (1);
        juce::FloatVectorOperations::copy (L, mainBuf.getReadPointer (0, start), n);
        juce::FloatVectorOperations::copy (R, mainBuf.getReadPointer (juce::jmin (1, nch - 1), start), n);

        midiTrigs.clear();
        for (const auto meta : midi)
        {
            const auto msg = meta.getMessage();
            if (msg.isNoteOn() && meta.samplePosition >= start && meta.samplePosition < start + n
                && midiTrigs.size() < midiTrigs.capacity())
                midiTrigs.push_back (meta.samplePosition - start);
        }

        const double chunkPpq = ppqValid ? ppq + start * bps : internalPpq;
        processChunk (L, R,
                      scPtr[0] ? scPtr[0] + start : nullptr,
                      scPtr[1] ? scPtr[1] + start : nullptr,
                      n, midiTrigs, chunkPpq, ppqValid, bpm);
        internalPpq = chunkPpq + n * bps;

        if (nch == 1)
        {
            auto* o = mainBuf.getWritePointer (0, start);
            for (int i = 0; i < n; ++i) o[i] = 0.5f * (L[i] + R[i]);
        }
        else
        {
            juce::FloatVectorOperations::copy (mainBuf.getWritePointer (0, start), L, n);
            juce::FloatVectorOperations::copy (mainBuf.getWritePointer (1, start), R, n);
        }
    }

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        if (c >= nch) buffer.clear (c, 0, total);
    midi.clear();
}

void Processor::processChunk (float* L, float* R, const float* scL, const float* scR, int n,
                              const std::vector<int>& noteTrigs, double ppqStart, bool, double bpm)
{
    // ---- input gain ----
    inG.setTargetValue (dsp::dbToGain (pIn->load()));
    for (int i = 0; i < n; ++i) { const float g = inG.getNextValue(); L[i] *= g; R[i] *= g; }

    juce::FloatVectorOperations::copy (dry.getWritePointer (0), L, n);
    juce::FloatVectorOperations::copy (dry.getWritePointer (1), R, n);

    // ---- detector: envelope source + transient trigger ----
    const bool useSc = pDet->load() > 0.5f && scL != nullptr;
    const float thr = dsp::dbToGain (pThr->load());
    const float aFastUp = dsp::OnePole::coef (1.0f / 0.0004f / juce::MathConstants<float>::twoPi, sr);
    const float aFastDn = dsp::OnePole::coef (12.0f, sr);
    const float aSlowUp = dsp::OnePole::coef (8.0f, sr);
    const float aSlowDn = dsp::OnePole::coef (1.5f, sr);
    const int holdSamples = (int) (0.06 * sr);
    for (int i = 0; i < n; ++i)
    {
        const float x = useSc ? juce::jmax (std::abs (scL[i]), std::abs (scR[i]))
                              : juce::jmax (std::abs (L[i]), std::abs (R[i]));
        det[(size_t) i] = x;
        detFast += (x > detFast ? aFastUp : aFastDn) * (x - detFast);
        detSlow += (x > detSlow ? aSlowUp : aSlowDn) * (x - detSlow);
        uint8_t t = 0;
        if (holdoff > 0) --holdoff;
        if (armed && holdoff == 0 && detFast > thr && detFast > detSlow * 1.4f)
        {
            t |= 1; armed = false; holdoff = holdSamples;
        }
        if (! armed && (detFast < thr * 0.6f || detFast < detSlow * 1.05f)) armed = true;
        trig[(size_t) i] = t;
    }
    for (int p : noteTrigs) trig[(size_t) p] |= 2;

    // ---- module chain ----
    for (int pos = 0; pos < kNumModules; ++pos)
        processSlot (slots[(size_t) order[(size_t) pos].load()], L, R, n, ppqStart, bpm, trig.data(), det.data());

    // ---- global mix + output ----
    gMix.setTargetValue (pMix->load() * 0.01f);
    outG.setTargetValue (dsp::dbToGain (pOut->load()));
    const float* dL = dry.getReadPointer (0);
    const float* dR = dry.getReadPointer (1);
    const bool clip = pClip->load() > 0.5f;
    auto soft = [] (float x)
    {
        // transparent below -1 dBFS, smooth knee into a 0 dBFS ceiling
        constexpr float t = 0.89f;
        const float a = std::abs (x);
        if (a <= t) return x;
        const float y = t + (1.0f - t) * std::tanh ((a - t) / (1.0f - t));
        return x < 0 ? -y : y;
    };
    for (int i = 0; i < n; ++i)
    {
        const float m = gMix.getNextValue(), g = outG.getNextValue();
        L[i] = (dL[i] + m * (L[i] - dL[i])) * g;
        R[i] = (dR[i] + m * (R[i] - dR[i])) * g;
        if (clip) { L[i] = soft (L[i]); R[i] = soft (R[i]); }
    }
}

void Processor::processSlot (Slot& s, float* L, float* R, int n, double ppqStart, double bpm,
                             const uint8_t* trigs, const float* detSig)
{
    const bool on = s.on->load() > 0.5f;
    s.wet.setTargetValue (on ? s.mix->load() * 0.01f : 0.0f);

    // ---- LFO phase ----
    const int mode = (int) s.mode->load();
    const double lenBeats = syncRates()[(size_t) juce::jlimit (0, (int) syncRates().size() - 1, (int) s.rate->load())].beats;
    const double off = s.phase->load() * 0.01;
    const double bps = bpm / 60.0 / sr;
    const bool oneShot = pRetrig->load() > 0.5f;
    const uint8_t trigBit = mode == ModeMidi ? 2 : 1;
    const double hzInc = s.hz->load() / sr;

    for (int i = 0; i < n; ++i)
    {
        double p = 0;
        switch (mode)
        {
            case ModeSync: p = (ppqStart + i * bps) / lenBeats + off; break;
            case ModeHz:   s.hzPhase += hzInc; if (s.hzPhase >= 1.0) s.hzPhase -= 1.0; p = s.hzPhase + off; break;
            default:
            {
                if (trigs[i] & trigBit) { s.trigPhase = 0.0; s.trigRunning = true; }
                if (oneShot && s.trigPhase >= 1.0) { s.ph[(size_t) i] = 1.0f; continue; }
                p = s.trigPhase + off;
                s.trigPhase += bps / lenBeats;
                if (s.trigPhase >= 1.0 && ! oneShot) s.trigPhase -= std::floor (s.trigPhase);
                break;
            }
        }
        s.ph[(size_t) i] = (float) (p - std::floor (p));
    }

    const bool active = on || s.wet.isSmoothing() || s.wet.getCurrentValue() > 0.0001f;
    s.active.store (active, std::memory_order_relaxed);
    const bool envMode = s.source->load() > 0.5f;

    // ---- envelope follower (runs always so it is settled when switched on) ----
    {
        const float aA = 1.0f - std::exp (-1.0f / (juce::jmax (0.05f, s.atk->load()) * 0.001f * (float) sr));
        const float aR = 1.0f - std::exp (-1.0f / (juce::jmax (1.0f, s.rel->load()) * 0.001f * (float) sr));
        const float eg = s.egain->load();
        for (int i = 0; i < n; ++i)
        {
            const float x = detSig[i];
            s.env += (x > s.env ? aA : aR) * (x - s.env);
            const float db = 20.0f * std::log10 (s.env + 1.0e-9f);
            s.envX[(size_t) i] = juce::jlimit (0.0f, 1.0f, (db + 48.0f + eg) / 48.0f);
        }
    }
    s.xNow.store (envMode ? s.envX[(size_t) n - 1] : s.ph[(size_t) n - 1], std::memory_order_relaxed);

    if (! active)
    {
        if (s.wet.isSmoothing()) s.wet.skip (n);
        return;
    }

    // ---- band split ----
    const int nb = s.bands->load() > 0.5f ? 3 : 1;
    float* band[6]; float* raw[6];
    for (int c = 0; c < 6; ++c) { band[c] = s.band.getWritePointer (c); raw[c] = s.raw.getWritePointer (c); }

    if (nb == 3)
    {
        float xl = s.xlo->load(), xh = s.xhi->load();
        xh = juce::jmax (xh, xl * 1.5f);
        xh = juce::jmin (xh, (float) sr * 0.45f);
        s.split1.setCutoffFrequency (xl);
        s.split2.setCutoffFrequency (xh);
        s.apHi.setCutoffFrequency (xh);
        const float* in[2] = { L, R };
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < n; ++i)
            {
                float lo, hiTmp, mid, hi;
                s.split1.processSample (c, in[c][i], lo, hiTmp);
                s.split2.processSample (c, hiTmp, mid, hi);
                lo = s.apHi.processSample (c, lo);
                raw[c][i] = band[c][i] = lo;
                raw[2 + c][i] = band[2 + c][i] = mid;
                raw[4 + c][i] = band[4 + c][i] = hi;
            }
    }
    else
    {
        for (int c = 0; c < 2; ++c)
        {
            juce::FloatVectorOperations::copy (band[c], c ? R : L, n);
            juce::FloatVectorOperations::copy (raw[c], c ? R : L, n);
        }
    }

    // ---- per band: wave -> modulation -> effect ----
    ModContext ctx;
    ctx.sampleRate = sr; ctx.bpm = bpm;
    ctx.cycleBeats = mode == ModeHz ? (bpm / 60.0) / juce::jmax (0.01, (double) s.hz->load()) : lenBeats;
    for (int k = 0; k < kNumSpecific; ++k) ctx.p[k] = s.sp[k] ? s.sp[k]->load() : 0.0f;

    const float smMs = s.smooth->load();
    float aSm = smMs < 0.02f ? 1.0f : 1.0f - std::exp (-1.0f / (smMs * 0.001f * (float) sr));
    ctx.smoothCoef = aSm;
    if (s.type == Time) aSm = 1.0f; // Time smooths internally (jumps are crossfaded, not smeared)
    const float* xsrc = envMode ? s.envX.data() : s.ph.data();

    for (int b = 0; b < nb; ++b)
    {
        const float* tbl = s.curves[b].table();
        float m = s.modSm[b];
        for (int i = 0; i < n; ++i)
        {
            m += aSm * (ShapeCurve::lookup (tbl, xsrc[i]) - m);
            s.mod[(size_t) i] = m;
        }
        s.modSm[b] = m;
        s.modNow[b].store (m, std::memory_order_relaxed);

        s.dsp[b]->process (band[2 * b], band[2 * b + 1], s.mod.data(), n, ctx);

        const float amt = s.amt[b]->load() * 0.01f;
        if (amt < 0.999f)
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                    band[2 * b + c][i] = raw[2 * b + c][i] + amt * (band[2 * b + c][i] - raw[2 * b + c][i]);
    }

    // ---- sum, mix, scope ----
    for (int i = 0; i < n; ++i)
    {
        float wl = 0, wr = 0, dl = 0, dr = 0;
        for (int b = 0; b < nb; ++b)
        {
            wl += band[2 * b][i]; wr += band[2 * b + 1][i];
            dl += raw[2 * b][i];  dr += raw[2 * b + 1][i];
        }
        const float inPk = juce::jmax (std::abs (L[i]), std::abs (R[i]));
        const float g = s.wet.getNextValue();
        L[i] = dl + g * (wl - dl);
        R[i] = dr + g * (wr - dr);

        const int bin = juce::jlimit (0, kScopeBins - 1, (int) (s.ph[(size_t) i] * kScopeBins));
        if (bin != s.lastBin)
        {
            s.scopeIn[(size_t) bin].store (0.0f, std::memory_order_relaxed);
            s.scopeOut[(size_t) bin].store (0.0f, std::memory_order_relaxed);
            s.lastBin = bin;
        }
        const float outPk = juce::jmax (std::abs (L[i]), std::abs (R[i]));
        if (inPk > s.scopeIn[(size_t) bin].load (std::memory_order_relaxed)) s.scopeIn[(size_t) bin].store (inPk, std::memory_order_relaxed);
        if (outPk > s.scopeOut[(size_t) bin].load (std::memory_order_relaxed)) s.scopeOut[(size_t) bin].store (outPk, std::memory_order_relaxed);
    }
}

void Processor::moveModule (int pos, int delta)
{
    const int other = pos + delta;
    if (pos < 0 || other < 0 || pos >= kNumModules || other >= kNumModules) return;
    const int a = order[(size_t) pos].load(), b = order[(size_t) other].load();
    order[(size_t) pos].store (b);
    order[(size_t) other].store (a);
}

// =============================================================================================
// State
// =============================================================================================
std::unique_ptr<juce::XmlElement> Processor::createStateXml()
{
    auto state = apvts.copyState();
    if (auto old = state.getChildWithName ("CURVES"); old.isValid()) state.removeChild (old, nullptr);

    juce::ValueTree curves ("CURVES");
    for (int s = 0; s < kNumModules; ++s)
        for (int b = 0; b < kMaxBands; ++b)
            curves.setProperty ("c" + juce::String (s) + "_" + juce::String (b), curve::toString (getCurve (s, b)), nullptr);

    juce::StringArray ord;
    for (int i = 0; i < kNumModules; ++i) ord.add (juce::String (order[(size_t) i].load()));
    curves.setProperty ("order", ord.joinIntoString (","), nullptr);
    curves.setProperty ("program", currentProgram, nullptr);
    curves.setProperty ("presetName", presetName, nullptr);
    state.appendChild (curves, nullptr);
    return state.createXml();
}

void Processor::loadStateXml (const juce::XmlElement& xml)
{
    auto tree = juce::ValueTree::fromXml (xml);
    if (! tree.hasType (apvts.state.getType())) return;

    if (auto curves = tree.getChildWithName ("CURVES"); curves.isValid())
    {
        for (int s = 0; s < kNumModules; ++s)
            for (int b = 0; b < kMaxBands; ++b)
            {
                const auto key = "c" + juce::String (s) + "_" + juce::String (b);
                if (curves.hasProperty (key)) setCurve (s, b, curve::fromString (curves[key].toString()));
            }
        auto ord = juce::StringArray::fromTokens (curves["order"].toString(), ",", "");
        if (ord.size() == kNumModules)
        {
            std::array<bool, kNumModules> seen {};
            bool ok = true;
            for (int i = 0; i < kNumModules; ++i)
            {
                const int v = ord[i].getIntValue();
                if (v < 0 || v >= kNumModules || seen[(size_t) v]) { ok = false; break; }
                seen[(size_t) v] = true;
            }
            if (ok) for (int i = 0; i < kNumModules; ++i) order[(size_t) i].store (ord[i].getIntValue());
        }
        currentProgram = (int) curves.getProperty ("program", 0);
        presetName = curves.getProperty ("presetName", "Init").toString();
        tree.removeChild (curves, nullptr);
    }
    apvts.replaceState (tree);
    ++curveEditCounter;
}

void Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = createStateXml()) copyXmlToBinary (*xml, destData);
}

void Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes)) loadStateXml (*xml);
}

// =============================================================================================
// Factory presets
// =============================================================================================
juce::StringArray Processor::factoryPresetNames()
{
    juce::StringArray n;
    for (auto& p : factoryPresets()) n.add (p.name);
    return n;
}

int Processor::getNumPrograms() { return (int) factoryPresets().size(); }
const juce::String Processor::getProgramName (int index) { return factoryPresetNames()[index]; }

void Processor::setCurrentProgram (int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    currentProgram = index;
    resetToDefaults();
    applyPreset (index);
    presetName = factoryPresets()[(size_t) index].name;
    ++curveEditCounter;
}

void Processor::setParam (const juce::String& id, float value)
{
    if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (id)))
        p->setValueNotifyingHost (p->convertTo0to1 (value));
}

void Processor::resetToDefaults()
{
    for (auto* p : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
    for (int s = 0; s < kNumModules; ++s)
    {
        order[(size_t) s].store (s);
        for (int b = 0; b < kMaxBands; ++b) setCurve (s, b, curve::makePreset (defaultShapeFor (s)));
    }
}

void Processor::applyPreset (int index)
{
    PresetBuilder b;
    b.setParamFn = [this] (const juce::String& id, float v) { setParam (id, v); };
    b.setCurveFn = [this] (int m, int band, CurvePoints p) { setCurve (m, band, std::move (p)); };
    factoryPresets()[(size_t) index].apply (b);
}

void Processor::randomizeModule (int m)
{
    juce::Random r;
    static const std::vector<std::vector<const char*>> shapes = {
        { "Pump", "Pump Soft", "Pump Hard", "Pump x2", "Trance Gate", "Dotted Gate", "Gate 1/16", "Sine", "Random Steps" },
        { "Sine", "Sine x2", "Triangle", "Exp Up", "Exp Down", "Saw Down", "Trance Gate", "Random Smooth", "Bounce" },
        { "Sine", "Sine x2", "Square", "Triangle", "Random Steps" },
        { "Sine", "Triangle", "Saw Up", "Square", "Random Smooth" },
        { "Half-Time", "Tape Stop", "Tape Start", "Stutter 2", "Stutter 4", "Stutter 8", "Stutter Build" },
        { "Exp Up", "Saw Down", "Gate 1/16", "Random Steps", "Offbeat" },
        { "Square", "Saw Up", "Exp Up", "Random Steps", "Trance Gate" },
        { "Saw Down", "Exp Down", "Gate 1/16", "Square", "Random Steps" },
        { "Triangle", "Sine", "Sine x2", "Exp Up", "Random Smooth" },
        { "Saw Up", "Exp Up", "Offbeat", "Square", "Random Steps" },
    };
    static const char* rates[] = { "1/16", "1/8", "1/8 T", "1/4", "1/4 D", "1/2", "1 Bar", "2 Bars" };
    static const char* timeRates[] = { "1/4", "1/2", "1 Bar" };

    const auto& list = shapes[(size_t) m];
    const char* shape = list[(size_t) r.nextInt ((int) list.size())];
    for (int b = 0; b < kMaxBands; ++b) setCurve (m, b, curve::makePreset (shape));
    setParam (pid (m, "on"), 1);
    setParam (pid (m, "mode"), ModeSync);
    setParam (pid (m, "rate"), (float) syncRateNames().indexOf (m == Time ? timeRates[r.nextInt (3)] : rates[r.nextInt (8)]));

    const auto& sp = specificParams (m);
    for (size_t i = 0; i < sp.size(); ++i)
    {
        const juce::String id (sp[i].id);
        if (id == "out" || id == "level" || id == "ms") continue; // keep levels safe
        if (m == Time && id == "unit") { setParam (pid (m, "unit"), (float) tu::Cycle); continue; }
        if (m == Volume) { setParam (pid (m, id.toRawUTF8()), 70.0f + r.nextFloat() * 30.0f); continue; }
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (apvts.getParameter (pid (m, sp[i].id))))
            p->setValueNotifyingHost (sp[i].choices.empty() ? 0.15f + 0.7f * r.nextFloat()
                                                            : p->convertTo0to1 ((float) r.nextInt ((int) sp[i].choices.size())));
    }
    if (m == Filter)
    {
        // keep the sweep musical: low below high
        const float lo = 80.0f + r.nextFloat() * 600.0f;
        setParam (pid (m, "lo"), lo);
        setParam (pid (m, "hi"), lo * (4.0f + r.nextFloat() * 20.0f));
    }
    ++curveEditCounter;
}

juce::AudioProcessorEditor* Processor::createEditor() { return new Editor (*this); }
} // namespace mf

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new mf::Processor(); }
