#include "TubeCircuit.h"
#include "TubeDatabase.h"
#include <algorithm>
#include <cmath>

namespace addatube
{

namespace
{
constexpr double kTwoPi = 6.28318530717958647692;
}

void TubeCircuit::prepare(double sampleRate) noexcept
{
    fs = std::max(8000.0, sampleRate);
    // 4.5 Hz DC blocker (< 0.05 dB attenuation at 20 Hz)
    dcBlockerCoeff = std::exp(-kTwoPi * 4.5 / fs);
    inTx.prepare(fs);
    outTx.prepare(fs);
    solveOperatingPoint();
    updateCachedCoeffs();
    reset();
}

void TubeCircuit::reset() noexcept
{
    inTx.reset();
    outTx.reset();
    dcBlockerX1 = 0.0;
    dcBlockerY1 = 0.0;
    diodeSagCap = 0.0;

    stateA.vGridCap = 0.0;
    stateA.vCathodeCap = op.vk0;
    stateA.vScreenCap = op.vg20;
    stateA.vPsuCap = params.plateVoltage;
    stateA.vMiller = 0.0;
    stateA.vOutCap = 0.0;
    stateA.lastVp = op.vp0;
    stateA.lastVkInst = op.vk0;

    stateB.vGridCap = 0.0;
    stateB.vCathodeCap = op.vk0B;
    stateB.vScreenCap = op.vg20;
    stateB.vPsuCap = params.plateVoltage;
    stateB.vMiller = 0.0;
    stateB.vOutCap = 0.0;
    stateB.lastVp = op.vp0B;
    stateB.lastVkInst = op.vk0B;

    lastSaturation = 0.0;
    lastGridCurrent = 0.0;
    lastBlueGlow = 0.0;
}

void TubeCircuit::setParams(const CircuitParams& newParams) noexcept
{
    if (params == newParams)
        return;

    const bool topologyChanged = (params.tubeType != newParams.tubeType)
                                || (params.topologyMode != newParams.topologyMode);
    params = newParams;
    solveOperatingPoint();
    updateCachedCoeffs();

    if (topologyChanged)
        reset();
}

void TubeCircuit::updateCachedCoeffs() noexcept
{
    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double dt = 1.0 / fs;
    cached.dt = dt;

    constexpr double cIn = 0.22e-6;
    constexpr double rGridLeak = 1.0e6;
    cached.capLeak = std::exp(-dt / (rGridLeak * cIn));

    cached.screenBlend = getScreenBlend();
    cached.emission = getEffectiveEmission();
    cached.rk = getEffectiveRk(spec);

    const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);
    cached.rlA = onlySecB ? 47000.0 : getEffectiveRl(spec);

    const double bypass = std::clamp(params.cathodeBypass, 0.0, 1.0);
    cached.rkUnbyp = cached.rk * (1.0 - bypass);
    cached.alphaCk = 1.0 - std::exp(-dt / 0.25);

    cached.rPsu = 200.0 + params.supplySag * 4500.0;
    cached.alphaPsu = 1.0 - std::exp(-dt / 0.15);

    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);
    cached.vScreenTarget = bPlus * spec.defaultVg2Ratio;
    cached.rScreen = 2200.0 + params.supplySag * 12000.0;
    cached.alphaScreen = 1.0 - std::exp(-dt / 0.12);

    auto computeMillerAlpha = [&](const KorenParams& kp) -> double
    {
        const double cGpEff_pF = (spec.topology == TubeTopology::Triode || spec.topology == TubeTopology::DissimilarDualTriode)
                                     ? kp.cGp_pF
                                     : (kp.cGp_pF + cached.screenBlend * 2.2);
        const double cMiller_F = (kp.cGk_pF + (1.0 + std::min(80.0, op.avStageA)) * cGpEff_pF) * 1.0e-12;
        const double tauMiller = std::max(1.0e-9, kp.rStop_Ohm * cMiller_F);
        return 1.0 - std::exp(-dt / tauMiller);
    };

    auto computeOutAlpha = [&](const KorenParams& kp, double rlVal) -> double
    {
        const double rOut = (op.rp * rlVal) / std::max(1.0, op.rp + rlVal);
        const double tauOut = std::max(1.0e-9, rOut * kp.cPk_pF * 1.0e-12);
        return 1.0 - std::exp(-dt / tauOut);
    };

    const KorenParams& kpA = onlySecB ? spec.secondary : spec.primary;
    cached.alphaMillerA = computeMillerAlpha(kpA);
    cached.alphaOutA = computeOutAlpha(kpA, cached.rlA);

    cached.alphaMillerB = computeMillerAlpha(spec.secondary);
    cached.alphaOutB = computeOutAlpha(spec.secondary, 47000.0);
}

double TubeCircuit::getScreenBlend() const noexcept
{
    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    if (!spec.supportsPentodeTriodeSwitch())
        return 0.0;

    switch (params.topologyMode)
    {
        case 1: return 0.40; // Ultralinear
        case 2: return 1.00; // Triode-Strapped
        default: return 0.00; // Pentode / Beam Tetrode
    }
}

double TubeCircuit::getEffectiveEmission() const noexcept
{
    const double h = std::clamp(params.heater, 0.30, 1.20);
    return std::pow(h, 1.45);
}

double TubeCircuit::getEffectiveRk(const TubeSpec& spec) const noexcept
{
    const double trim = std::clamp(params.biasTrim, -1.0, 1.0);
    return spec.defaultRkOhm * std::pow(2.4, -trim);
}

double TubeCircuit::getEffectiveRl(const TubeSpec& spec) const noexcept
{
    const double scale = std::clamp(params.loadScale, 0.25, 4.0);
    return spec.defaultLoadOhm * scale;
}

TubeCurrentResult TubeCircuit::evalStageTube(const TubeSpec& spec,
                                             bool useSecondary,
                                             double vpk,
                                             double vg2k,
                                             double vgk,
                                             double emission) const noexcept
{
    if (spec.topology == TubeTopology::Triode || spec.topology == TubeTopology::DissimilarDualTriode)
    {
        const KorenParams& kp = useSecondary ? spec.secondary : spec.primary;
        return TubePhysics::evaluateTriode(kp, vpk, vgk, emission);
    }

    if (spec.topology == TubeTopology::GatedBeam)
    {
        return TubePhysics::evaluateGatedBeam(spec.primary, vpk, vg2k, vgk, params.quadBias, emission);
    }

    return TubePhysics::evaluatePentodeOrTetrode(spec, vpk, vg2k, vgk, getScreenBlend(), emission);
}

double TubeCircuit::solveSingleStageInstant(const TubeSpec& spec,
                                            bool useSecondary,
                                            double vGridAc,
                                            double vBPlus,
                                            double vCathodeCap,
                                            double vScreen,
                                            double rl,
                                            double rkUnbyp,
                                            double ik0Ref,
                                            double& vpGuess,
                                            double& vkGuess,
                                            TubeCurrentResult& outRes,
                                            int maxIter,
                                            double tol) const noexcept
{
    const double emission = cached.emission;
    const bool isTxCoupled = spec.isOutputTransformerCoupled && !useSecondary;
    const double vpMax = isTxCoupled ? (2.4 * vBPlus) : vBPlus;

    double vp = std::clamp(vpGuess, 0.0, vpMax);
    double vkInst = (rkUnbyp > 1.0e-3) ? std::clamp(vkGuess, 0.0, vBPlus * 0.5) : vCathodeCap;

    for (int iter = 0; iter < maxIter; ++iter)
    {
        const double vpk = std::max(0.0, vp - vkInst);
        const double vg2k = std::max(0.0, vScreen - vkInst);
        outRes = evalStageTube(spec, useSecondary, vpk, vg2k, vGridAc - vkInst, emission);

        double g = 0.0;
        if (rkUnbyp > 1.0e-3)
        {
            const double ikNow = outRes.ip + outRes.ig2;
            g = vkInst - vCathodeCap - (ikNow - ik0Ref) * rkUnbyp;
            const double dg = 1.0 + (outRes.dIp_dVpk + outRes.dIp_dVgk) * rkUnbyp;
            vkInst = std::clamp(vkInst - g / std::max(1.0, dg), 0.0, vBPlus * 0.5);
        }

        const double f = isTxCoupled
            ? (vp - vBPlus + (outRes.ip - op.ip0) * rl)
            : (vp - vBPlus + outRes.ip * rl);

        if (std::abs(f) < tol && std::abs(g) < tol)
            break;

        const double df = 1.0 + outRes.dIp_dVpk * rl;

        const double step = std::clamp(f / std::max(1.0, df), -0.35 * vBPlus, 0.35 * vBPlus);
        vp = std::clamp(vp - step, 0.0, vpMax);
    }

    vpGuess = vp;
    vkGuess = vkInst;
    return vp;
}

void TubeCircuit::solveOperatingPoint() noexcept
{
    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);
    const double emission = getEffectiveEmission();
    cached.emission = emission;

    if (spec.topology == TubeTopology::DualDiode)
    {
        op.vp0 = 0.0;
        op.ip0 = 0.002 * emission;
        op.ik0 = op.ip0;
        op.vk0 = 0.0;
        op.vg20 = 0.0;
        op.vg0 = 0.0;
        op.rp = spec.defaultLoadOhm;

        const double dv = 0.002;
        auto evalDiodeOut = [&](double vIn) -> double
        {
            const double rSeries = getEffectiveRl(spec);
            if (params.topologyMode == 2)
            {
                const double i = TubePhysics::evaluateDiodeCurrent(spec.primary, vIn + 0.6, emission);
                return vIn - (i - TubePhysics::evaluateDiodeCurrent(spec.primary, 0.6, emission)) * 220.0;
            }
            double vNode = vIn;
            for (int k = 0; k < 6; ++k)
            {
                const double iPos = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode, emission);
                const double iNeg = (params.topologyMode == 0)
                    ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -vNode, emission)
                    : 0.0;
                const double f = (vNode - vIn) / rSeries + (iPos - iNeg);
                const double iPosP = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode + 1e-3, emission);
                const double iNegP = (params.topologyMode == 0)
                    ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -(vNode + 1e-3), emission)
                    : 0.0;
                const double df = (1.0 / rSeries) + ((iPosP - iNegP) - (iPos - iNeg)) * 1000.0;
                vNode -= std::clamp(f / std::max(1e-6, df), -2.0, 2.0);
            }
            return vNode;
        };
        const double yPlus = evalDiodeOut(dv);
        const double yMinus = evalDiodeOut(-dv);
        op.smallSignalGain = std::max(0.05, (yPlus - yMinus) / (2.0 * dv));
        return;
    }

    const double rScreen = 2200.0 + params.supplySag * 12000.0;

    auto solveSection = [&](bool useSecondary, double& outVp, double& outIp, double& outIk, double& outVk, double& outVg2, double& outRp)
    {
        const double rk = getEffectiveRk(spec);
        const double rl = useSecondary ? 47000.0 : getEffectiveRl(spec);
        const double vg2Nom = bPlus * spec.defaultVg2Ratio;
        const bool isTx = (spec.isOutputTransformerCoupled && !useSecondary);

        auto evalAtVk = [&](double vkTest, double& vpOut, double& vg2Out, TubeCurrentResult& resOut) -> double
        {
            double vp = bPlus * 0.58;
            double vg2 = vg2Nom;
            for (int inner = 0; inner < 14; ++inner)
            {
                const double vpk = std::max(0.5, vp - vkTest);
                const double vg2k = std::max(0.5, vg2 - vkTest);
                resOut = evalStageTube(spec, useSecondary, vpk, vg2k, -vkTest, emission);
                const double targetVg2 = std::max(1.0, vg2Nom - resOut.ig2 * rScreen);
                vg2 = 0.5 * vg2 + 0.5 * targetVg2;

                if (isTx)
                {
                    vp = std::max(1.0, bPlus - (resOut.ip + resOut.ig2) * 120.0);
                }
                else
                {
                    const double f = vp - bPlus + resOut.ip * rl;
                    const double df = 1.0 + resOut.dIp_dVpk * rl;
                    vp = std::clamp(vp - std::clamp(f / std::max(1.0, df), -0.4 * bPlus, 0.4 * bPlus), 0.5, bPlus);
                    if (std::abs(f) < 1.0e-5 && std::abs(targetVg2 - vg2) < 1.0e-4)
                        break;
                }
            }
            const double vpkF = std::max(0.5, vp - vkTest);
            const double vg2kF = std::max(0.5, vg2 - vkTest);
            resOut = evalStageTube(spec, useSecondary, vpkF, vg2kF, -vkTest, emission);
            vpOut = vp;
            vg2Out = vg2;
            return vkTest - (resOut.ip + resOut.ig2) * rk; // Monotonically increasing in vkTest
        };

        double lo = 0.0;
        double hi = bPlus * 0.45;
        double vpMid = bPlus * 0.58;
        double vg2Mid = vg2Nom;
        TubeCurrentResult res{};

        for (int b = 0; b < 34; ++b)
        {
            const double mid = 0.5 * (lo + hi);
            const double err = evalAtVk(mid, vpMid, vg2Mid, res);
            if (err < 0.0)
                lo = mid;
            else
                hi = mid;
            if ((hi - lo) < 1.0e-6)
                break;
        }

        const double vkFinal = 0.5 * (lo + hi);
        evalAtVk(vkFinal, vpMid, vg2Mid, res);

        outVp = vpMid;
        outIp = res.ip;
        outIk = res.ip + res.ig2;
        outVk = vkFinal;
        outVg2 = vg2Mid;
        outRp = (res.dIp_dVpk > 1.0e-9) ? (1.0 / res.dIp_dVpk) : 1.0e6;
    };

    const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);
    const bool dualCascade = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 0);

    solveSection(onlySecB, op.vp0, op.ip0, op.ik0, op.vk0, op.vg20, op.rp);
    op.vg0 = -op.vk0;

    auto measureStageGain = [&](bool useSec, double vpQ, double ikQ, double vkQ, double vg2Q) -> double
    {
        const double rl = useSec ? 47000.0 : getEffectiveRl(spec);
        const double rkUnbyp = getEffectiveRk(spec) * (1.0 - std::clamp(params.cathodeBypass, 0.0, 1.0));
        const double dv = 0.0005;
        double vpP = vpQ, vkP = vkQ;
        double vpM = vpQ, vkM = vkQ;
        TubeCurrentResult rP{}, rM{};
        // Note: solveSingleStageInstant expects ik0Ref for tx-coupled; here we temporarily match quiescent vpQ
        const double bPlusEff = (spec.isOutputTransformerCoupled && !useSec) ? vpQ : bPlus;
        solveSingleStageInstant(spec, useSec, dv, bPlusEff, vkQ, vg2Q, rl, rkUnbyp, ikQ, vpP, vkP, rP, 12, 1.0e-7);
        solveSingleStageInstant(spec, useSec, -dv, bPlusEff, vkQ, vg2Q, rl, rkUnbyp, ikQ, vpM, vkM, rM, 12, 1.0e-7);
        return (vpP - vpM) / (2.0 * dv);
    };

    const double avA = measureStageGain(onlySecB, op.vp0, op.ik0, op.vk0, op.vg20);
    op.avStageA = std::abs(avA);

    if (dualCascade)
    {
        double rpB = 7700.0;
        double vg2B = op.vg20;
        solveSection(true, op.vp0B, op.ip0B, op.ik0B, op.vk0B, vg2B, rpB);
        const double avB = measureStageGain(true, op.vp0B, op.ik0B, op.vk0B, vg2B);
        constexpr double interstagePad = 0.16;
        op.smallSignalGain = std::max(0.1, std::abs(avA * interstagePad * avB));
    }
    else
    {
        op.vp0B = op.vp0;
        op.ip0B = op.ip0;
        op.ik0B = op.ik0;
        op.vk0B = op.vk0;
        op.smallSignalGain = std::max(0.1, std::abs(avA));
    }
}

double TubeCircuit::processTriodeOrPentodeStage(const TubeSpec& spec,
                                                bool useSecondary,
                                                StageState& st,
                                                double vInVolts,
                                                double vp0Ref,
                                                double ik0Ref,
                                                double alphaMiller,
                                                double alphaOut,
                                                double& outSat,
                                                double& outGridI) noexcept
{
    const KorenParams& kp = useSecondary ? spec.secondary : spec.primary;
    const double rl = useSecondary ? 47000.0 : cached.rlA;
    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);

    // 1. Input coupling capacitor (0.22 uF into 1 MOhm, fc ~ 0.72 Hz -> zero low-cut)
    constexpr double invCin = 1.0 / 0.22e-6;
    const double vGridPrev = vInVolts - st.vGridCap;
    const double iGridEst = TubePhysics::computeGridCurrent(kp, vGridPrev - st.vCathodeCap, cached.emission);
    st.vGridCap = std::clamp(st.vGridCap * cached.capLeak + (iGridEst * invCin) * cached.dt, -20.0, 20.0);

    const double vGridRaw = vInVolts - st.vGridCap - iGridEst * kp.rStop_Ohm;

    // 2. Physical Miller Capacitance 1-pole RC filter
    st.vMiller += alphaMiller * (vGridRaw - st.vMiller);

    // 3. Solve implicit tube plate equation (with implicit unbypassed cathode degeneration)
    TubeCurrentResult res{};
    const double vp = solveSingleStageInstant(spec,
                                              useSecondary,
                                              st.vMiller,
                                              st.vPsuCap,
                                              st.vCathodeCap,
                                              st.vScreenCap,
                                              rl,
                                              cached.rkUnbyp,
                                              ik0Ref,
                                              st.lastVp,
                                              st.lastVkInst,
                                              res);

    // 4. Update dynamic node capacitors (Rk || Ck, PSU sag, Screen sag)
    const double ik = res.ip + res.ig2;
    st.vCathodeCap = std::clamp(st.vCathodeCap + cached.alphaCk * (ik * cached.rk - st.vCathodeCap), 0.0, bPlus * 0.5);

    const double vPsuDroop = bPlus - std::max(0.0, ik - ik0Ref) * cached.rPsu * params.supplySag;
    st.vPsuCap = std::clamp(st.vPsuCap + cached.alphaPsu * (vPsuDroop - st.vPsuCap), 15.0, bPlus);

    const double vScreenDroop = cached.vScreenTarget - res.ig2 * cached.rScreen;
    st.vScreenCap = std::clamp(st.vScreenCap + cached.alphaScreen * (vScreenDroop - st.vScreenCap), 5.0, bPlus);

    // 5. Output plate-to-cathode capacitance roll-off (C_pk against rp || RL)
    const double vpAc = vp - vp0Ref;
    st.vOutCap += alphaOut * (vpAc - st.vOutCap);

    // 6. Instantaneous physical saturation metric [0..1]
    const double linearPred = -op.avStageA * vInVolts;
    const double dev = std::abs(st.vOutCap - linearPred) / std::max(1.0, std::abs(linearPred) + 0.025 * bPlus);
    const double gridSat = std::tanh(res.ig1 * 4000.0);
    const double kneeProximity = (vp < 0.28 * bPlus) ? std::clamp((0.28 * bPlus - vp) / (0.28 * bPlus), 0.0, 1.0) : 0.0;
    outSat = std::clamp(0.55 * std::tanh(dev * 1.8) + 0.30 * gridSat + 0.25 * kneeProximity, 0.0, 1.0);
    outGridI = res.ig1;

    return st.vOutCap;
}

double TubeCircuit::processDiodeStage(const TubeSpec& spec, double vInVolts, double& outSat) noexcept
{
    const double emission = cached.emission;
    const double rSeries = cached.rlA;

    if (params.topologyMode == 2)
    {
        const double vDrop = vInVolts - diodeSagCap;
        const double iDiode = TubePhysics::evaluateDiodeCurrent(spec.primary, vDrop + 0.65, emission);
        const double alphaSag = 1.0 - std::exp(-cached.dt / (0.002 + params.supplySag * 0.04));
        diodeSagCap += alphaSag * (vInVolts * 0.35 - diodeSagCap);
        const double vOut = vInVolts - (iDiode - 0.001) * 180.0;
        outSat = std::clamp(std::tanh(iDiode * 120.0), 0.0, 1.0);
        return vOut;
    }

    double vNode = vInVolts;
    for (int iter = 0; iter < 5; ++iter)
    {
        const double iPos = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode, emission);
        const double iNeg = (params.topologyMode == 0)
            ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -vNode, emission)
            : 0.0;
        const double f = (vNode - vInVolts) / rSeries + (iPos - iNeg);

        const double iPosP = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode + 1e-3, emission);
        const double iNegP = (params.topologyMode == 0)
            ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -(vNode + 1e-3), emission)
            : 0.0;
        const double df = (1.0 / rSeries) + ((iPosP - iNegP) - (iPos - iNeg)) * 1000.0;

        if (std::abs(f) < 1.0e-5)
            break;
        vNode -= std::clamp(f / std::max(1e-6, df), -2.5, 2.5);
    }

    const double diff = std::abs(vInVolts - vNode);
    outSat = std::clamp(std::tanh(diff / std::max(0.2, spec.nominalDriveScaleV * 0.45)), 0.0, 1.0);
    return vNode;
}

double TubeCircuit::processSample(double inputSample) noexcept
{
    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double vScale = spec.nominalDriveScaleV;

    double vIn = inputSample * vScale;
    vIn = inTx.process(vIn, params.transformerDrive * 0.45, params.transformerBypass, vScale);

    double vOut = 0.0;
    double sat = 0.0;
    double gridI = 0.0;

    if (spec.topology == TubeTopology::DualDiode)
    {
        vOut = processDiodeStage(spec, vIn, sat);
    }
    else if (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 0)
    {
        double satA = 0.0, satB = 0.0, gA = 0.0, gB = 0.0;
        const double vStageA = processTriodeOrPentodeStage(spec, false, stateA, vIn, op.vp0, op.ik0,
                                                           cached.alphaMillerA, cached.alphaOutA, satA, gA);
        constexpr double interstagePad = 0.16;
        vOut = processTriodeOrPentodeStage(spec, true, stateB, vStageA * interstagePad, op.vp0B, op.ik0B,
                                           cached.alphaMillerB, cached.alphaOutB, satB, gB);
        sat = std::max(satA, satB);
        gridI = std::max(gA, gB);
    }
    else
    {
        const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);
        vOut = processTriodeOrPentodeStage(spec, onlySecB, stateA, vIn, op.vp0, op.ik0,
                                           cached.alphaMillerA, cached.alphaOutA, sat, gridI);
    }

    const double outTxDrive = spec.isOutputTransformerCoupled
                                  ? std::max(0.20, params.transformerDrive)
                                  : params.transformerDrive;
    const double outScale = vScale * std::max(0.2, op.smallSignalGain);
    vOut = outTx.process(vOut, outTxDrive, params.transformerBypass, outScale);

    if (spec.topology != TubeTopology::DualDiode)
        vOut = -vOut;

    const double yDc = vOut - dcBlockerX1 + dcBlockerCoeff * dcBlockerY1;
    dcBlockerX1 = vOut;
    dcBlockerY1 = yDc;

    const double gainNorm = params.autoGain ? (1.0 / (vScale * std::max(0.05, op.smallSignalGain))) : (1.0 / vScale);
    const double normalizedOut = yDc * gainNorm;

    const double txSat = std::max(inTx.getLastSaturation(), outTx.getLastSaturation());
    lastSaturation = std::clamp(std::max(sat, txSat * 0.85), 0.0, 1.0);
    lastGridCurrent = gridI;

    const bool highBPlusPower = (spec.isOutputTransformerCoupled && params.plateVoltage > 240.0);
    lastBlueGlow = highBPlusPower ? std::clamp((sat - 0.15) * 1.15, 0.0, 1.0) : 0.0;

    if (!std::isfinite(normalizedOut))
        return 0.0;
    return std::clamp(normalizedOut, -8.0, 8.0);
}

void TubeCircuit::sampleTransferCurve(float* outNormalizedY, int numPoints) const noexcept
{
    if (outNormalizedY == nullptr || numPoints <= 1)
        return;

    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double vScale = spec.nominalDriveScaleV;
    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);
    const double emission = cached.emission;
    const double normGain = params.autoGain ? (1.0 / (vScale * std::max(0.05, op.smallSignalGain))) : (1.0 / vScale);

    const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);
    const bool dualCascade = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 0);
    const double rlA = onlySecB ? 47000.0 : getEffectiveRl(spec);

    for (int i = 0; i < numPoints; ++i)
    {
        const double xNorm = -2.2 + 4.4 * (static_cast<double>(i) / static_cast<double>(numPoints - 1));
        const double vIn = xNorm * vScale;
        double vOut = 0.0;

        if (spec.topology == TubeTopology::DualDiode)
        {
            if (params.topologyMode == 2)
            {
                const double iD = TubePhysics::evaluateDiodeCurrent(spec.primary, vIn + 0.65, emission);
                vOut = vIn - (iD - TubePhysics::evaluateDiodeCurrent(spec.primary, 0.65, emission)) * 180.0;
            }
            else
            {
                double vNode = vIn;
                for (int k = 0; k < 5; ++k)
                {
                    const double iPos = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode, emission);
                    const double iNeg = (params.topologyMode == 0)
                        ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -vNode, emission)
                        : 0.0;
                    const double f = (vNode - vIn) / rlA + (iPos - iNeg);
                    const double iPosP = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode + 1e-3, emission);
                    const double iNegP = (params.topologyMode == 0)
                        ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -(vNode + 1e-3), emission)
                        : 0.0;
                    const double df = (1.0 / rlA) + ((iPosP - iNegP) - (iPos - iNeg)) * 1000.0;
                    vNode -= std::clamp(f / std::max(1e-6, df), -2.5, 2.5);
                }
                vOut = vNode;
            }
        }
        else
        {
            const double rkUnbyp = getEffectiveRk(spec) * (1.0 - std::clamp(params.cathodeBypass, 0.0, 1.0));
            double vpGuess = op.vp0, vkGuess = op.vk0;
            TubeCurrentResult resA{};
            const double vpA = solveSingleStageInstant(spec, onlySecB, vIn, bPlus, op.vk0, op.vg20, rlA, rkUnbyp, op.ik0, vpGuess, vkGuess, resA, 8, 1.0e-5);
            double vStage = -(vpA - op.vp0);

            if (dualCascade)
            {
                double vpGuessB = op.vp0B, vkGuessB = op.vk0B;
                TubeCurrentResult resB{};
                const double vpB = solveSingleStageInstant(spec, true, vStage * 0.16, bPlus, op.vk0B, op.vg20, 47000.0, rkUnbyp, op.ik0B, vpGuessB, vkGuessB, resB, 8, 1.0e-5);
                vStage = -(vpB - op.vp0B);
            }
            vOut = vStage;
        }

        outNormalizedY[i] = static_cast<float>(std::clamp(vOut * normGain, -2.5, 2.5));
    }
}

} // namespace addatube
