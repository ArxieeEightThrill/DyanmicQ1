#pragma once
#include <JuceHeader.h>
#include "DSP.h"

struct BandPreset
{
    int type; float freq, gain, q; int slope; bool on, dyn; float thr, range, atk, rel; int mode;
};
struct Preset { juce::String name; std::array<BandPreset, dq::kNumBands> bands; };

class DynamicQ1Processor : public juce::AudioProcessor,
                           private juce::AsyncUpdater
{
public:
    DynamicQ1Processor();
    ~DynamicQ1Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Arsiix Dynamic Q1"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // presets & A/B
    static const std::vector<Preset>& presets();
    void applyPreset (int index);
    void switchAB (int slot);
    int getABSlot() const { return abSlot; }
    int currentPreset = 0;

    juce::UndoManager undoManager;
    juce::AudioProcessorValueTreeState apvts;

    // dibaca oleh GUI
    std::atomic<float> dynOffsetDb[dq::kNumBands];
    std::atomic<float> detLevelDb[dq::kNumBands];
    std::atomic<float> peakL { 0.f }, peakR { 0.f };
    std::atomic<int> soloBand { -1 }, listenBand { -1 };
    std::atomic<int> latencyNow { 0 };
    std::atomic<double> sampleRateNow { 44100.0 };
    dq::SpectrumFifo preFifo, postFifo;

    dq::BandSettings readBand (int b) const;
    void setParamPlain (const juce::String& id, float plainValue);

private:
    void handleAsyncUpdate() override;

    struct Stage { dq::Biquad f[2]; };
    struct BandRT
    {
        Stage stages[dq::kMaxStages];
        int nStages = 1;
        int lastType = -1, lastSlope = -1;
        double lastF = -1, lastG = -999, lastQ = -1;
        juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> freqSm, qSm;
        juce::SmoothedValue<float> gainSm, onSm;
        dq::Biquad det[2];
        double env = 0.0;
        bool wasActive = false;
    };

    struct ParamPtrs
    {
        std::atomic<float> *type, *freq, *gain, *q, *slope, *on, *dyn, *thr, *range, *atk, *rel, *mode, *dsrc, *dch;
    };

    void processSlice (float* L, float* R, const float* scL, const float* scR, int n);
    void runEq (float* L, float* R, int N, int osF, double fsEq, const dq::BandSettings* s);
    double autoGainDb (double fsEq) const;

    ParamPtrs pp[dq::kNumBands];
    std::atomic<float> *pOn, *pMix, *pOut, *pAuto, *pOs;

    BandRT bands[dq::kNumBands];
    std::unique_ptr<juce::dsp::Oversampling<float>> os2, os4;
    int activeOs = 0;
    double fs = 44100.0;
    int maxSlice = 512;

    std::vector<float> amt[dq::kNumBands];
    std::vector<float> dryL, dryR, monoTmp, listenL, listenR;
    dq::Biquad soloBp[2];
    int lastSolo = -1;

    juce::SmoothedValue<float> mixSm, outSm, autoSm;
    std::vector<float> dlyBuf[2];
    int dlyPos = 0, dlyLen = 0;
    int latencyApplied = 0;
    double lastFsEq = 0.0;

    juce::ValueTree abState[2];
    int abSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DynamicQ1Processor)
};
