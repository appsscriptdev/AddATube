#include "TubeCircuit.h"
#include "TubeDatabase.h"
#include <algorithm>
#include <cmath>

namespace addatube
{

namespace
{
constexpr double kTwoPi = 6.28318530717958647692;

inline double unwarpGridVoltage(int ix, int numX, double maxT, double warpScale) noexcept
{
    const double t = -maxT + (2.0 * maxT) * (static_cast<double>(ix) / static_cast<double>(numX - 1));
    return (t >= 0.0)
        ? (warpScale * t / (1.0 - t))
        : (warpScale * t / (1.0 + t));
}
} // namespace

void TubeCircuit::prepare(double sampleRate) noexcept
{
    fs = std::max(8000.0, sampleRate);
    // 4.5 Hz DC blocker (< 0.05 dB attenuation at 20 Hz)
    dcBlockerCoeff = std::exp(-kTwoPi * 4.5 / fs);
    inTx.prepare(fs);
    outTx.prepare(fs);
    solveOperatingPoint();
    updateCachedCoeffs();
    buildTables(params, ownedTables);
    activeTables = &ownedTables;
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

void TubeCircuit::setParams(const CircuitParams& newParams, const TubeCircuitTables* externalTables) noexcept
{
    if (externalTables != nullptr)
        activeTables = externalTables;

    if (params == newParams)
        return;

    const bool topologyChanged = (params.tubeType != newParams.tubeType)
                                || (params.topologyMode != newParams.topologyMode);
    params = newParams;
    solveOperatingPoint();
    updateCachedCoeffs();

    if (externalTables == nullptr)
    {
        buildTables(params, ownedTables);
        activeTables = &ownedTables;
    }
    else
    {
        activeTables = externalTables;
    }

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
    cached.alphaDiodeSag = 1.0 - std::exp(-dt / (0.002 + params.supplySag * 0.04));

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

void TubeCircuit::populateStageTable(const TubeSpec& spec,
                                     bool useSecondary,
                                     double rl,
                                     double rkUnbyp,
                                     double ik0Ref,
                                     double vk0Ref,
                                     double vg20Ref,
                                     double warpScale,
                                     TubeCircuitTables::StageTable& table) const noexcept
{
    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);
    table.warpScale = warpScale;
    table.bPlus = bPlus;
    table.invBPlus = 1.0 / bPlus;

    const bool hasScreen = (spec.topology != TubeTopology::Triode && spec.topology != TubeTopology::DissimilarDualTriode);

    for (int is = 0; is < TubeCircuitTables::kNumS; ++is)
    {
        const double psuRatio = TubeCircuitTables::kMinPsuRatio
            + (TubeCircuitTables::kMaxPsuRatio - TubeCircuitTables::kMinPsuRatio)
              * (static_cast<double>(is) / static_cast<double>(TubeCircuitTables::kNumS - 1));
        const double vPsu = std::max(15.0, bPlus * psuRatio);

        double vpGuess = vPsu * 0.60;
        double vkGuess = vk0Ref;

        for (int ix = 0; ix < TubeCircuitTables::kNumX; ++ix)
        {
            const double vGrid = unwarpGridVoltage(ix, TubeCircuitTables::kNumX, TubeCircuitTables::kMaxT, warpScale);
            TubeCurrentResult res{};
            const double vp = solveSingleStageInstant(spec, useSecondary, vGrid, vPsu, vk0Ref, vg20Ref,
                                                      rl, rkUnbyp, ik0Ref, vpGuess, vkGuess, res, 12, 1.0e-7);

            double dvp_dvg2 = 0.0;
            if (hasScreen)
            {
                double vpP = vpGuess, vkP = vkGuess;
                TubeCurrentResult resP{};
                const double dv = 0.5;
                const double vpDelta = solveSingleStageInstant(spec, useSecondary, vGrid, vPsu, vk0Ref, vg20Ref + dv,
                                                               rl, rkUnbyp, ik0Ref, vpP, vkP, resP, 6, 1.0e-6);
                dvp_dvg2 = (vpDelta - vp) / dv;
            }

            auto& cell = table.cells[static_cast<size_t>(is * TubeCircuitTables::kNumX + ix)];
            cell.vp = static_cast<float>(vp);
            cell.ip = static_cast<float>(res.ip);
            cell.ig2 = static_cast<float>(res.ig2);
            cell.dvp_dvg2 = static_cast<float>(dvp_dvg2);
        }
    }
}

void TubeCircuit::buildTables(const CircuitParams& targetParams, TubeCircuitTables& outTables) noexcept
{
    if (params != targetParams)
    {
        params = targetParams;
        solveOperatingPoint();
        updateCachedCoeffs();
    }

    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double vScale = spec.nominalDriveScaleV;

    if (spec.topology == TubeTopology::DualDiode)
    {
        outTables.hasDiodeTable = (params.topologyMode != 2);
        outTables.hasStageB = false;
        if (outTables.hasDiodeTable)
        {
            const double emission = cached.emission;
            const double rSeries = cached.rlA;
            outTables.diodeWarpScale = 2.0 * vScale;

            for (int ix = 0; ix < TubeCircuitTables::kDiodeX; ++ix)
            {
                const double vIn = unwarpGridVoltage(ix, TubeCircuitTables::kDiodeX, TubeCircuitTables::kMaxT, outTables.diodeWarpScale);
                double vNode = vIn;
                for (int iter = 0; iter < 12; ++iter)
                {
                    const double iPos = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode, emission);
                    const double iNeg = (params.topologyMode == 0)
                        ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -vNode, emission)
                        : 0.0;
                    const double f = (vNode - vIn) / rSeries + (iPos - iNeg);

                    const double iPosP = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode + 1e-4, emission);
                    const double iNegP = (params.topologyMode == 0)
                        ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -(vNode + 1e-4), emission)
                        : 0.0;
                    const double df = (1.0 / rSeries) + ((iPosP - iNegP) - (iPos - iNeg)) * 10000.0;

                    if (std::abs(f) < 1.0e-7)
                        break;
                    vNode -= std::clamp(f / std::max(1e-6, df), -2.5, 2.5);
                }
                outTables.diodeNode[static_cast<size_t>(ix)] = static_cast<float>(vNode);
            }
        }
        return;
    }

    outTables.hasDiodeTable = false;
    const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);
    const bool dualCascade = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 0);

    populateStageTable(spec, onlySecB, cached.rlA, cached.rkUnbyp, op.ik0, op.vk0, op.vg20,
                       2.5 * vScale, outTables.stageA);

    outTables.hasStageB = dualCascade;
    if (dualCascade)
    {
        populateStageTable(spec, true, 47000.0, cached.rkUnbyp, op.ik0B, op.vk0B, op.vg20,
                           10.0, outTables.stageB);
    }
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
            return vkTest - (resOut.ip + resOut.ig2) * rk;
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

void TubeCircuit::processBlock(float* samples, size_t numSamples) noexcept
{
    if (samples == nullptr || numSamples == 0)
        return;

    const TubeCircuitTables* tbl = (activeTables != nullptr) ? activeTables : &ownedTables;
    const auto& spec = TubeDatabase::getSpec(params.tubeType);
    const double vScale = spec.nominalDriveScaleV;
    const double bPlus = std::clamp(params.plateVoltage, 20.0, 480.0);
    const double emission = cached.emission;
    const double gainNorm = params.autoGain ? (1.0 / (vScale * std::max(0.05, op.smallSignalGain))) : (1.0 / vScale);

    const auto inBp = inTx.prepareBlockParams(params.transformerDrive * 0.45, params.transformerBypass, vScale);
    const double outTxDrive = spec.isOutputTransformerCoupled
                                  ? std::max(0.20, params.transformerDrive)
                                  : params.transformerDrive;
    const double outScale = vScale * std::max(0.2, op.smallSignalGain);
    const auto outBp = outTx.prepareBlockParams(outTxDrive, params.transformerBypass, outScale);

    const bool isDiode = (spec.topology == TubeTopology::DualDiode);
    const bool isCascade = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 0);
    const bool onlySecB = (spec.topology == TubeTopology::DissimilarDualTriode && params.topologyMode == 2);

    const double dcCoeff = dcBlockerCoeff;
    double dcX1 = dcBlockerX1;
    double dcY1 = dcBlockerY1;

    double maxDev = 0.0;
    double maxGridI = 0.0;
    double maxKneeProx = 0.0;
    double maxTxSat = 0.0;

    if (isDiode)
    {
        const bool isSeriesSag = (params.topologyMode == 2);
        const double alphaSag = cached.alphaDiodeSag;
        double sagCap = diodeSagCap;

        for (size_t n = 0; n < numSamples; ++n)
        {
            double vIn = static_cast<double>(samples[n]) * vScale;
            vIn = inTx.processFast(vIn, inBp, maxTxSat);

            double vOut = 0.0;
            if (isSeriesSag)
            {
                const double vDrop = vIn - sagCap;
                const double iDiode = TubePhysics::evaluateDiodeCurrent(spec.primary, vDrop + 0.65, emission);
                sagCap += alphaSag * (vIn * 0.35 - sagCap);
                vOut = vIn - (iDiode - 0.001) * 180.0;
                const double d = std::abs(vIn - vOut) / std::max(0.2, vScale * 0.45);
                if (d > maxDev) maxDev = d;
            }
            else
            {
                vOut = tbl->lookupDiode(vIn);
                const double d = std::abs(vIn - vOut) / std::max(0.2, vScale * 0.45);
                if (d > maxDev) maxDev = d;
            }

            vOut = outTx.processFast(vOut, outBp, maxTxSat);

            const double yDc = vOut - dcX1 + dcCoeff * dcY1;
            dcX1 = vOut;
            dcY1 = yDc;

            const double normOut = yDc * gainNorm;
            samples[n] = std::isfinite(normOut) ? static_cast<float>(std::clamp(normOut, -8.0, 8.0)) : 0.0f;
        }

        diodeSagCap = sagCap;
        dcBlockerX1 = dcX1;
        dcBlockerY1 = dcY1;

        const double sat = std::tanh(maxDev);
        lastSaturation = std::clamp(std::max(sat, maxTxSat * 0.85), 0.0, 1.0);
        lastGridCurrent = 0.0;
        lastBlueGlow = 0.0;
        return;
    }

    // Triode / Pentode / Tetrode / Gated-Beam / Dual Cascade
    const KorenParams& kpA = onlySecB ? spec.secondary : spec.primary;
    const KorenParams& kpB = spec.secondary;

    const float dtF = static_cast<float>(cached.dt);
    const float capLeakF = static_cast<float>(cached.capLeak);
    constexpr float invCinF = 1.0f / 0.22e-6f;
    const float rkF = static_cast<float>(cached.rk);
    const float rPsuF = static_cast<float>(cached.rPsu);
    const float supplySagF = static_cast<float>(params.supplySag);
    const float vScreenTargetF = static_cast<float>(cached.vScreenTarget);
    const float rScreenF = static_cast<float>(cached.rScreen);
    const float bPlusF = static_cast<float>(bPlus);
    const float vScaleF = static_cast<float>(vScale);

    const float alphaCk8F = static_cast<float>(1.0 - std::pow(1.0 - cached.alphaCk, 8.0));
    const float alphaPsu8F = static_cast<float>(1.0 - std::pow(1.0 - cached.alphaPsu, 8.0));
    const float alphaScreen8F = static_cast<float>(1.0 - std::pow(1.0 - cached.alphaScreen, 8.0));
    const bool hasScreen = (spec.topology != TubeTopology::Triode && spec.topology != TubeTopology::DissimilarDualTriode);

    const float alphaMillerAF = static_cast<float>(cached.alphaMillerA);
    const float alphaOutAF = static_cast<float>(cached.alphaOutA);
    const float rStopAF = static_cast<float>(kpA.rStop_Ohm);
    const float vp0AF = static_cast<float>(op.vp0);
    const float ik0AF = static_cast<float>(op.ik0);
    const float vk0AF = static_cast<float>(op.vk0);
    const float vg20RefF = static_cast<float>(op.vg20);
    const float avStageAF = static_cast<float>(op.avStageA);
    const float linearDenomBaseF = 0.025f * bPlusF;

    const float alphaMillerBF = static_cast<float>(cached.alphaMillerB);
    const float alphaOutBF = static_cast<float>(cached.alphaOutB);
    const float rStopBF = static_cast<float>(kpB.rStop_Ohm);
    const float vp0BF = static_cast<float>(op.vp0B);
    const float ik0BF = static_cast<float>(op.ik0B);
    const float vk0BF = static_cast<float>(op.vk0B);

    struct FloatStageState
    {
        float vGridCap, vCathodeCap, vScreenCap, vPsuCap, vMiller, vOutCap;
    };
    FloatStageState stA { static_cast<float>(stateA.vGridCap), static_cast<float>(stateA.vCathodeCap),
                          static_cast<float>(stateA.vScreenCap), static_cast<float>(stateA.vPsuCap),
                          static_cast<float>(stateA.vMiller), static_cast<float>(stateA.vOutCap) };
    FloatStageState stB { static_cast<float>(stateB.vGridCap), static_cast<float>(stateB.vCathodeCap),
                          static_cast<float>(stateB.vScreenCap), static_cast<float>(stateB.vPsuCap),
                          static_cast<float>(stateB.vMiller), static_cast<float>(stateB.vOutCap) };

    auto runStage = [&](const KorenParams& kp,
                        const TubeCircuitTables::StageTable& stbl,
                        FloatStageState& st,
                        float vInVolts,
                        float vp0Ref,
                        float ik0Ref,
                        float vk0Ref,
                        float alphaMiller,
                        float alphaOut,
                        float rStop,
                        bool updateSlowCaps) noexcept -> float
    {
        const float vgkEst = (vInVolts - st.vGridCap) - st.vCathodeCap;
        float iGridEst = 0.0f;
        if (vgkEst > static_cast<float>(kp.gridOnsetV) - 0.5f)
        {
            iGridEst = static_cast<float>(TubePhysics::computeGridCurrent(kp, static_cast<double>(vgkEst), emission));
            st.vGridCap = std::clamp(st.vGridCap * capLeakF + (iGridEst * invCinF) * dtF, -20.0f, 20.0f);
        }
        else
        {
            st.vGridCap *= capLeakF;
        }

        const float vGridRaw = vInVolts - st.vGridCap - iGridEst * rStop;
        st.vMiller += alphaMiller * (vGridRaw - st.vMiller);

        const float vGridEff = st.vMiller - (st.vCathodeCap - vk0Ref);
        float vp = 0.0f, ip = 0.0f, ig2 = 0.0f;
        if (hasScreen)
            stbl.lookupFloat<true>(vGridEff, st.vPsuCap, st.vScreenCap - vg20RefF, vp, ip, ig2);
        else
            stbl.lookupFloat<false>(vGridEff, st.vPsuCap, 0.0f, vp, ip, ig2);

        if (updateSlowCaps)
        {
            const float ik = ip + ig2;
            st.vCathodeCap = std::clamp(st.vCathodeCap + alphaCk8F * (ik * rkF - st.vCathodeCap), 0.0f, bPlusF * 0.5f);

            const float vPsuDroop = bPlusF - std::max(0.0f, ik - ik0Ref) * rPsuF * supplySagF;
            st.vPsuCap = std::clamp(st.vPsuCap + alphaPsu8F * (vPsuDroop - st.vPsuCap), 15.0f, bPlusF);

            if (hasScreen)
            {
                const float vScreenDroop = vScreenTargetF - ig2 * rScreenF;
                st.vScreenCap = std::clamp(st.vScreenCap + alphaScreen8F * (vScreenDroop - st.vScreenCap), 5.0f, bPlusF);
            }
        }

        const float vpAc = vp - vp0Ref;
        st.vOutCap += alphaOut * (vpAc - st.vOutCap);

        const float linearPred = -avStageAF * vInVolts;
        const double dev = std::abs(static_cast<double>(st.vOutCap - linearPred))
                         / std::max(1.0, std::abs(static_cast<double>(linearPred)) + static_cast<double>(linearDenomBaseF));
        if (dev > maxDev) maxDev = dev;
        if (static_cast<double>(iGridEst) > maxGridI) maxGridI = static_cast<double>(iGridEst);
        if (vp < 0.28f * bPlusF)
        {
            const double kpProx = static_cast<double>((0.28f * bPlusF - vp) / (0.28f * bPlusF));
            if (kpProx > maxKneeProx) maxKneeProx = kpProx;
        }

        return st.vOutCap;
    };

    for (size_t n = 0; n < numSamples; ++n)
    {
        const bool updateSlow = ((n & 7u) == 0u);
        double vIn = static_cast<double>(samples[n] * vScaleF);
        vIn = inTx.processFast(vIn, inBp, maxTxSat);

        float vOutF = runStage(kpA, tbl->stageA, stA, static_cast<float>(vIn), vp0AF, ik0AF, vk0AF, alphaMillerAF, alphaOutAF, rStopAF, updateSlow);
        if (isCascade)
        {
            constexpr float interstagePad = 0.16f;
            vOutF = runStage(kpB, tbl->stageB, stB, vOutF * interstagePad, vp0BF, ik0BF, vk0BF, alphaMillerBF, alphaOutBF, rStopBF, updateSlow);
        }

        double vOut = outTx.processFast(static_cast<double>(vOutF), outBp, maxTxSat);
        vOut = -vOut;

        const double yDc = vOut - dcX1 + dcCoeff * dcY1;
        dcX1 = vOut;
        dcY1 = yDc;

        samples[n] = static_cast<float>(std::clamp(yDc * gainNorm, -8.0, 8.0));
    }

    stateA.vGridCap = stA.vGridCap; stateA.vCathodeCap = stA.vCathodeCap; stateA.vScreenCap = stA.vScreenCap;
    stateA.vPsuCap = stA.vPsuCap;   stateA.vMiller = stA.vMiller;         stateA.vOutCap = stA.vOutCap;
    stateB.vGridCap = stB.vGridCap; stateB.vCathodeCap = stB.vCathodeCap; stateB.vScreenCap = stB.vScreenCap;
    stateB.vPsuCap = stB.vPsuCap;   stateB.vMiller = stB.vMiller;         stateB.vOutCap = stB.vOutCap;
    dcBlockerX1 = dcX1;
    dcBlockerY1 = dcY1;

    const double stageSat = std::clamp(0.55 * std::tanh(maxDev * 1.8)
                                       + 0.30 * std::tanh(maxGridI * 4000.0)
                                       + 0.25 * std::clamp(maxKneeProx, 0.0, 1.0), 0.0, 1.0);
    lastSaturation = std::clamp(std::max(stageSat, maxTxSat * 0.85), 0.0, 1.0);
    lastGridCurrent = maxGridI;

    const bool highBPlusPower = (spec.isOutputTransformerCoupled && params.plateVoltage > 240.0);
    lastBlueGlow = highBPlusPower ? std::clamp((stageSat - 0.15) * 1.15, 0.0, 1.0) : 0.0;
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

    constexpr double invCin = 1.0 / 0.22e-6;
    const double vGridPrev = vInVolts - st.vGridCap;
    const double iGridEst = TubePhysics::computeGridCurrent(kp, vGridPrev - st.vCathodeCap, cached.emission);
    st.vGridCap = std::clamp(st.vGridCap * cached.capLeak + (iGridEst * invCin) * cached.dt, -20.0, 20.0);

    const double vGridRaw = vInVolts - st.vGridCap - iGridEst * kp.rStop_Ohm;
    st.vMiller += alphaMiller * (vGridRaw - st.vMiller);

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
                                              res,
                                              10,
                                              1.0e-6);

    const double ik = res.ip + res.ig2;
    st.vCathodeCap = std::clamp(st.vCathodeCap + cached.alphaCk * (ik * cached.rk - st.vCathodeCap), 0.0, bPlus * 0.5);

    const double vPsuDroop = bPlus - std::max(0.0, ik - ik0Ref) * cached.rPsu * params.supplySag;
    st.vPsuCap = std::clamp(st.vPsuCap + cached.alphaPsu * (vPsuDroop - st.vPsuCap), 15.0, bPlus);

    const double vScreenDroop = cached.vScreenTarget - res.ig2 * cached.rScreen;
    st.vScreenCap = std::clamp(st.vScreenCap + cached.alphaScreen * (vScreenDroop - st.vScreenCap), 5.0, bPlus);

    const double vpAc = vp - vp0Ref;
    st.vOutCap += alphaOut * (vpAc - st.vOutCap);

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
        diodeSagCap += cached.alphaDiodeSag * (vInVolts * 0.35 - diodeSagCap);
        const double vOut = vInVolts - (iDiode - 0.001) * 180.0;
        outSat = std::clamp(std::tanh(iDiode * 120.0), 0.0, 1.0);
        return vOut;
    }

    double vNode = vInVolts;
    for (int iter = 0; iter < 12; ++iter)
    {
        const double iPos = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode, emission);
        const double iNeg = (params.topologyMode == 0)
            ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -vNode, emission)
            : 0.0;
        const double f = (vNode - vInVolts) / rSeries + (iPos - iNeg);

        const double iPosP = TubePhysics::evaluateDiodeCurrent(spec.primary, vNode + 1e-4, emission);
        const double iNegP = (params.topologyMode == 0)
            ? TubePhysics::evaluateDiodeCurrent(spec.secondary, -(vNode + 1e-4), emission)
            : 0.0;
        const double df = (1.0 / rSeries) + ((iPosP - iNegP) - (iPos - iNeg)) * 10000.0;

        if (std::abs(f) < 1.0e-7)
            break;
        vNode -= std::clamp(f / std::max(1e-6, df), -2.5, 2.5);
    }

    const double diff = std::abs(vInVolts - vNode);
    outSat = std::clamp(std::tanh(diff / std::max(0.2, spec.nominalDriveScaleV * 0.45)), 0.0, 1.0);
    return vNode;
}

double TubeCircuit::processSampleDirect(double inputSample) noexcept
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
