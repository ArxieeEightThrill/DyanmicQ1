#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace dq;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout DynamicQ1Processor::createLayout()
{
    using juce::NormalisableRange;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const juce::StringArray types  { "Bell", "Low shelf", "High shelf", "Low cut", "High cut", "Notch" };
    const juce::StringArray slopes { "12 dB/oct", "24 dB/oct", "36 dB/oct", "48 dB/oct", "72 dB/oct", "96 dB/oct" };
    const float defFreq[kNumBands] { 32.f, 110.f, 315.f, 1350.f, 3800.f, 9600.f };
    const int   defType[kNumBands] { LowCut, LowShelf, Bell, Bell, Bell, HighShelf };
    const float defQ[kNumBands]    { 0.71f, 0.71f, 2.2f, 1.0f, 1.4f, 0.71f };

    for (int b = 0; b < kNumBands; ++b)
    {
        const juce::String n = "Band " + juce::String (b + 1) + " ";
        auto id = [b] (const char* s) { return juce::ParameterID { pid (b, s), 1 }; };

        NormalisableRange<float> fr (10.f, 22000.f, 0.01f);  fr.setSkewForCentre (1000.f);
        NormalisableRange<float> qr (0.1f, 18.f, 0.01f);     qr.setSkewForCentre (1.0f);
        NormalisableRange<float> ar (0.1f, 250.f, 0.01f);    ar.setSkewForCentre (20.f);
        NormalisableRange<float> rr (5.f, 2000.f, 0.1f);     rr.setSkewForCentre (200.f);

        layout.add (std::make_unique<juce::AudioParameterChoice> (id ("type"), n + "Type", types, defType[b]));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("freq"), n + "Frequency", fr, defFreq[b], juce::AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int) { return fmtFreq (v); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("gain"), n + "Gain", NormalisableRange<float> (-24.f, 24.f, 0.01f), 0.f, juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return fmtDb (v, true); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("q"), n + "Q", qr, defQ[b], juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (v, 2); })));
        layout.add (std::make_unique<juce::AudioParameterChoice> (id ("slope"), n + "Slope", slopes, 1));
        layout.add (std::make_unique<juce::AudioParameterBool>   (id ("on"),   n + "Enabled", true));
        layout.add (std::make_unique<juce::AudioParameterBool>   (id ("dyn"),  n + "Dynamic", false));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("thr"),  n + "Threshold", NormalisableRange<float> (-60.f, 0.f, 0.1f), -24.f, juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return fmtDb (v, false); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("range"), n + "Range", NormalisableRange<float> (-24.f, 24.f, 0.1f), -6.f, juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return fmtDb (v, false); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("atk"),  n + "Attack", ar, 12.f, juce::AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return fmtMs (v); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterFloat>  (id ("rel"),  n + "Release", rr, 95.f, juce::AudioParameterFloatAttributes().withLabel ("ms").withStringFromValueFunction ([] (float v, int) { return fmtMs (v); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
        layout.add (std::make_unique<juce::AudioParameterChoice> (id ("mode"), n + "Dyn Mode", juce::StringArray { "Downward", "Upward" }, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (id ("dsrc"), n + "Detector Source", juce::StringArray { "Internal", "External" }, 0));
        layout.add (std::make_unique<juce::AudioParameterChoice> (id ("dch"),  n + "Detector Channel", juce::StringArray { "Stereo", "Left", "Right" }, 0));
    }

    auto gid = [] (const char* s) { return juce::ParameterID { s, 1 }; };
    layout.add (std::make_unique<juce::AudioParameterBool>   (gid ("on"), "Power", true));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (gid ("mix"), "Mix", NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, juce::AudioParameterFloatAttributes().withLabel ("%").withStringFromValueFunction ([] (float v, int) { return (juce::String (juce::roundToInt (v)) + "%"); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
    layout.add (std::make_unique<juce::AudioParameterFloat>  (gid ("out"), "Output Gain", NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, juce::AudioParameterFloatAttributes().withLabel ("dB").withStringFromValueFunction ([] (float v, int) { return fmtDb (v, false); }).withValueFromStringFunction ([] (const juce::String& t) { return (float) parseNum (t); })));
    layout.add (std::make_unique<juce::AudioParameterBool>   (gid ("autogain"), "Auto Gain", false));
    layout.add (std::make_unique<juce::AudioParameterChoice> (gid ("os"), "Oversampling", juce::StringArray { "1x", "2x", "4x" }, 1));
    layout.add (std::make_unique<juce::AudioParameterChoice> (gid ("range"), "Display Range", juce::StringArray { juce::String::fromUTF8 ("\xC2\xB1" "6 dB"), juce::String::fromUTF8 ("\xC2\xB1" "12 dB"), juce::String::fromUTF8 ("\xC2\xB1" "24 dB"), juce::String::fromUTF8 ("\xC2\xB1" "30 dB") }, 1,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    layout.add (std::make_unique<juce::AudioParameterChoice> (gid ("spec"), "Spectrum Mode", juce::StringArray { "PRE+POST", "PRE", "POST", "OFF" }, 0,
                                                              juce::AudioParameterChoiceAttributes().withAutomatable (false)));
    layout.add (std::make_unique<juce::AudioParameterBool>   (gid ("hold"), "Spectrum Hold", false,
                                                              juce::AudioParameterBoolAttributes().withAutomatable (false)));
    return layout;
}

//==============================================================================
DynamicQ1Processor::DynamicQ1Processor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",     juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output",    juce::AudioChannelSet::stereo(), true)
                          .withInput  ("Sidechain", juce::AudioChannelSet::stereo(), false)),
      apvts (*this, &undoManager, "STATE", createLayout())
{
    for (int b = 0; b < kNumBands; ++b)
    {
        auto g = [this, b] (const char* s) { return apvts.getRawParameterValue (pid (b, s)); };
        pp[b] = { g ("type"), g ("freq"), g ("gain"), g ("q"), g ("slope"), g ("on"), g ("dyn"),
                  g ("thr"), g ("range"), g ("atk"), g ("rel"), g ("mode"), g ("dsrc"), g ("dch") };
        dynOffsetDb[b].store (0.f);
        detLevelDb[b].store (-100.f);
    }
    pOn = apvts.getRawParameterValue ("on");
    pMix = apvts.getRawParameterValue ("mix");
    pOut = apvts.getRawParameterValue ("out");
    pAuto = apvts.getRawParameterValue ("autogain");
    pOs = apvts.getRawParameterValue ("os");
}

BandSettings DynamicQ1Processor::readBand (int b) const
{
    const auto& p = pp[b];
    BandSettings s;
    s.type = (int) p.type->load();   s.freq = p.freq->load();  s.gain = p.gain->load();
    s.q = p.q->load();               s.slope = (int) p.slope->load();
    s.on = p.on->load() > 0.5f;      s.dyn = p.dyn->load() > 0.5f;
    s.thr = p.thr->load();           s.range = p.range->load();
    s.atk = p.atk->load();           s.rel = p.rel->load();
    s.mode = (int) p.mode->load();   s.dsrc = (int) p.dsrc->load();  s.dch = (int) p.dch->load();
    return s;
}

bool DynamicQ1Processor::isBusesLayoutSupported (const BusesLayout& l) const
{
    if (l.getMainInputChannelSet() != juce::AudioChannelSet::stereo()
        || l.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;
    if (l.inputBuses.size() > 1)
    {
        const auto sc = l.getChannelSet (true, 1);
        if (! sc.isDisabled() && sc != juce::AudioChannelSet::stereo() && sc != juce::AudioChannelSet::mono())
            return false;
    }
    return true;
}

void DynamicQ1Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    sampleRateNow.store (sampleRate);
    maxSlice = juce::jmax (512, samplesPerBlock);

    using OS = juce::dsp::Oversampling<float>;
    os2 = std::make_unique<OS> (2, 1, OS::filterHalfBandPolyphaseIIR, true, true);
    os4 = std::make_unique<OS> (2, 2, OS::filterHalfBandPolyphaseIIR, true, true);
    os2->initProcessing ((size_t) maxSlice);
    os4->initProcessing ((size_t) maxSlice);
    os2->reset(); os4->reset();

    for (auto* v : { &dryL, &dryR, &monoTmp, &listenL, &listenR }) v->assign ((size_t) maxSlice, 0.f);
    for (auto& a : amt) a.assign ((size_t) (maxSlice / kChunk + 2), 0.f);
    for (auto& d : dlyBuf) d.assign (1024, 0.f);
    dlyPos = 0;

    for (int b = 0; b < kNumBands; ++b)
    {
        auto& rt = bands[b];
        const auto s = readBand (b);
        rt = BandRT {};
        rt.freqSm.reset (fs, 0.02);  rt.freqSm.setCurrentAndTargetValue (s.freq);
        rt.qSm.reset (fs, 0.02);     rt.qSm.setCurrentAndTargetValue (juce::jmax (0.1f, s.q));
        rt.gainSm.reset (fs, 0.02);  rt.gainSm.setCurrentAndTargetValue (s.gain);
        rt.onSm.reset (fs, 0.01);    rt.onSm.setCurrentAndTargetValue (s.on ? 1.f : 0.f);
    }
    mixSm.reset (fs, 0.02);  mixSm.setCurrentAndTargetValue (pMix->load() * 0.01f);
    outSm.reset (fs, 0.02);  outSm.setCurrentAndTargetValue (1.f);
    autoSm.reset (fs, 0.05); autoSm.setCurrentAndTargetValue (1.f);

    activeOs = juce::jlimit (0, 2, (int) pOs->load());
    const int lat = activeOs == 0 ? 0 : juce::roundToInt ((activeOs == 1 ? os2 : os4)->getLatencyInSamples());
    latencyNow.store (lat);
    dlyLen = lat;
    setLatencySamples (lat);
    lastFsEq = 0.0;
}

void DynamicQ1Processor::handleAsyncUpdate() { setLatencySamples (latencyNow.load()); }

//==============================================================================
void DynamicQ1Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int nch = buffer.getNumChannels();
    if (nch < 2 || total == 0 || os2 == nullptr) return;

    const bool hasSC = getBusCount (true) > 1 && getBus (true, 1) != nullptr && getBus (true, 1)->isEnabled() && nch >= 3;
    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);
    const float* sL = hasSC ? buffer.getReadPointer (2) : nullptr;
    const float* sR = hasSC ? buffer.getReadPointer (nch >= 4 ? 3 : 2) : nullptr;

    for (int s = 0; s < total; s += maxSlice)
        processSlice (L + s, R + s, sL ? sL + s : nullptr, sR ? sR + s : nullptr, juce::jmin (maxSlice, total - s));
}

void DynamicQ1Processor::processSlice (float* L, float* R, const float* scL, const float* scR, int n)
{
    BandSettings s[kNumBands];
    for (int b = 0; b < kNumBands; ++b) s[b] = readBand (b);

    // --- spektrum PRE + salinan dry ---
    for (int i = 0; i < n; ++i) { dryL[(size_t) i] = L[i]; dryR[(size_t) i] = R[i]; monoTmp[(size_t) i] = 0.5f * (L[i] + R[i]); }
    preFifo.push (monoTmp.data(), n);

    // --- deteksi dinamis (pada sample rate asli) ---
    const int nChunks = (n + kChunk - 1) / kChunk;
    const int listen = listenBand.load();
    for (int b = 0; b < kNumBands; ++b)
    {
        auto& rt = bands[b];
        const auto& st = s[b];
        const bool dynCapable = hasGain (st.type) && st.dyn && st.on;
        const bool wantListen = (listen == b);
        if (! dynCapable && ! wantListen)
        {
            std::fill (amt[b].begin(), amt[b].begin() + nChunks, 0.f);
            rt.env = 0.0; rt.det[0].reset(); rt.det[1].reset();
            dynOffsetDb[b].store (0.f); detLevelDb[b].store (-100.f);
            continue;
        }
        const bool useExt = st.dsrc == 1 && scL != nullptr;
        const float* inL = useExt ? scL : L;
        const float* inR = useExt ? scR : R;
        const Coefs bp = bandpassCoefs (fs, st.freq, juce::jlimit (0.3, 10.0, (double) st.q));
        rt.det[0].c = bp; rt.det[1].c = bp;
        const double aA = std::exp (-1.0 / (juce::jmax (0.05, (double) st.atk) * 0.001 * fs));
        const double aR = std::exp (-1.0 / (juce::jmax (1.0, (double) st.rel) * 0.001 * fs));
        double lastAmt = 0.0, lastLev = -100.0;

        for (int c = 0; c < nChunks; ++c)
        {
            const int i0 = c * kChunk, i1 = juce::jmin (n, i0 + kChunk);
            for (int i = i0; i < i1; ++i)
            {
                const double yl = rt.det[0].process (inL[i]);
                const double yr = rt.det[1].process (inR[i]);
                const double lev = st.dch == 1 ? std::abs (yl) : st.dch == 2 ? std::abs (yr) : juce::jmax (std::abs (yl), std::abs (yr));
                rt.env = lev > rt.env ? aA * rt.env + (1.0 - aA) * lev : aR * rt.env + (1.0 - aR) * lev;
                if (wantListen) { listenL[(size_t) i] = (float) yl; listenR[(size_t) i] = (float) yr; }
            }
            lastLev = 20.0 * std::log10 (juce::jmax (1.0e-6, rt.env));
            double t = st.mode == 0 ? (lastLev - st.thr) / 6.0 : (st.thr - lastLev) / 6.0;
            t = juce::jlimit (0.0, 1.0, t);
            lastAmt = t * t * (3.0 - 2.0 * t);
            amt[b][(size_t) c] = dynCapable ? (float) lastAmt : 0.f;
        }
        dynOffsetDb[b].store (dynCapable ? (float) (st.range * lastAmt) : 0.f);
        detLevelDb[b].store ((float) lastLev);
    }

    // --- oversampling + EQ ---
    const int osIdx = juce::jlimit (0, 2, (int) pOs->load());
    if (osIdx != activeOs)
    {
        activeOs = osIdx;
        if (osIdx == 1) os2->reset();
        if (osIdx == 2) os4->reset();
        const int lat = osIdx == 0 ? 0 : juce::roundToInt ((osIdx == 1 ? os2 : os4)->getLatencyInSamples());
        latencyNow.store (lat);
        dlyLen = lat;
        triggerAsyncUpdate();
    }

    double fsEq = fs;
    if (osIdx == 0)
    {
        runEq (L, R, n, 1, fs, s);
    }
    else
    {
        float* chans[2] { L, R };
        juce::dsp::AudioBlock<float> blk (chans, 2, (size_t) n);
        auto& o = osIdx == 1 ? *os2 : *os4;
        const int f = osIdx == 1 ? 2 : 4;
        auto up = o.processSamplesUp (blk);
        fsEq = fs * f;
        runEq (up.getChannelPointer (0), up.getChannelPointer (1), (int) up.getNumSamples(), f, fsEq, s);
        o.processSamplesDown (blk);
    }

    // --- solo / listen ---
    const int solo = soloBand.load();
    const bool monitoring = (solo >= 0 && solo < kNumBands) || (listen >= 0 && listen < kNumBands);
    if (solo >= 0 && solo < kNumBands)
    {
        if (solo != lastSolo) { soloBp[0].reset(); soloBp[1].reset(); lastSolo = solo; }
        const Coefs c = bandpassCoefs (fs, s[solo].freq, juce::jlimit (0.3, 10.0, (double) s[solo].q));
        soloBp[0].c = c; soloBp[1].c = c;
        for (int i = 0; i < n; ++i)
        {
            L[i] = (float) soloBp[0].process (dryL[(size_t) i]);
            R[i] = (float) soloBp[1].process (dryR[(size_t) i]);
        }
    }
    else
    {
        lastSolo = -1;
        if (listen >= 0 && listen < kNumBands)
            for (int i = 0; i < n; ++i) { L[i] = listenL[(size_t) i]; R[i] = listenR[(size_t) i]; }
    }

    // --- stage output: mix, auto gain, output gain ---
    const bool masterOn = pOn->load() > 0.5f;
    mixSm.setTargetValue (monitoring ? 1.f : (masterOn ? pMix->load() * 0.01f : 0.f));
    const bool autoOn = pAuto->load() > 0.5f && masterOn && ! monitoring;
    outSm.setTargetValue (masterOn ? juce::Decibels::decibelsToGain (pOut->load()) : 1.f);
    autoSm.setTargetValue (autoOn ? juce::Decibels::decibelsToGain ((float) juce::jlimit (-12.0, 12.0, autoGainDb (fsEq))) : 1.f);

    float pkL = 0.f, pkR = 0.f;
    bool bad = false;
    for (int i = 0; i < n; ++i)
    {
        const float m = mixSm.getNextValue();
        const float g = outSm.getNextValue() * autoSm.getNextValue();
        dlyBuf[0][(size_t) dlyPos] = dryL[(size_t) i];
        dlyBuf[1][(size_t) dlyPos] = dryR[(size_t) i];
        const int rp = (dlyPos - dlyLen) & 1023;
        const float dl = dlyBuf[0][(size_t) rp], dr = dlyBuf[1][(size_t) rp];
        dlyPos = (dlyPos + 1) & 1023;

        const float oL = (dl * (1.f - m) + L[i] * m) * g;
        const float oR = (dr * (1.f - m) + R[i] * m) * g;
        if (! std::isfinite (oL) || ! std::isfinite (oR)) { bad = true; L[i] = R[i] = 0.f; continue; }
        L[i] = oL; R[i] = oR;
        pkL = juce::jmax (pkL, std::abs (oL)); pkR = juce::jmax (pkR, std::abs (oR));
    }

    if (bad) // pengaman: jika ada NaN/Inf, reset semua state filter
    {
        for (auto& rt : bands)
        {
            for (auto& st : rt.stages) { st.f[0].reset(); st.f[1].reset(); }
            rt.det[0].reset(); rt.det[1].reset(); rt.env = 0.0;
        }
        os2->reset(); os4->reset();
    }

    peakL.store (juce::jmax (peakL.load(), pkL));
    peakR.store (juce::jmax (peakR.load(), pkR));
    for (int i = 0; i < n; ++i) monoTmp[(size_t) i] = 0.5f * (L[i] + R[i]);
    postFifo.push (monoTmp.data(), n);
}

void DynamicQ1Processor::runEq (float* L, float* R, int N, int osF, double fsEq, const BandSettings* s)
{
    if (fsEq != lastFsEq)
    {
        lastFsEq = fsEq;
        for (auto& rt : bands) rt.lastType = -1;   // paksa desain ulang koefisien
    }
    const int chunk = kChunk * osF;

    for (int b = 0; b < kNumBands; ++b)
    {
        auto& rt = bands[b];
        const auto& st = s[b];
        rt.freqSm.setTargetValue (juce::jlimit (10.f, 22000.f, st.freq));
        rt.qSm.setTargetValue (juce::jmax (0.1f, st.q));
        rt.gainSm.setTargetValue (st.gain);
        rt.onSm.setTargetValue (st.on ? 1.f : 0.f);
        const bool needDyn = hasGain (st.type) && st.dyn && st.on;

        for (int s0 = 0, c = 0; s0 < N; s0 += chunk, ++c)
        {
            const int len = juce::jmin (chunk, N - s0);
            const int lenBase = juce::jmax (1, len / osF);
            const double f = rt.freqSm.skip (lenBase);
            const double q = rt.qSm.skip (lenBase);
            double g = rt.gainSm.skip (lenBase);
            const float w = rt.onSm.skip (lenBase);

            if (w <= 0.f && ! st.on)
            {
                for (auto& stg : rt.stages) { stg.f[0].reset(); stg.f[1].reset(); }
                rt.lastType = -1;
                continue;
            }
            if (needDyn) g += (double) st.range * (double) amt[b][(size_t) c];
            g = juce::jlimit (-48.0, 48.0, g);

            const bool structural = (st.type != rt.lastType || st.slope != rt.lastSlope);
            if (structural || std::abs (f - rt.lastF) > 1.0e-7 * f || std::abs (g - rt.lastG) > 1.0e-6
                || std::abs (q - rt.lastQ) > 1.0e-7 * q)
            {
                Coefs cf[kMaxStages];
                const int ns = designBand (st.type, fsEq, f, g, q, st.slope, cf);
                if (structural)
                    for (auto& stg : rt.stages) { stg.f[0].reset(); stg.f[1].reset(); }
                rt.nStages = ns;
                for (int k = 0; k < ns; ++k) { rt.stages[k].f[0].c = cf[k]; rt.stages[k].f[1].c = cf[k]; }
                rt.lastType = st.type; rt.lastSlope = st.slope; rt.lastF = f; rt.lastG = g; rt.lastQ = q;
            }

            const int ns = rt.nStages;
            for (int i = s0; i < s0 + len; ++i)
            {
                const double xl = L[i], xr = R[i];
                double yl = xl, yr = xr;
                for (int k = 0; k < ns; ++k)
                {
                    yl = rt.stages[k].f[0].process (yl);
                    yr = rt.stages[k].f[1].process (yr);
                }
                if (w < 1.f) { yl = xl + (double) w * (yl - xl); yr = xr + (double) w * (yr - xr); }
                L[i] = (float) yl; R[i] = (float) yr;
            }
        }
    }
}

double DynamicQ1Processor::autoGainDb (double fsEq) const
{
    constexpr int pts = 48;
    double sum = 0.0;
    for (int p = 0; p < pts; ++p)
    {
        const double f = juce::jmin (20.0 * std::pow (1000.0, p / (double) (pts - 1)), fsEq * 0.45);
        const double w = juce::MathConstants<double>::twoPi * f / fsEq;
        double db = 0.0;
        for (const auto& rt : bands)
        {
            const double on = rt.onSm.getCurrentValue();
            if (on <= 0.0 || isCut (rt.lastType) || rt.lastType < 0) continue;
            double bdb = 0.0;
            for (int k = 0; k < rt.nStages; ++k)
                bdb += 10.0 * std::log10 (juce::jmax (1.0e-30, magnitudeSq (rt.stages[k].f[0].c, w)));
            db += on * bdb;
        }
        sum += db;
    }
    return -sum / pts;
}

//==============================================================================
void DynamicQ1Processor::setParamPlain (const juce::String& id, float v)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        p->endChangeGesture();
    }
}

const std::vector<Preset>& DynamicQ1Processor::presets()
{
    static const std::vector<Preset> list = []
    {
        auto init = []
        {
            return std::array<BandPreset, kNumBands> {
                BandPreset { LowCut,    32.f,   0.f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 },
                BandPreset { LowShelf,  110.f,  0.f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 },
                BandPreset { Bell,      315.f,  0.f, 2.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 },
                BandPreset { Bell,      1350.f, 0.f, 1.0f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 },
                BandPreset { Bell,      3800.f, 0.f, 1.4f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 },
                BandPreset { HighShelf, 9600.f, 0.f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 } };
        };
        std::vector<Preset> v;
        auto add = [&] (const char* name, auto&& edit) { Preset p { juce::String::fromUTF8 (name), init() }; edit (p.bands); v.push_back (std::move (p)); };

        add ("Init", [] (auto&) {});

        // ---------- Vocal ----------
        add ("Vocal \xE2\x80\xA2 Modern Pop Polish", [] (auto& b)
        {
            b[0] = { LowCut,    85.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      210.f, -1.2f, 1.4f,  1, true, true,  -22.f, -3.5f, 15.f, 110.f, 0 };
            b[2] = { Bell,      460.f, -1.5f, 1.8f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,      3200.f, 1.5f, 1.1f,  1, true, true,  -28.f,  2.5f, 10.f, 90.f, 1 };
            b[4] = { Bell,      6800.f,-0.5f, 3.8f,  1, true, true,  -27.f, -4.5f, 2.f,  55.f, 0 };
            b[5] = { HighShelf, 11500.f,2.2f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Vocal \xE2\x80\xA2 Resonance Tamer", [] (auto& b)
        {
            b[1].gain = 1.5f; b[3].gain = 2.2f; b[4].gain = -1.5f; b[5].gain = 2.5f;
            b[2].gain = -2.8f; b[2].dyn = true; b[2].thr = -24.f; b[2].range = -4.f; b[2].atk = 12.f; b[2].rel = 95.f;
        });
        add ("Vocal \xE2\x80\xA2 De-Harsh & De-Ess", [] (auto& b)
        {
            b[0].freq = 90.f; b[0].slope = 1;
            b[2] = { Bell,      2900.f,-1.0f, 3.0f, 1, true, true, -26.f, -4.5f, 5.f,  80.f, 0 };
            b[3] = { Bell,      6500.f, 0.0f, 4.2f, 1, true, true, -28.f, -5.0f, 1.5f, 55.f, 0 };
            b[4] = { Bell,      9200.f, 0.0f, 3.2f, 1, true, true, -29.f, -3.5f, 2.f,  60.f, 0 };
            b[5].freq = 12000.f; b[5].gain = 1.5f;
        });
        add ("Vocal \xE2\x80\xA2 Warm & Intimate (Upward)", [] (auto& b)
        {
            b[0].freq = 75.f;
            b[1] = { Bell,      180.f,  0.5f, 1.2f, 1, true, true, -26.f,  3.0f, 18.f, 140.f, 1 };
            b[2] = { Bell,      420.f, -1.8f, 1.6f, 1, true, false,-24.f, -6.f,  12.f, 95.f,  0 };
            b[3] = { Bell,      2800.f, 0.8f, 1.2f, 1, true, true, -28.f,  2.5f, 12.f, 100.f, 1 };
            b[4] = { Bell,      6200.f, 0.0f, 3.5f, 1, true, true, -26.f, -3.0f, 3.f,  65.f,  0 };
            b[5] = { HighShelf, 10000.f,1.5f, 0.71f,1, true, false,-24.f, -6.f,  12.f, 95.f,  0 };
        });
        add ("Vocal \xE2\x80\xA2 Radio / Telephone", [] (auto& b)
        {
            b[0] = { LowCut,  380.f,  0.f, 0.71f, 2, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,    750.f,  2.0f, 1.2f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,    1300.f, 4.5f, 1.4f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,    2400.f, 1.5f, 2.0f, 1, true, true,  -22.f, -4.f, 6.f,  75.f, 0 };
            b[4].on = false;
            b[5] = { HighCut, 3600.f, 0.f, 0.71f, 2, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });

        // ---------- Drums & Percussion ----------
        add ("Drums \xE2\x80\xA2 Punchy Kick", [] (auto& b)
        {
            b[0] = { LowCut,  28.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,    55.f,   2.5f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,    190.f, -2.5f, 1.5f,  1, true, true,  -20.f, -3.5f, 6.f, 90.f, 0 };
            b[3] = { Bell,    420.f, -3.0f, 1.8f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,    3800.f, 3.0f, 1.4f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[5] = { HighCut, 14000.f,0.f,  0.71f, 0, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Drums \xE2\x80\xA2 Snare Crack & Body", [] (auto& b)
        {
            b[0] = { LowCut,    95.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      190.f,  2.2f, 1.6f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,      480.f, -1.5f, 2.8f,  1, true, true,  -22.f, -4.0f, 4.f, 100.f, 0 };
            b[3] = { Bell,      950.f, -1.0f, 3.2f,  1, true, true,  -24.f, -3.5f, 4.f, 85.f,  0 };
            b[4] = { Bell,      3200.f, 2.5f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f,  0 };
            b[5] = { HighShelf, 8500.f, 2.0f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f,  0 };
        });
        add ("Drums \xE2\x80\xA2 Box Remover", [] (auto& b)
        {
            b[0].freq = 40.f; b[1].freq = 80.f; b[1].gain = 1.5f;
            b[2].freq = 400.f; b[2].gain = -3.f; b[2].q = 1.8f; b[2].dyn = true; b[2].thr = -22.f; b[2].range = -3.f; b[2].atk = 8.f; b[2].rel = 120.f;
            b[3].freq = 3000.f; b[3].gain = 2.f; b[5].freq = 10000.f; b[5].gain = 2.f;
        });
        add ("Drums \xE2\x80\xA2 Cymbals & Overhead Silk", [] (auto& b)
        {
            b[0] = { LowCut,    160.f,  0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      420.f, -1.5f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,      3600.f,-0.5f, 2.6f,  1, true, true,  -25.f, -4.0f, 3.f, 70.f, 0 };
            b[3] = { Bell,      6400.f,-0.5f, 2.8f,  1, true, true,  -26.f, -4.0f, 2.f, 65.f, 0 };
            b[4].on = false;
            b[5] = { HighShelf, 12000.f,1.5f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Drums \xE2\x80\xA2 Drum Bus Glue (Dynamic)", [] (auto& b)
        {
            b[0] = { LowCut,    25.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { LowShelf,  65.f,   1.5f, 0.75f, 1, true, true,  -18.f, -2.5f, 15.f, 120.f, 0 };
            b[2] = { Bell,      260.f, -1.5f, 1.4f,  1, true, true,  -20.f, -3.0f, 10.f, 110.f, 0 };
            b[3] = { Bell,      2200.f, 0.8f, 1.1f,  1, true, true,  -24.f,  2.0f, 8.f,  90.f,  1 };
            b[4] = { Bell,      6500.f, 0.0f, 2.2f,  1, true, true,  -24.f, -2.5f, 3.f,  65.f,  0 };
            b[5] = { HighShelf, 10500.f,1.5f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f,  0 };
        });

        // ---------- Bass & 808 ----------
        add ("Bass \xE2\x80\xA2 Tight Low End", [] (auto& b)
        {
            b[0].freq = 30.f; b[1].freq = 60.f; b[1].gain = 2.f; b[1].q = 0.8f;
            b[2].freq = 250.f; b[2].gain = -3.f; b[2].q = 1.2f; b[2].dyn = true; b[2].thr = -20.f; b[2].range = -3.f;
            b[3].freq = 800.f; b[3].gain = -2.f; b[4].freq = 2500.f; b[4].gain = 1.5f; b[5].freq = 8000.f; b[5].gain = 1.f;
        });
        add ("Bass \xE2\x80\xA2 808 Sub & Growl", [] (auto& b)
        {
            b[0] = { LowCut,  26.f,   0.f,  0.71f, 2, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,    48.f,   2.2f, 1.1f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,    95.f,   0.0f, 1.6f,  1, true, true,  -16.f, -3.5f, 12.f, 130.f, 0 };
            b[3] = { Bell,    280.f, -2.2f, 1.4f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,    900.f,  2.5f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[5] = { HighCut, 6500.f, 0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Bass \xE2\x80\xA2 Finger / Pick Articulation", [] (auto& b)
        {
            b[0].freq = 35.f;
            b[1] = { LowShelf, 75.f,   1.0f, 0.8f, 1, true, true, -18.f, -3.0f, 18.f, 150.f, 0 };
            b[2] = { Bell,     220.f, -2.0f, 1.5f, 1, true, false,-24.f, -6.f,  12.f, 95.f,  0 };
            b[3] = { Bell,     1600.f, 1.5f, 1.3f, 1, true, true, -24.f,  2.5f, 8.f,  85.f,  1 };
            b[4] = { Bell,     4200.f,-1.0f, 2.5f, 1, true, true, -25.f, -3.5f, 4.f,  70.f,  0 };
            b[5] = { HighCut,  9000.f, 0.f,  0.71f,0, true, false,-24.f, -6.f,  12.f, 95.f,  0 };
        });

        // ---------- Guitar & Keys ----------
        add ("Guitar \xE2\x80\xA2 Acoustic Shimmer", [] (auto& b)
        {
            b[0] = { LowCut,    80.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      165.f, -1.5f, 1.8f,  1, true, true,  -22.f, -4.0f, 12.f, 120.f, 0 };
            b[2] = { Bell,      340.f, -1.2f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,      3200.f, 1.8f, 1.1f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,      6500.f, 0.0f, 3.2f,  1, true, true,  -26.f, -4.0f, 3.f,  60.f, 0 };
            b[5] = { HighShelf, 11000.f,2.2f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Guitar \xE2\x80\xA2 Electric Mix-Ready", [] (auto& b)
        {
            b[0] = { LowCut,  90.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,    160.f, -1.0f, 1.6f,  1, true, true,  -20.f, -3.5f, 10.f, 100.f, 0 };
            b[2] = { Bell,    420.f, -1.5f, 1.3f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,    1450.f, 1.8f, 1.1f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,    4600.f,-1.0f, 2.8f,  1, true, true,  -24.f, -4.0f, 4.f,  75.f, 0 };
            b[5] = { HighCut, 8500.f, 0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Keys \xE2\x80\xA2 Grand Piano Clarity", [] (auto& b)
        {
            b[0] = { LowCut,    45.f,   0.f,  0.71f, 0, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      240.f, -1.2f, 1.3f,  1, true, true,  -22.f, -3.0f, 15.f, 130.f, 0 };
            b[2] = { Bell,      650.f, -0.8f, 1.2f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,      2600.f, 1.0f, 1.1f,  1, true, true,  -26.f,  2.0f, 12.f, 100.f, 1 };
            b[4].on = false;
            b[5] = { HighShelf, 10000.f,1.5f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Synth \xE2\x80\xA2 Lush Pad Pocket", [] (auto& b)
        {
            b[0] = { LowCut,    110.f,  0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      250.f, -1.5f, 1.3f,  1, true, true,  -22.f, -3.0f, 20.f, 160.f, 0 };
            b[2] = { Bell,      1800.f,-2.2f, 1.1f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,      5500.f,-0.5f, 2.2f,  1, true, true,  -26.f, -3.0f, 8.f,  110.f, 0 };
            b[4].on = false;
            b[5] = { HighShelf, 12000.f,1.8f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });

        // ---------- Master & Bus ----------
        add ("Master \xE2\x80\xA2 Gentle Smile", [] (auto& b)
        {
            b[0].freq = 25.f; b[1].freq = 60.f; b[1].gain = 1.f;
            b[2].freq = 300.f; b[2].gain = -1.f; b[2].q = 0.8f; b[3].freq = 1200.f;
            b[4].freq = 4000.f; b[4].gain = 0.5f; b[4].q = 0.8f; b[5].freq = 12000.f; b[5].gain = 1.5f;
        });
        add ("Master \xE2\x80\xA2 Dynamic Tonal Balance", [] (auto& b)
        {
            b[0] = { LowCut,    22.f,   0.f,  0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { LowShelf,  55.f,   0.8f, 0.71f, 1, true, true,  -18.f, -2.0f, 20.f, 140.f, 0 };
            b[2] = { Bell,      240.f, -0.8f, 1.1f,  1, true, true,  -20.f, -2.0f, 15.f, 120.f, 0 };
            b[3] = { Bell,      2500.f, 0.5f, 0.9f,  1, true, true,  -24.f,  1.2f, 15.f, 120.f, 1 };
            b[4] = { Bell,      5800.f, 0.0f, 2.0f,  1, true, true,  -22.f, -2.2f, 5.f,  80.f,  0 };
            b[5] = { HighShelf, 13000.f,1.2f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f,  0 };
        });
        add ("Master \xE2\x80\xA2 Club / EDM Tightness", [] (auto& b)
        {
            b[0] = { LowCut,    28.f,   0.f,  0.71f, 2, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Bell,      50.f,   1.5f, 1.1f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,      180.f, -1.2f, 1.3f,  1, true, true,  -18.f, -2.5f, 10.f, 100.f, 0 };
            b[3] = { Bell,      1500.f, 0.8f, 0.9f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,      7500.f, 0.0f, 2.2f,  1, true, true,  -22.f, -2.5f, 3.f,  65.f, 0 };
            b[5] = { HighShelf, 14000.f,1.5f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });
        add ("Master \xE2\x80\xA2 Warm Analog Tilt", [] (auto& b)
        {
            b[0] = { LowCut,    20.f,   0.f,  0.71f, 0, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { LowShelf,  90.f,   1.2f, 0.65f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Bell,      350.f, -0.8f, 0.9f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Bell,      1200.f, 0.5f, 0.8f,  1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Bell,      4500.f, 0.0f, 1.8f,  1, true, true,  -22.f, -2.0f, 6.f, 90.f, 0 };
            b[5] = { HighShelf, 10000.f,-0.8f,0.65f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
        });

        // ---------- Utility / Surgical ----------
        add ("Utility \xE2\x80\xA2 Hum Remover (50/60Hz)", [] (auto& b)
        {
            b[0] = { LowCut, 25.f,  0.f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { Notch,  50.f,  0.f, 12.0f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[2] = { Notch,  60.f,  0.f, 12.0f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[3] = { Notch,  100.f, 0.f, 12.0f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[4] = { Notch,  120.f, 0.f, 12.0f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[5].on = false;
        });
        add ("Utility \xE2\x80\xA2 Upward Detail Enhancer", [] (auto& b)
        {
            b[0] = { LowCut,    25.f,   0.f, 0.71f, 1, true, false, -24.f, -6.f, 12.f, 95.f, 0 };
            b[1] = { LowShelf,  85.f,   0.f, 0.71f, 1, true, true,  -26.f,  2.5f, 18.f, 140.f, 1 };
            b[2] = { Bell,      2400.f, 0.f, 1.0f,  1, true, true,  -28.f,  3.0f, 12.f, 100.f, 1 };
            b[3] = { Bell,      5500.f, 0.f, 1.2f,  1, true, true,  -28.f,  2.5f, 10.f, 90.f,  1 };
            b[4].on = false;
            b[5] = { HighShelf, 11000.f,0.f, 0.71f, 1, true, true,  -30.f,  2.5f, 10.f, 90.f,  1 };
        });

        return v;
    }();
    return list;
}

void DynamicQ1Processor::applyPreset (int index)
{
    const auto& list = presets();
    if (index < 0 || index >= (int) list.size()) return;
    currentPreset = index;
    undoManager.beginNewTransaction ("Preset");
    for (int b = 0; b < kNumBands; ++b)
    {
        const auto& p = list[(size_t) index].bands[(size_t) b];
        setParamPlain (pid (b, "type"), (float) p.type);   setParamPlain (pid (b, "freq"), p.freq);
        setParamPlain (pid (b, "gain"), p.gain);           setParamPlain (pid (b, "q"), p.q);
        setParamPlain (pid (b, "slope"), (float) p.slope); setParamPlain (pid (b, "on"), p.on ? 1.f : 0.f);
        setParamPlain (pid (b, "dyn"), p.dyn ? 1.f : 0.f); setParamPlain (pid (b, "thr"), p.thr);
        setParamPlain (pid (b, "range"), p.range);         setParamPlain (pid (b, "atk"), p.atk);
        setParamPlain (pid (b, "rel"), p.rel);             setParamPlain (pid (b, "mode"), (float) p.mode);
    }
}

void DynamicQ1Processor::switchAB (int slot)
{
    slot = juce::jlimit (0, 1, slot);
    if (slot == abSlot) return;
    abState[abSlot] = apvts.copyState();
    if (abState[slot].isValid()) apvts.replaceState (abState[slot].createCopy());
    abSlot = slot;
}

void DynamicQ1Processor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void DynamicQ1Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            currentPreset = (int) vt.getProperty ("preset", 0);
            apvts.replaceState (vt);
        }
}

juce::AudioProcessorEditor* DynamicQ1Processor::createEditor() { return new DynamicQ1Editor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new DynamicQ1Processor(); }
