#pragma once
#include <JuceHeader.h>
#include <complex>
#include <array>

namespace dq
{
constexpr int kNumBands  = 6;
constexpr int kMaxStages = 8;
constexpr int kChunk     = 16;   // update koefisien tiap 16 sample

enum BandType { Bell = 0, LowShelf, HighShelf, LowCut, HighCut, Notch, NumTypes };

inline bool hasGain (int t) { return t == Bell || t == LowShelf || t == HighShelf; }
inline bool isCut   (int t) { return t == LowCut || t == HighCut; }
inline int  slopeStages (int idx) { static const int s[] { 1, 2, 3, 4, 6, 8 }; return s[juce::jlimit (0, 5, idx)]; }

struct Coefs { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0; };

// Transposed direct form II, presisi double -> stabil saat koefisien dimodulasi
struct Biquad
{
    Coefs c; double z1 = 0, z2 = 0;
    inline double process (double x) noexcept
    {
        const double y = c.b0 * x + z1;
        z1 = c.b1 * x - c.a1 * y + z2;
        z2 = c.b2 * x - c.a2 * y;
        return y;
    }
    void reset() noexcept { z1 = z2 = 0; }
};

inline Coefs norm (double b0, double b1, double b2, double a0, double a1, double a2)
{
    const double i = 1.0 / a0;
    return { b0 * i, b1 * i, b2 * i, a1 * i, a2 * i };
}

inline Coefs bandpassCoefs (double fs, double freq, double q)
{
    freq = juce::jlimit (5.0, fs * 0.49, freq);
    q = juce::jmax (0.05, q);
    const double w0 = juce::MathConstants<double>::twoPi * freq / fs;
    const double cw = std::cos (w0), alpha = std::sin (w0) / (2.0 * q);
    return norm (alpha, 0.0, -alpha, 1.0 + alpha, -2.0 * cw, 1.0 - alpha);
}

// Mengisi out[] dan mengembalikan jumlah stage
inline int designBand (int type, double fs, double freq, double gainDb, double q, int slopeIdx, Coefs* out)
{
    freq = juce::jlimit (5.0, fs * 0.49, freq);
    q = juce::jmax (0.05, q);
    const double w0 = juce::MathConstants<double>::twoPi * freq / fs;
    const double cw = std::cos (w0), sw = std::sin (w0);

    switch (type)
    {
        case Bell:
        {
            const double A = std::pow (10.0, gainDb / 40.0), al = sw / (2.0 * q);
            out[0] = norm (1 + al * A, -2 * cw, 1 - al * A, 1 + al / A, -2 * cw, 1 - al / A);
            return 1;
        }
        case LowShelf:
        {
            const double A = std::pow (10.0, gainDb / 40.0), al = sw / (2.0 * q), t = 2.0 * std::sqrt (A) * al;
            out[0] = norm (A * ((A + 1) - (A - 1) * cw + t), 2 * A * ((A - 1) - (A + 1) * cw), A * ((A + 1) - (A - 1) * cw - t),
                           (A + 1) + (A - 1) * cw + t, -2 * ((A - 1) + (A + 1) * cw), (A + 1) + (A - 1) * cw - t);
            return 1;
        }
        case HighShelf:
        {
            const double A = std::pow (10.0, gainDb / 40.0), al = sw / (2.0 * q), t = 2.0 * std::sqrt (A) * al;
            out[0] = norm (A * ((A + 1) + (A - 1) * cw + t), -2 * A * ((A - 1) + (A + 1) * cw), A * ((A + 1) + (A - 1) * cw - t),
                           (A + 1) - (A - 1) * cw + t, 2 * ((A - 1) - (A + 1) * cw), (A + 1) - (A - 1) * cw - t);
            return 1;
        }
        case LowCut:
        case HighCut:
        {
            const int n = slopeStages (slopeIdx), order = 2 * n;
            for (int k = 0; k < n; ++k)
            {
                const double qk = 1.0 / (2.0 * std::sin ((2 * k + 1) * juce::MathConstants<double>::pi / (2.0 * order)));
                const double al = sw / (2.0 * qk);
                if (type == LowCut)
                    out[k] = norm ((1 + cw) * 0.5, -(1 + cw), (1 + cw) * 0.5, 1 + al, -2 * cw, 1 - al);
                else
                    out[k] = norm ((1 - cw) * 0.5, 1 - cw, (1 - cw) * 0.5, 1 + al, -2 * cw, 1 - al);
            }
            return n;
        }
        case Notch:
        {
            const double al = sw / (2.0 * q);
            out[0] = norm (1, -2 * cw, 1, 1 + al, -2 * cw, 1 - al);
            return 1;
        }
        default: break;
    }
    out[0] = Coefs {};
    return 1;
}

inline double magnitudeSq (const Coefs& c, double w)
{
    const std::complex<double> z1 = std::polar (1.0, -w), z2 = std::polar (1.0, -2.0 * w);
    const auto num = c.b0 + c.b1 * z1 + c.b2 * z2;
    const auto den = 1.0 + c.a1 * z1 + c.a2 * z2;
    return std::norm (num) / juce::jmax (1.0e-30, std::norm (den));
}

// Respons (dB) satu band pada frekuensi f
inline double bandResponseDb (int type, double fs, double freq, double gainDb, double q, int slopeIdx, double atHz)
{
    Coefs c[kMaxStages];
    const int n = designBand (type, fs, freq, gainDb, q, slopeIdx, c);
    const double w = juce::MathConstants<double>::twoPi * juce::jlimit (1.0, fs * 0.499, atHz) / fs;
    double db = 0;
    for (int i = 0; i < n; ++i) db += 10.0 * std::log10 (juce::jmax (1.0e-30, magnitudeSq (c[i], w)));
    return db;
}


// ---- format teks parameter ----
inline double parseNum (const juce::String& s)
{
    const auto t = s.trim().toLowerCase();
    double v = t.getDoubleValue();
    if (t.contains ("k")) v *= 1000.0;
    return v;
}
inline juce::String fmtFreq (double f)
{
    if (f >= 1000.0) return juce::String (f / 1000.0, 2) + " kHz";
    if (f >= 100.0 || std::abs (f - std::round (f)) < 0.05) return juce::String (juce::roundToInt (f)) + " Hz";
    return juce::String (f, 1) + " Hz";
}
inline juce::String fmtDb (double v, bool plus)  { return (plus && v > 0.04 ? "+" : "") + juce::String (v, 1) + " dB"; }
inline juce::String fmtMs (double v)             { return (v < 10.0 ? juce::String (v, 1) : juce::String (juce::roundToInt (v))) + " ms"; }

// ID parameter: b1_freq ... b6_freq
inline juce::String pid (int band, const char* name) { return "b" + juce::String (band + 1) + "_" + name; }

struct BandSettings
{
    int type = 0, slope = 1, mode = 0, dsrc = 0, dch = 0;
    bool on = true, dyn = false;
    float freq = 1000, gain = 0, q = 1, thr = -24, range = -6, atk = 12, rel = 95;
};

// Lock-free FIFO untuk analyzer spektrum
struct SpectrumFifo
{
    static constexpr int cap = 16384;
    juce::AbstractFifo fifo { cap };
    std::array<float, cap> data {};

    void push (const float* src, int n)
    {
        int s1, z1, s2, z2;
        fifo.prepareToWrite (n, s1, z1, s2, z2);
        if (z1 > 0) std::copy (src, src + z1, data.begin() + s1);
        if (z2 > 0) std::copy (src + z1, src + z1 + z2, data.begin() + s2);
        fifo.finishedWrite (z1 + z2);
    }
    int pull (float* dst, int maxN)
    {
        const int n = juce::jmin (maxN, fifo.getNumReady());
        int s1, z1, s2, z2;
        fifo.prepareToRead (n, s1, z1, s2, z2);
        if (z1 > 0) std::copy (data.begin() + s1, data.begin() + s1 + z1, dst);
        if (z2 > 0) std::copy (data.begin() + s2, data.begin() + s2 + z2, dst + z1);
        fifo.finishedRead (z1 + z2);
        return z1 + z2;
    }
};
} // namespace dq
