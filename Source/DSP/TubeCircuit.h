#pragma once

#include "TubeSpec.h"
#include "TubePhysics.h"
#include "TransformerModel.h"
#include <array>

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

class TubeCircuit
{
public:
    void prepare(double sampleRate) noexcept;
    void reset() noexcept;
    void setParams(const CircuitParams& newParams) noexcept;

    double processSample(double inputSample) noexcept;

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
