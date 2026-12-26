#pragma once

#include <cmath>
#include <algorithm>

namespace addatube
{

class TransformerModel
{
public:
    struct BlockParams
    {
        bool active = false;
        double drive = 0.0;
        double invNominalScale = 1.0;
        double fluxScale = 0.0;
        double asymOffset = 0.0;
        double satWeight = 0.0;
        double kneeCoeff = 0.0;
        double nominalScale = 1.0;
    };

    void prepare(double sampleRate) noexcept
    {
        fs = std::max(8000.0, sampleRate);
        // 4.0 Hz flux bleed pole (Faraday integration below audio band, zero linear EQ)
        constexpr double twoPi = 6.28318530717958647692;
        fluxLeak = std::exp(-twoPi * 4.0 / fs);
        reset();
    }

    void reset() noexcept
    {
        flux = 0.0;
        lastFluxSat = 0.0;
    }

    inline BlockParams prepareBlockParams(double drive01, bool bypassed, double nominalScale) const noexcept
    {
        BlockParams bp;
        if (bypassed || drive01 <= 1.0e-5)
            return bp;

        bp.active = true;
        bp.drive = std::clamp(drive01, 0.0, 1.0);
        bp.nominalScale = std::max(0.1, nominalScale);
        bp.invNominalScale = 1.0 / bp.nominalScale;
        const double fluxGain = 0.15 + 1.85 * bp.drive * bp.drive;
        bp.fluxScale = (1.0 - fluxLeak) * (fluxGain * 14.0);
        bp.asymOffset = 0.09 * bp.drive;
        bp.satWeight = bp.drive * 0.75;
        bp.kneeCoeff = 0.12 * bp.drive;
        return bp;
    }

    static inline double fastTanh(double x) noexcept
    {
        if (x >= 3.0) return 1.0;
        if (x <= -3.0) return -1.0;
        const double x2 = x * x;
        return x * (27.0 + x2) / (27.0 + 9.0 * x2);
    }

    inline double processFast(double vIn, const BlockParams& bp, double& maxFluxSat) noexcept
    {
        if (!bp.active)
        {
            flux *= fluxLeak;
            return vIn;
        }

        const double normIn = vIn * bp.invNominalScale;
        flux = std::clamp(fluxLeak * flux + bp.fluxScale * normIn, -6.0, 6.0);

        const double t = fastTanh(flux + bp.asymOffset);
        const double muInc = 1.0 - t * t;
        const double satGain = (1.0 - bp.satWeight) + bp.satWeight * muInc;

        const double peakKnee = normIn / (1.0 + bp.kneeCoeff * normIn * normIn);
        const double absT = std::abs(t);
        if (absT > maxFluxSat)
            maxFluxSat = absT;
        lastFluxSat = absT;
        return (peakKnee * bp.nominalScale) * satGain;
    }

    // Legacy single-sample path kept for direct solver verification
    inline double process(double vIn, double drive01, bool bypassed, double nominalScale = 1.0) noexcept
    {
        const auto bp = prepareBlockParams(drive01, bypassed, nominalScale);
        double tmpMax = 0.0;
        if (!bp.active)
            lastFluxSat = 0.0;
        return processFast(vIn, bp, tmpMax);
    }

    double getLastSaturation() const noexcept { return lastFluxSat; }

private:
    double fs = 48000.0;
    double fluxLeak = 0.9995;
    double flux = 0.0;
    double lastFluxSat = 0.0;
};

} // namespace addatube
