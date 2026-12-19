#pragma once

#include <string>
#include <array>

namespace addatube
{

enum class TubeType : int
{
    EF86 = 0,
    T5879,
    T6SJ7,
    T6111,
    T6021,
    T6112,
    T6N16BV,
    T6948,
    T6SN7,
    T6SL7,
    T12DW7,
    T5881,
    T6AU6,
    T6267,
    T6BA6,
    T5718,
    T5963,
    T6AL5,
    T6BN6,
    T12AU7,
    T12AX7,
    T6V6,
    EL34,
    EL84,
    Count
};

constexpr int kNumTubes = static_cast<int>(TubeType::Count);

enum class TubeTopology : int
{
    Triode = 0,
    DissimilarDualTriode,
    SharpPentode,
    VariMuPentode,
    BeamTetrode,
    PowerPentode,
    DualDiode,
    GatedBeam
};

struct KorenParams
{
    double mu = 20.0;            // Amplification factor (or mu_g1g2 for pentodes)
    double ex = 1.4;             // Koren exponent
    double kg1 = 1000.0;         // Plate current scaling (inverse)
    double kg2 = 4500.0;         // Screen current scaling (pentode/tetrode)
    double kp = 120.0;           // Plate-voltage knee / field factor
    double kvb = 300.0;          // Knee voltage parameter (or beam knee)
    double vct = 0.5;            // Contact potential (V)
    double vEarly = 250.0;       // Early effect / plate resistance slope in pentodes (larger = flatter pentode curves)
    double variMuSlope = 0.0;    // Remote-cutoff exponential tail (6BA6)
    double gridConductionGain = 1.2e-4; // Grid conduction A/V^1.5
    double gridOnsetV = -0.35;   // Contact potential onset for grid current (V)
    double cGk_pF = 2.5;         // Grid-cathode capacitance (pF)
    double cGp_pF = 1.6;         // Grid-plate Miller capacitance (pF) (tiny for pentodes!)
    double cPk_pF = 1.8;         // Plate-cathode capacitance (pF)
    double rStop_Ohm = 10000.0;  // Grid stopper resistance (Ohm)
};

struct TubeSpec
{
    TubeType type = TubeType::EF86;
    const char* name = "";
    const char* subtitle = "";
    const char* description = "";
    TubeTopology topology = TubeTopology::SharpPentode;

    KorenParams primary;
    KorenParams secondary; // Used for 12DW7 Section B (12AU7 half) and 6AL5 slight mismatch

    // Optimal default circuit setup
    double defaultBPlusV = 250.0;
    double minBPlusV = 45.0;
    double maxBPlusV = 450.0;
    double defaultVg2Ratio = 0.56;       // Screen voltage ratio relative to B+ (pentode/tetrode)
    double defaultLoadOhm = 100000.0;    // Nominal RL (or Zp for output transformer)
    double defaultRkOhm = 1800.0;        // Nominal cathode resistor
    double defaultBiasTrim = 0.0;        // -1.0 (cold) to +1.0 (hot)
    int defaultTopologyMode = 0;         // 0=Pentode/Dual/AntiParallel, 1=Ultralinear/SecA/HalfWave, 2=Triode/SecB/SeriesSag
    double defaultCathodeBypass = 0.65;  // 0..1
    double defaultSupplySag = 0.25;      // 0..1
    double defaultHeater = 1.0;          // 0.3..1.2
    double defaultTransformerDrive = 0.15; // 0..1
    bool defaultTransformerBypass = false;
    double defaultQuadBias = 0.0;        // -1..1 (6BN6 quadrature grid)
    bool isOutputTransformerCoupled = false;
    double nominalDriveScaleV = 2.5;     // Input voltage swing (Vpk at 0 dBFS) for musical saturation

    bool supportsPentodeTriodeSwitch() const noexcept
    {
        return topology == TubeTopology::SharpPentode
            || topology == TubeTopology::VariMuPentode
            || topology == TubeTopology::BeamTetrode
            || topology == TubeTopology::PowerPentode;
    }

    bool supportsDualSectionSwitch() const noexcept
    {
        return topology == TubeTopology::DissimilarDualTriode;
    }

    bool supportsDiodeModeSwitch() const noexcept
    {
        return topology == TubeTopology::DualDiode;
    }

    bool supportsQuadBias() const noexcept
    {
        return topology == TubeTopology::GatedBeam;
    }
};

} // namespace addatube
