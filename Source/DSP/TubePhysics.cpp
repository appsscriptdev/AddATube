#include "TubePhysics.h"
#include <algorithm>

namespace addatube
{

namespace
{
inline double smoothPos(double x) noexcept
{
    constexpr double k = 12.0;
    return TubePhysics::safeSoftplus(k * x) / k;
}

inline double smoothPosDeriv(double x) noexcept
{
    constexpr double k = 12.0;
    return TubePhysics::safeSigmoid(k * x);
}

inline double fastTanh(double x) noexcept
{
    if (x >= 3.0) return 1.0;
    if (x <= -3.0) return -1.0;
    const double x2 = x * x;
    return x * (27.0 + x2) / (27.0 + 9.0 * x2);
}
} // namespace

double TubePhysics::computeGridCurrent(const KorenParams& p, double vgk, double emissionScale) noexcept
{
    const double v = vgk - p.gridOnsetV;
    if (v <= -0.5)
        return 0.0;
    const double vp = smoothPos(v);
    return p.gridConductionGain * emissionScale * vp * std::sqrt(vp + 1.0e-9);
}

TubeCurrentResult TubePhysics::evaluateTriode(const KorenParams& p,
                                              double vpk,
                                              double vgk,
                                              double emissionScale) noexcept
{
    TubeCurrentResult res;
    res.ig1 = computeGridCurrent(p, vgk, emissionScale);

    const double vpkSafe = std::max(0.0, vpk);
    if (vpkSafe <= 1.0e-6)
        return res;

    const double rad = std::sqrt(p.kvb + vpkSafe * vpkSafe);
    const double arg = p.kp * (1.0 / p.mu + (vgk + p.vct) / rad);
    const double spArg = safeSoftplus(arg);
    const double sigArg = safeSigmoid(arg);

    const double e1 = (vpkSafe / p.kp) * spArg;
    const double e1Pos = smoothPos(e1);
    const double dPos = smoothPosDeriv(e1);

    const double scale = (2.0 * emissionScale) / p.kg1;
    const double e1Eps = e1Pos + 1.0e-12;
    const double powVal = std::pow(e1Eps, p.ex);
    const double dPow_dE1 = p.ex * (powVal / e1Eps) * dPos;

    res.ip = scale * powVal;

    // Derivatives
    const double dE1_dVgk = (vpkSafe / rad) * sigArg;
    const double dArg_dVpk = p.kp * (-(vgk + p.vct) * vpkSafe / (rad * rad * rad));
    const double dE1_dVpk = (spArg / p.kp) + (vpkSafe / p.kp) * sigArg * dArg_dVpk;

    res.dIp_dVgk = scale * dPow_dE1 * dE1_dVgk;
    res.dIp_dVpk = std::max(0.0, scale * dPow_dE1 * dE1_dVpk);

    return res;
}

TubeCurrentResult TubePhysics::evaluatePentodeOrTetrode(const TubeSpec& spec,
                                                         double vpk,
                                                         double vg2k,
                                                         double vgk,
                                                         double screenToPlateBlend,
                                                         double emissionScale) noexcept
{
    const KorenParams& p = spec.primary;
    TubeCurrentResult res;
    res.ig1 = computeGridCurrent(p, vgk, emissionScale);

    const double vpkSafe = std::max(0.0, vpk);
    const double vg2Safe = std::max(0.0, vg2k);
    if (vpkSafe <= 1.0e-6 && vg2Safe <= 1.0e-6)
        return res;

    const double alpha = std::clamp(screenToPlateBlend, 0.0, 1.0);
    const double vg2Eff = (1.0 - alpha) * vg2Safe + alpha * vpkSafe;

    // Remote-cutoff Vari-Mu tail (e.g., 6BA6)
    double invMuEff = 1.0 / p.mu;
    if (p.variMuSlope > 0.0)
        invMuEff += p.variMuSlope * 0.045 * safeSoftplus(-vgk - 1.0);

    const double denom = vg2Eff + 1.0;
    const double arg = p.kp * (invMuEff + (vgk + p.vct) / denom);
    const double spArg = safeSoftplus(arg);
    const double sigArg = safeSigmoid(arg);

    const double e1 = (vg2Eff / p.kp) * spArg;
    const double e1Pos = smoothPos(e1);
    const double dPos = smoothPosDeriv(e1);

    const double e1Eps = e1Pos + 1.0e-12;
    const double powVal = std::pow(e1Eps, p.ex);
    const double invKg1 = (2.0 * emissionScale) / p.kg1;
    const double spaceCurrent = invKg1 * powVal;
    const double dSpace_dE1 = invKg1 * p.ex * (powVal / e1Eps) * dPos;

    // Knee characteristic: blended out smoothly as tube approaches triode-strapped mode
    const double invKvb = 1.0 / std::max(5.0, p.kvb);
    const double tanhKnee = fastTanh(vpkSafe * invKvb);
    const double dTanh_dVpk = (1.0 - tanhKnee * tanhKnee) * invKvb;

    double plateFactor = tanhKnee;
    double dPlate_dVpk = dTanh_dVpk;
    if (alpha > 1.0e-6)
    {
        const double triodeKnee = fastTanh(vpkSafe / 12.0);
        const double dTriodeKnee = (1.0 - triodeKnee * triodeKnee) / 12.0;
        plateFactor = (1.0 - alpha) * tanhKnee + alpha * triodeKnee;
        dPlate_dVpk = (1.0 - alpha) * dTanh_dVpk + alpha * dTriodeKnee;
    }

    const double earlyFactor = 1.0 + (1.0 - alpha) * (vpkSafe / p.vEarly);

    res.ip = spaceCurrent * plateFactor * earlyFactor;

    // Screen grid current rises sharply when plate drops below the knee
    const double screenSpace = (emissionScale / std::max(100.0, p.kg2)) * powVal;
    res.ig2 = screenSpace * (0.20 + 0.80 * (1.0 - tanhKnee)) * (1.0 - alpha);

    // Derivatives for Newton-Raphson
    const double dInvMu_dVgk = (p.variMuSlope > 0.0) ? (-p.variMuSlope * 0.045 * safeSigmoid(-vgk - 1.0)) : 0.0;
    const double dE1_dVgk = (vg2Eff * sigArg) * (dInvMu_dVgk + 1.0 / denom);
    res.dIp_dVgk = dSpace_dE1 * dE1_dVgk * plateFactor * earlyFactor;

    const double dEarly_dVpk = (1.0 - alpha) / p.vEarly;

    double dSpace_dVpk = 0.0;
    if (alpha > 0.0)
    {
        const double dArg_dVg2Eff = p.kp * (-(vgk + p.vct) / (denom * denom));
        const double dE1_dVg2Eff = (spArg / p.kp) + (vg2Eff / p.kp) * sigArg * dArg_dVg2Eff;
        dSpace_dVpk = dSpace_dE1 * dE1_dVg2Eff * alpha;
    }

    res.dIp_dVpk = std::max(0.0,
        dSpace_dVpk * plateFactor * earlyFactor
        + spaceCurrent * dPlate_dVpk * earlyFactor
        + spaceCurrent * plateFactor * dEarly_dVpk);

    return res;
}

TubeCurrentResult TubePhysics::evaluateGatedBeam(const KorenParams& p,
                                                 double vpk,
                                                 double vacc,
                                                 double vgk,
                                                 double quadBias,
                                                 double emissionScale) noexcept
{
    TubeCurrentResult res;
    res.ig1 = computeGridCurrent(p, vgk, emissionScale);

    const double vpkSafe = std::max(0.0, vpk);
    if (vpkSafe <= 1.0e-6)
        return res;

    // 6BN6 Gated-Beam transfer:
    // Limiter grid (vg1) sweeps the electron sheet across an aperture -> steep S-curve (0..1)
    // Quadrature grid (vg3, controlled by quadBias) shifts aperture threshold & gates beam current.
    const double vCenter = -1.6 + quadBias * 1.1;
    const double steepness = 1.65 + 0.45 * std::abs(quadBias);
    const double limArg = steepness * (vgk - vCenter);
    const double limGate = safeSigmoid(limArg);
    const double dLim_dVgk = steepness * limGate * (1.0 - limGate);

    // Quadrature grid aperture window (organic beam attenuation at extreme quad bias)
    const double quadWindow = std::max(0.22, 1.0 - 0.55 * quadBias * quadBias);

    // Accelerator grid space-charge scaling + plate knee
    const double accScale = std::pow(std::max(10.0, vacc) / 60.0, 1.15);
    const double maxBeamCurrent = (4.5e-3 * emissionScale) * accScale * quadWindow;

    const double knee = std::tanh(vpkSafe / 22.0);
    const double dKnee_dVpk = (1.0 - knee * knee) / 22.0;
    const double early = 1.0 + vpkSafe / 500.0;

    res.ip = maxBeamCurrent * limGate * knee * early;
    res.ig2 = 1.8e-3 * emissionScale * accScale * (1.0 - 0.5 * limGate);
    res.dIp_dVgk = maxBeamCurrent * dLim_dVgk * knee * early;
    res.dIp_dVpk = maxBeamCurrent * limGate * (dKnee_dVpk * early + knee / 500.0);

    return res;
}

double TubePhysics::evaluateDiodeCurrent(const KorenParams& p, double vAk, double emissionScale) noexcept
{
    const double v = vAk + p.vct;
    if (v <= -0.4)
        return 0.0;
    const double vp = smoothPos(v);
    // Child-Langmuir 3/2 power law with soft thermal emission saturation
    const double iRaw = (2.2e-3 * emissionScale) * vp * std::sqrt(vp + 1.0e-9) * (420.0 / std::max(100.0, p.kg1));
    const double iSat = 0.018 * emissionScale; // ~18 mA thermionic saturation ceiling
    return iSat * std::tanh(iRaw / iSat);
}

} // namespace addatube
