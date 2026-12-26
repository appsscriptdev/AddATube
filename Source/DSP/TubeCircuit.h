#pragma once

#include "TubeSpec.h"
#include "TubePhysics.h"
#include "TransformerModel.h"
#include <array>
#include <cstddef>

namespace addatube
{

struct CircuitParams
{
    TubeType tubeType = TubeType::EF86;
    int topologyMode = 0;
    double plateVoltage = 250.0;
    double biasTrim = 0.0;
    double loadScale = 1.0;
    double cathodeBypass = 0.70;
    double supplySag = 0.25;
    double heater = 1.0;
    double transformerDrive = 0.15;
    bool transformerBypass = false;
    double quadBias = 0.0;
    bool autoGain = true;

    bool operator==(const CircuitParams& o) const noexcept
    {
        auto eq = [](double a, double b) noexcept { return std::abs(a - b) <= 1.0e-12; };
        return tubeType == o.tubeType
            && topologyMode == o.topologyMode
            && eq(plateVoltage, o.plateVoltage)
            && eq(biasTrim, o.biasTrim)
            && eq(loadScale, o.loadScale)
            && eq(cathodeBypass, o.cathodeBypass)
            && eq(supplySag, o.supplySag)
            && eq(heater, o.heater)
            && eq(transformerDrive, o.transformerDrive)
            && transformerBypass == o.transformerBypass
            && eq(quadBias, o.quadBias)
            && autoGain == o.autoGain;
    }
    bool operator!=(const CircuitParams& o) const noexcept { return !(*this == o); }
};

struct OperatingPoint
{
    double vp0 = 150.0;
    double ip0 = 0.002;
    double ik0 = 0.002;
    double vk0 = 1.5;
    double vg20 = 100.0;
    double vg0 = -1.5;
    double smallSignalGain = 10.0;
    double rp = 50000.0;
    double avStageA = 1.0;
    double vp0B = 150.0;
    double ip0B = 0.002;
    double ik0B = 0.002;
    double vk0B = 1.5;
};

struct TubeCircuitTables
{
    static constexpr int kNumX = 256;
    static constexpr int kNumS = 9;
    static constexpr int kDiodeX = 512;
    static constexpr double kMaxT = 0.988;
    static constexpr double kMinPsuRatio = 0.40;
    static constexpr double kMaxPsuRatio = 1.00;

    struct alignas(16) Cell
    {
        float vp = 0.0f;
        float ip = 0.0f;
        float ig2 = 0.0f;
        float dvp_dvg2 = 0.0f;
    };

    struct StageTable
    {
        std::array<Cell, kNumS * kNumX> cells {};
        double warpScale = 10.0;
        double bPlus = 250.0;
        double invBPlus = 1.0 / 250.0;

        template <bool HasScreen>
        inline void lookupFloat(float vG, float vPsu, float vScreenDelta,
                                float& outVp, float& outIp, float& outIg2) const noexcept
        {
            const float ws = static_cast<float>(warpScale);
            const float maxTf = static_cast<float>(kMaxT);
            const float t = std::clamp(vG / (std::abs(vG) + ws), -maxTf, maxTf);
            const float fx = ((t + maxTf) * (0.5f / maxTf)) * static_cast<float>(kNumX - 1);
            const int ix = std::clamp(static_cast<int>(fx), 0, kNumX - 2);
            const float tx = fx - static_cast<float>(ix);

            const float psuNorm = std::clamp(
                (vPsu * static_cast<float>(invBPlus) - static_cast<float>(kMinPsuRatio))
                    * static_cast<float>(1.0 / (kMaxPsuRatio - kMinPsuRatio)),
                0.0f, 1.0f);
            const float fs = psuNorm * static_cast<float>(kNumS - 1);
            const int is = std::clamp(static_cast<int>(fs), 0, kNumS - 2);
            const float ts = fs - static_cast<float>(is);

            const Cell* row0 = &cells[static_cast<size_t>(is * kNumX)];
            const Cell* row1 = &cells[static_cast<size_t>((is + 1) * kNumX)];

            const int im1 = std::max(0, ix - 1);
            const int ip2 = std::min(kNumX - 1, ix + 2);
            const float tx2 = tx * tx;
            const float tx3 = tx2 * tx;

            const float p0 = row0[im1].vp + ts * (row1[im1].vp - row0[im1].vp);
            const float p1 = row0[ix].vp  + ts * (row1[ix].vp  - row0[ix].vp);
            const float p2 = row0[ix + 1].vp + ts * (row1[ix + 1].vp - row0[ix + 1].vp);
            const float p3 = row0[ip2].vp + ts * (row1[ip2].vp - row0[ip2].vp);

            const float vpBase = 0.5f * ((2.0f * p1)
                                         + (-p0 + p2) * tx
                                         + (2.0f * p0 - 5.0f * p1 + 4.0f * p2 - p3) * tx2
                                         + (-p0 + 3.0f * p1 - 3.0f * p2 + p3) * tx3);

            const Cell& c00 = row0[ix];
            const Cell& c10 = row0[ix + 1];
            const Cell& c01 = row1[ix];
            const Cell& c11 = row1[ix + 1];

            const float ip0 = c00.ip + tx * (c10.ip - c00.ip);
            const float ip1 = c01.ip + tx * (c11.ip - c01.ip);
            outIp = ip0 + ts * (ip1 - ip0);

            if constexpr (HasScreen)
            {
                const float ig0 = c00.ig2 + tx * (c10.ig2 - c00.ig2);
                const float ig1 = c01.ig2 + tx * (c11.ig2 - c01.ig2);
                outIg2 = ig0 + ts * (ig1 - ig0);

                const float dv0 = c00.dvp_dvg2 + tx * (c10.dvp_dvg2 - c00.dvp_dvg2);
                const float dv1 = c01.dvp_dvg2 + tx * (c11.dvp_dvg2 - c01.dvp_dvg2);
                const float dvpDvg2 = dv0 + ts * (dv1 - dv0);

                outVp = std::max(0.0f, vpBase + dvpDvg2 * vScreenDelta);
            }
            else
            {
                outIg2 = 0.0f;
                outVp = std::max(0.0f, vpBase);
            }
        }
    };

    StageTable stageA;
    StageTable stageB;
    std::array<float, kDiodeX> diodeNode {};
    double diodeWarpScale = 8.0;
    bool hasStageB = false;
    bool hasDiodeTable = false;

    inline double lookupDiode(double vIn) const noexcept
    {
        const double t = std::clamp(vIn / (std::abs(vIn) + diodeWarpScale), -kMaxT, kMaxT);
        const double fx = ((t + kMaxT) / (2.0 * kMaxT)) * static_cast<double>(kDiodeX - 1);
        const int ix = std::clamp(static_cast<int>(fx), 0, kDiodeX - 2);
        const double tx = fx - static_cast<double>(ix);

        const int im1 = std::max(0, ix - 1);
        const int ip2 = std::min(kDiodeX - 1, ix + 2);
        const double p0 = diodeNode[static_cast<size_t>(im1)];
        const double p1 = diodeNode[static_cast<size_t>(ix)];
        const double p2 = diodeNode[static_cast<size_t>(ix + 1)];
        const double p3 = diodeNode[static_cast<size_t>(ip2)];
        const double tx2 = tx * tx;
        const double tx3 = tx2 * tx;

        return 0.5 * ((2.0 * p1)
                      + (-p0 + p2) * tx
                      + (2.0 * p0 - 5.0 * p1 + 4.0 * p2 - p3) * tx2
                      + (-p0 + 3.0 * p1 - 3.0 * p2 + p3) * tx3);
    }
};

class TubeCircuit
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setParams(const CircuitParams& newParams, const TubeCircuitTables* externalTables = nullptr) noexcept;

    // Builds operating point & precomputed L1 tables for a given parameter set
    void buildTables(const CircuitParams& targetParams, TubeCircuitTables& outTables) noexcept;

    // Fast block-level LUT processor (used in audio thread)
    void processBlock(float* samples, size_t numSamples) noexcept;

    // Exact direct Newton-Raphson solver (used for single-sample fallback & AddATubeAnalyzer residual verification)
    double processSampleDirect(double inputSample) noexcept;
    double processSample(double inputSample) noexcept { return processSampleDirect(inputSample); }

    const OperatingPoint& getOperatingPoint() const noexcept { return op; }
    double getLastSaturation() const noexcept { return lastSaturation; }
    double getLastGridCurrent() const noexcept { return lastGridCurrent; }
    double getLastBlueGlow() const noexcept { return lastBlueGlow; }

    // Samples the static/quiescent nonlinear transfer curve for the UI visualizer
    void sampleTransferCurve(float* outNormalizedY, int numPoints) const noexcept;

private:
    struct StageState
    {
        double vGridCap = 0.0;
        double vCathodeCap = 0.0;
        double vScreenCap = 0.0;
        double vPsuCap = 0.0;
        double vMiller = 0.0;
        double vOutCap = 0.0;
        double lastVp = 150.0;
        double lastVkInst = 1.5;
    };

    struct CachedCoeffs
    {
        double dt = 1.0 / 192000.0;
        double capLeak = 0.9999;
        double alphaMillerA = 1.0;
        double alphaMillerB = 1.0;
        double alphaCk = 0.0001;
        double alphaPsu = 0.0001;
        double alphaScreen = 0.0001;
        double alphaOutA = 1.0;
        double alphaOutB = 1.0;
        double alphaDiodeSag = 0.001;
        double rk = 1800.0;
        double rlA = 100000.0;
        double rkUnbyp = 540.0;
        double rPsu = 1325.0;
        double rScreen = 5200.0;
        double vScreenTarget = 140.0;
        double emission = 1.0;
        double screenBlend = 0.0;
    };

    void solveOperatingPoint() noexcept;
    void updateCachedCoeffs() noexcept;
    void populateStageTable(const TubeSpec& spec,
                            bool useSecondary,
                            double rl,
                            double rkUnbyp,
                            double ik0Ref,
                            double vk0Ref,
                            double vg20Ref,
                            double warpScale,
                            TubeCircuitTables::StageTable& table) const noexcept;

    double getScreenBlend() const noexcept;
    double getEffectiveEmission() const noexcept;
    double getEffectiveRk(const TubeSpec& spec) const noexcept;
    double getEffectiveRl(const TubeSpec& spec) const noexcept;

    TubeCurrentResult evalStageTube(const TubeSpec& spec,
                                    bool useSecondary,
                                    double vpk,
                                    double vg2k,
                                    double vgk,
                                    double emission) const noexcept;

    double solveSingleStageInstant(const TubeSpec& spec,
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
                                   int maxIter = 4,
                                   double tol = 0.02) const noexcept;

    double processTriodeOrPentodeStage(const TubeSpec& spec,
                                       bool useSecondary,
                                       StageState& st,
                                       double vInVolts,
                                       double vp0Ref,
                                       double ik0Ref,
                                       double alphaMiller,
                                       double alphaOut,
                                       double& outSat,
                                       double& outGridI) noexcept;

    double processDiodeStage(const TubeSpec& spec, double vInVolts, double& outSat) noexcept;

    double fs = 48000.0;
    CircuitParams params;
    OperatingPoint op;
    CachedCoeffs cached;

    TubeCircuitTables ownedTables;
    const TubeCircuitTables* activeTables = nullptr;

    StageState stateA;
    StageState stateB;
    TransformerModel inTx;
    TransformerModel outTx;

    double dcBlockerX1 = 0.0;
    double dcBlockerY1 = 0.0;
    double dcBlockerCoeff = 0.9993;

    double diodeSagCap = 0.0;

    double lastSaturation = 0.0;
    double lastGridCurrent = 0.0;
    double lastBlueGlow = 0.0;
};

} // namespace addatube
