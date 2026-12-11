#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace vlp
{
// Configuración de cada estilo. clipT = 0 -> sin saturación previa.
struct StyleConfig { float attack, release, fastWeight, clipT, clipM; };

inline constexpr StyleConfig kStyles[4] =
{
    { 1.00f, 1.00f, 0.50f, 0.00f, 0.00f },   // Transparent: sin saturación, release adaptativo
    { 0.50f, 0.80f, 0.30f, 0.90f, 1.20f },   // Punchy: afeita picos con un clip suave y conserva el cuerpo
    { 1.00f, 1.30f, 0.40f, 0.60f, 1.60f },   // Warm: saturación suave tipo tanh, release más lento
    { 0.25f, 0.50f, 0.70f, 0.50f, 1.25f }    // Aggressive: ataque corto, release rápido, clip marcado
};

/*  Limitador brickwall con lookahead, trabajando a la tasa (sobremuestreada) que se le entregue.

    Cadena por canal:
      1) ganancia requerida  g = min(1, thr/|x|)
      2) (opcional) link de transitorios entre canales
      3) mínimo deslizante sobre la ventana de lookahead
      4) media móvil (boxcar) de longitud <= lookahead  -> "attack" (garantiza que el pico nunca pasa)
      5) release de dos etapas (rápida + lenta) y link de release
    El audio se retrasa exactamente el lookahead, así el pico y su reducción coinciden.         */
class LimiterCore
{
public:
    static constexpr int   kCap       = 32768;
    static constexpr int   kMask      = kCap - 1;
    static constexpr float kThreshold = 0.989f;       // ~ -0.1 dB de margen para el rizado del filtro de diezmado

    LimiterCore()
    {
        for (auto& c : ch)
        {
            c.delay.assign ((size_t) kCap, 0.0f);
            c.mbuf .assign ((size_t) kCap, 1.0f);
            c.sm.val.assign ((size_t) kCap, 1.0f);
            c.sm.id .assign ((size_t) kCap, 0);
        }
    }

    void prepare (double osRate) { fs = osRate; reset(); }

    void reset()
    {
        n = 0; Ls = 1;
        for (auto& c : ch)
        {
            std::fill (c.delay.begin(), c.delay.end(), 0.0f);
            std::fill (c.mbuf .begin(), c.mbuf .end(), 1.0f);
            c.sm.head = 0; c.sm.count = 0;
            c.sum = 1.0; c.slow = 1.0f; c.fast = 1.0f;
        }
    }

    // lookaheadOs: muestras de lookahead en el dominio sobremuestreado
    void setParams (int lookaheadOs, float attackMs, float releaseMs, int style, float transLink, float relLink)
    {
        L = std::clamp (lookaheadOs, 0, kCap - 4);
        const auto& cfg = kStyles[std::clamp (style, 0, 3)];
        clipT = cfg.clipT; clipM = cfg.clipM; fw = cfg.fastWeight;

        const int ls = std::clamp ((int) std::lround ((double) attackMs * cfg.attack * 0.001 * fs), 1, L + 1);
        if (ls != Ls) { Ls = ls; recomputeBoxSum(); }

        const double relS = std::max (1.0e-4, (double) releaseMs * cfg.release * 0.001);
        slowCoef = (float) std::exp (-1.0 / (relS * fs));
        fastCoef = (float) std::exp (-1.0 / (relS * 0.2 * fs));
        tl = std::clamp (transLink, 0.0f, 1.0f);
        rl = std::clamp (relLink,   0.0f, 1.0f);
    }

    // in/out: nCh (1 o 2) muestras. grMin = ganancia lineal mínima aplicada (1 = sin reducción)
    void processFrame (const float* in, float* out, int nCh, float& grMin)
    {
        float greq[2] { 1.0f, 1.0f };
        const int wi = (int) (n & kMask);

        for (int c = 0; c < nCh; ++c)
        {
            float x = in[c];
            if (clipT > 0.0f) x = softClip (x);
            ch[c].delay[(size_t) wi] = x;
            const float a = std::abs (x);
            greq[c] = a > kThreshold ? kThreshold / a : 1.0f;
        }

        const float gmin = nCh > 1 ? std::min (greq[0], greq[1]) : greq[0];
        float rc[2] { 1.0f, 1.0f };

        for (int c = 0; c < nCh; ++c)
        {
            auto& s = ch[c];
            const float gt = tl * gmin + (1.0f - tl) * greq[c];
            const float m  = s.sm.push (gt, n, L + 1);

            s.mbuf[(size_t) wi] = m;
            s.sum += (double) m - (double) s.mbuf[(size_t) ((n - Ls) & kMask)];
            const float bc = std::min (1.0f, (float) (s.sum / (double) Ls));

            s.slow = bc < s.slow ? bc : bc + slowCoef * (s.slow - bc);
            s.fast = bc < s.fast ? bc : bc + fastCoef * (s.fast - bc);
            rc[c]  = fw * s.fast + (1.0f - fw) * s.slow;      // siempre <= bc  -> brickwall garantizado
        }

        const float rmin = nCh > 1 ? std::min (rc[0], rc[1]) : rc[0];
        grMin = 1.0f;
        const int ri = (int) ((n - L) & kMask);

        for (int c = 0; c < nCh; ++c)
        {
            const float g = rl * rmin + (1.0f - rl) * rc[c];
            out[c] = ch[c].delay[(size_t) ri] * g;
            grMin = std::min (grMin, g);
        }
        ++n;
    }

private:
    struct SlidingMin
    {
        std::vector<float>   val;
        std::vector<int64_t> id;
        int head = 0, count = 0;

        float push (float x, int64_t idx, int window)
        {
            while (count > 0 && val[(size_t) ((head + count - 1) & kMask)] >= x) --count;
            const int pos = (head + count) & kMask;
            val[(size_t) pos] = x; id[(size_t) pos] = idx; ++count;
            while (id[(size_t) head] <= idx - window) { head = (head + 1) & kMask; --count; }
            return val[(size_t) head];
        }
    };

    struct Channel
    {
        std::vector<float> delay, mbuf;
        SlidingMin sm;
        double sum = 1.0;
        float slow = 1.0f, fast = 1.0f;
    };

    float softClip (float x) const
    {
        const float a = std::abs (x);
        if (a <= clipT) return x;
        const float s = clipM - clipT;
        return std::copysign (clipT + s * std::tanh ((a - clipT) / s), x);
    }

    void recomputeBoxSum()
    {
        for (auto& c : ch)
        {
            double s = 0.0;
            for (int k = 1; k <= Ls; ++k) s += (double) c.mbuf[(size_t) ((n - k) & kMask)];
            c.sum = s;
        }
    }

    Channel ch[2];
    double  fs = 48000.0;
    int64_t n  = 0;
    int     L = 0, Ls = 1;
    float   slowCoef = 0.999f, fastCoef = 0.99f, fw = 0.5f, tl = 1.0f, rl = 1.0f, clipT = 0.0f, clipM = 0.0f;
};
} // namespace vlp
