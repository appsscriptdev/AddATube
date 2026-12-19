#pragma once

#include "TubeSpec.h"
#include <cmath>

namespace addatube
{

struct TubeCurrentResult
{
    double ip = 0.0;        // Plate current (A)
    double ig2 = 0.0;       // Screen grid current (A)
    double ig1 = 0.0;       // Control grid current (A)
    double dIp_dVpk = 0.0;  // Partial derivative dIp / dVpk (A/V)
    double dIp_dVgk = 0.0;  // Partial derivative dIp / dVgk (A/V)
};

class TubePhysics
{
public:
    static inline double safeSoftplus(double x) noexcept
    {
        if (x > 30.0)
            return x;
        if (x < -30.0)
            return std::exp(x);
        return std::log1p(std::exp(x));
    }

    static inline double safeSigmoid(double x) noexcept
    {
        if (x > 30.0)
            return 1.0;
        if (x < -30.0)
            return std::exp(x);
        return 1.0 / (1.0 + std::exp(-x));
    }

    static double computeGridCurrent(const KorenParams& p, double vgk, double emissionScale) noexcept;

    static TubeCurrentResult evaluateTriode(const KorenParams& p, double vpk, double vgk, double emissionScale) noexcept;

    static TubeCurrentResult evaluatePentodeOrTetrode(const TubeSpec& spec,
                                                      double vpk,
                                                      double vg2k,
                                                      double vgk,
                                                      double screenToPlateBlend,
                                                      double emissionScale) noexcept;

    static TubeCurrentResult evaluateGatedBeam(const KorenParams& p,
                                               double vpk,
                                               double vacc,
                                               double vgk,
                                               double quadBias,
                                               double emissionScale) noexcept;

    static double evaluateDiodeCurrent(const KorenParams& p, double vAk, double emissionScale) noexcept;
};

} // namespace addatube
