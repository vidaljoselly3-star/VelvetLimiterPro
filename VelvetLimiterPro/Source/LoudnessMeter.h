#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <algorithm>

namespace vlp
{
/*  Medidor de sonoridad ITU-R BS.1770-4 / EBU R128:
    K-weighting (shelf + RLB), Short-Term (ventana de 3 s) e Integrated (doble compuerta -70 LUFS / -10 LU). */
class LoudnessMeter
{
public:
    void prepare (double sampleRate, int)
    {
        fs = sampleRate;
        blockLen = std::max (1, (int) std::lround (0.1 * fs));
        makeKWeighting();
        clearAll();
    }

    void requestReset() { resetFlag.store (true); }

    float getShortTerm()  const { return shortTerm.load  (std::memory_order_relaxed); }
    float getIntegrated() const { return integrated.load (std::memory_order_relaxed); }

    void process (const float* const* data, int numCh, int numSamples)
    {
        if (resetFlag.exchange (false)) clearAll();

        for (int i = 0; i < numSamples; ++i)
        {
            for (int c = 0; c < numCh && c < 2; ++c)
            {
                const double y = s2[c].process (s1[c].process ((double) data[c][i]));
                sumSq += y * y;
            }
            if (++blockCount >= blockLen) finishBlock();
        }
    }

private:
    struct Biquad
    {
        double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
        inline double process (double x)
        {
            const double y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
        void clear() { z1 = z2 = 0; }
    };

    static constexpr double kPi = 3.14159265358979323846;
    static constexpr int kShortBlocks = 30;      // 30 x 100 ms = 3 s
    static constexpr int kBins = 1000;           // -70 .. +30 LUFS, 0.1 LU

    void makeKWeighting()
    {
        Biquad a, b;
        {
            const double f0 = 1681.974450955533, G = 3.999843853973347, Q = 0.7071752369554196;
            const double K = std::tan (kPi * f0 / fs), Vh = std::pow (10.0, G / 20.0), Vb = std::pow (Vh, 0.4996667741545416);
            const double a0 = 1.0 + K / Q + K * K;
            a.b0 = (Vh + Vb * K / Q + K * K) / a0;
            a.b1 = 2.0 * (K * K - Vh) / a0;
            a.b2 = (Vh - Vb * K / Q + K * K) / a0;
            a.a1 = 2.0 * (K * K - 1.0) / a0;
            a.a2 = (1.0 - K / Q + K * K) / a0;
        }
        {
            const double f0 = 38.13547087602444, Q = 0.5003270373238773;
            const double K = std::tan (kPi * f0 / fs);
            const double a0 = 1.0 + K / Q + K * K;
            b.b0 = 1.0; b.b1 = -2.0; b.b2 = 1.0;
            b.a1 = 2.0 * (K * K - 1.0) / a0;
            b.a2 = (1.0 - K / Q + K * K) / a0;
        }
        s1[0] = s1[1] = a;
        s2[0] = s2[1] = b;
    }

    void clearAll()
    {
        for (auto& f : s1) f.clear();
        for (auto& f : s2) f.clear();
        sumSq = 0.0; blockCount = 0; filled = 0; writePos = 0;
        blocks.fill (0.0);
        histCount.fill (0); histEnergy.fill (0.0);
        shortTerm.store (-100.0f); integrated.store (-100.0f);
    }

    static double toLufs (double e) { return e > 1.0e-12 ? -0.691 + 10.0 * std::log10 (e) : -100.0; }

    void finishBlock()
    {
        const double e = sumSq / (double) blockLen;
        sumSq = 0.0; blockCount = 0;

        blocks[(size_t) writePos] = e;
        writePos = (writePos + 1) % kShortBlocks;
        filled = std::min (filled + 1, kShortBlocks);

        double acc = 0.0;
        for (int k = 0; k < filled; ++k) acc += blocks[(size_t) k];
        shortTerm.store ((float) toLufs (acc / (double) filled));

        if (filled >= 4)                              // bloque de 400 ms, solape 75 %
        {
            double e400 = 0.0;
            for (int k = 1; k <= 4; ++k) e400 += blocks[(size_t) ((writePos - k + kShortBlocks) % kShortBlocks)];
            e400 /= 4.0;

            const double l = toLufs (e400);
            if (l > -70.0)
            {
                const int bin = std::clamp ((int) ((l + 70.0) * 10.0), 0, kBins - 1);
                ++histCount[(size_t) bin];
                histEnergy[(size_t) bin] += e400;
                updateIntegrated();
            }
        }
    }

    void updateIntegrated()
    {
        double sumE = 0.0; long long cnt = 0;
        for (int b = 0; b < kBins; ++b) { sumE += histEnergy[(size_t) b]; cnt += histCount[(size_t) b]; }
        if (cnt == 0) { integrated.store (-100.0f); return; }

        const double relThr = toLufs (sumE / (double) cnt) - 10.0;
        const int startBin = std::clamp ((int) std::ceil ((relThr + 70.0) * 10.0), 0, kBins - 1);

        double e2 = 0.0; long long c2 = 0;
        for (int b = startBin; b < kBins; ++b) { e2 += histEnergy[(size_t) b]; c2 += histCount[(size_t) b]; }
        integrated.store (c2 > 0 ? (float) toLufs (e2 / (double) c2) : -100.0f);
    }

    double fs = 48000.0;
    int blockLen = 4800, blockCount = 0, filled = 0, writePos = 0;
    double sumSq = 0.0;
    Biquad s1[2], s2[2];
    std::array<double, kShortBlocks> blocks {};
    std::array<long long, kBins> histCount {};
    std::array<double, kBins> histEnergy {};
    std::atomic<float> shortTerm { -100.0f }, integrated { -100.0f };
    std::atomic<bool> resetFlag { false };
};
} // namespace vlp
