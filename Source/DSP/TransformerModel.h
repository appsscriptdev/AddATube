#pragma once

#include <cmath>
#include <algorithm>

namespace addatube
{

class TransformerModel
{
public:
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

    // Processes one voltage sample normalized around nominal operating scale.
    // Returns saturated voltage; bypasses cleanly when bypassed == true.
    inline double process(double vIn, double drive01, bool bypassed, double nominalScale = 1.0) noexcept
    {
        if (bypassed || drive01 <= 1.0e-5)
        {
            flux *= fluxLeak;
            lastFluxSat = 0.0;
            return vIn;
        }

        const double drive = std::clamp(drive01, 0.0, 1.0);
        const double normIn = vIn / std::max(0.1, nominalScale);

        // Integrate magnetic flux (low frequencies build more flux, just like real iron)
        // Scale factor tuned so drive=1.0 hits ~30% flux saturation on 0 dBFS 60Hz sine
        const double fluxGain = (0.15 + 1.85 * drive * drive);
        flux = fluxLeak * flux + (1.0 - fluxLeak) * (normIn * fluxGain * 14.0);
        flux = std::clamp(flux, -6.0, 6.0);

        // Asymmetric core bias (subtle even-order iron hysteresis)
        const double asymFlux = flux + 0.09 * drive;
        const double t = std::tanh(asymFlux);
        const double muInc = 1.0 - t * t; // sech^2(flux) = incremental permeability

        // Blend linear permeability (1.0) with core-saturated permeability
        // Note: at small signal (flux ~ 0), muInc == 1.0, so gain == 1.0 (zero EQ!)
        const double satGain = (1.0 - drive * 0.75) + (drive * 0.75) * muInc;

        // Subtle odd-order winding/eddy soft knee on instantaneous peaks
        const double peakKnee = normIn / (1.0 + 0.12 * drive * normIn * normIn);
        const double vOut = (peakKnee * nominalScale) * satGain;

        lastFluxSat = std::clamp(std::abs(t), 0.0, 1.0);
        return vOut;
    }

    double getLastSaturation() const noexcept { return lastFluxSat; }

private:
    double fs = 48000.0;
    double fluxLeak = 0.9995;
    double flux = 0.0;
    double lastFluxSat = 0.0;
};

} // namespace addatube
