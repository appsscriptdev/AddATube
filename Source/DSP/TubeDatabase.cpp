#include "TubeDatabase.h"
#include <algorithm>

namespace addatube
{

namespace
{

KorenParams make12AX7Koren()
{
    KorenParams p;
    p.mu = 100.0;
    p.ex = 1.40;
    p.kg1 = 1060.0;
    p.kp = 600.0;
    p.kvb = 300.0;
    p.vct = 0.50;
    p.gridConductionGain = 1.1e-4;
    p.gridOnsetV = -0.35;
    p.cGk_pF = 1.6;
    p.cGp_pF = 1.7;
    p.cPk_pF = 0.46;
    p.rStop_Ohm = 15000.0;
    return p;
}

KorenParams make12AU7Koren()
{
    KorenParams p;
    p.mu = 17.0;
    p.ex = 1.30;
    p.kg1 = 1180.0;
    p.kp = 84.0;
    p.kvb = 300.0;
    p.vct = 0.50;
    p.gridConductionGain = 1.6e-4;
    p.gridOnsetV = -0.25;
    p.cGk_pF = 1.6;
    p.cGp_pF = 1.5;
    p.cPk_pF = 0.55;
    p.rStop_Ohm = 10000.0;
    return p;
}

std::array<TubeSpec, kNumTubes> buildDatabase()
{
    std::array<TubeSpec, kNumTubes> db{};

    // 1. EF86 — Sharp-Cutoff Audio Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::EF86)];
        s.type = TubeType::EF86;
        s.name = "EF86";
        s.subtitle = "Noval Audio Pentode";
        s.description = "Classic European low-noise audio pentode with perforated mesh shield. Rich 2nd/3rd harmonic bloom and creamy screen sag.";
        s.topology = TubeTopology::SharpPentode;
        s.primary.mu = 38.0;
        s.primary.ex = 1.35;
        s.primary.kg1 = 1550.0;
        s.primary.kg2 = 4200.0;
        s.primary.kp = 140.0;
        s.primary.kvb = 42.0;
        s.primary.vct = 0.45;
        s.primary.vEarly = 550.0;
        s.primary.gridConductionGain = 1.3e-4;
        s.primary.gridOnsetV = -0.35;
        s.primary.cGk_pF = 3.8;
        s.primary.cGp_pF = 0.05;
        s.primary.cPk_pF = 5.3;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.56;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1800.0;
        s.defaultBiasTrim = 0.0;
        s.defaultTopologyMode = 0; // Pentode
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.15;
        s.nominalDriveScaleV = 2.2;
    }

    // 2. 5879 — Sharp-Cutoff Audio Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T5879)];
        s.type = TubeType::T5879;
        s.name = "5879";
        s.subtitle = "American Noval Pentode";
        s.description = "American studio & vintage amp sharp-cutoff pentode. Punchier midrange grit and firmer knee than EF86.";
        s.topology = TubeTopology::SharpPentode;
        s.primary.mu = 22.0;
        s.primary.ex = 1.38;
        s.primary.kg1 = 1280.0;
        s.primary.kg2 = 3800.0;
        s.primary.kp = 110.0;
        s.primary.kvb = 52.0;
        s.primary.vct = 0.48;
        s.primary.vEarly = 460.0;
        s.primary.gridConductionGain = 1.4e-4;
        s.primary.gridOnsetV = -0.32;
        s.primary.cGk_pF = 2.7;
        s.primary.cGp_pF = 0.11;
        s.primary.cPk_pF = 2.4;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.40;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1500.0;
        s.defaultBiasTrim = 0.0;
        s.defaultTopologyMode = 0;
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.28;
        s.defaultTransformerDrive = 0.18;
        s.nominalDriveScaleV = 1.7;
    }

    // 3. 6SJ7 — Sharp-Cutoff Octal Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6SJ7)];
        s.type = TubeType::T6SJ7;
        s.name = "6SJ7";
        s.subtitle = "Octal GT Pentode";
        s.description = "1940s octal broadcast & Altec-style sharp-cutoff pentode. Thick, woody saturation with authoritative low-mid weight.";
        s.topology = TubeTopology::SharpPentode;
        s.primary.mu = 19.0;
        s.primary.ex = 1.36;
        s.primary.kg1 = 1100.0;
        s.primary.kg2 = 3400.0;
        s.primary.kp = 95.0;
        s.primary.kvb = 58.0;
        s.primary.vct = 0.50;
        s.primary.vEarly = 420.0;
        s.primary.gridConductionGain = 1.5e-4;
        s.primary.gridOnsetV = -0.30;
        s.primary.cGk_pF = 6.0;
        s.primary.cGp_pF = 0.005;
        s.primary.cPk_pF = 7.0;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 65.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.40;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1200.0;
        s.defaultCathodeBypass = 0.75;
        s.defaultSupplySag = 0.30;
        s.defaultTransformerDrive = 0.25;
        s.nominalDriveScaleV = 1.8;
    }

    // 4. 6111 — Subminiature Medium-Mu Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6111)];
        s.type = TubeType::T6111;
        s.name = "6111";
        s.subtitle = "Subminiature Medium-Mu Triode";
        s.description = "Mil-spec wire-lead subminiature triode. Tight, fast transient response with focused 2nd-harmonic warmth.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 20.0;
        s.primary.ex = 1.32;
        s.primary.kg1 = 620.0;
        s.primary.kp = 98.0;
        s.primary.kvb = 180.0;
        s.primary.vct = 0.42;
        s.primary.gridConductionGain = 2.0e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 1.9;
        s.primary.cGp_pF = 1.5;
        s.primary.cPk_pF = 0.32;
        s.primary.rStop_Ohm = 6800.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 28.0;
        s.maxBPlusV = 200.0;
        s.defaultLoadOhm = 22000.0;
        s.defaultRkOhm = 330.0;
        s.defaultCathodeBypass = 0.60;
        s.defaultSupplySag = 0.22;
        s.defaultTransformerDrive = 0.12;
        s.nominalDriveScaleV = 2.4;
    }

    // 5. 6021 — Subminiature Medium-High-Mu Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6021)];
        s.type = TubeType::T6021;
        s.name = "6021";
        s.subtitle = "Subminiature Hi-Rel Triode";
        s.description = "Raytheon subminiature dual triode (mu=35). Smooth harmonic transition sitting right between 12AU7 and 12AX7.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 35.0;
        s.primary.ex = 1.36;
        s.primary.kg1 = 760.0;
        s.primary.kp = 185.0;
        s.primary.kvb = 210.0;
        s.primary.vct = 0.45;
        s.primary.gridConductionGain = 1.6e-4;
        s.primary.gridOnsetV = -0.30;
        s.primary.cGk_pF = 2.4;
        s.primary.cGp_pF = 1.4;
        s.primary.cPk_pF = 0.28;
        s.primary.rStop_Ohm = 8200.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 28.0;
        s.maxBPlusV = 200.0;
        s.defaultLoadOhm = 33000.0;
        s.defaultRkOhm = 390.0;
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.22;
        s.defaultTransformerDrive = 0.12;
        s.nominalDriveScaleV = 1.9;
    }

    // 6. 6112 — Subminiature High-Mu Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6112)];
        s.type = TubeType::T6112;
        s.name = "6112";
        s.subtitle = "Subminiature High-Mu Triode";
        s.description = "Subminiature high-mu (mu=70) triode. Singing, compressed asymmetric breakup at low plate voltages.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 70.0;
        s.primary.ex = 1.40;
        s.primary.kg1 = 980.0;
        s.primary.kp = 390.0;
        s.primary.kvb = 240.0;
        s.primary.vct = 0.48;
        s.primary.gridConductionGain = 1.3e-4;
        s.primary.gridOnsetV = -0.32;
        s.primary.cGk_pF = 1.8;
        s.primary.cGp_pF = 1.2;
        s.primary.cPk_pF = 0.26;
        s.primary.rStop_Ohm = 12000.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 28.0;
        s.maxBPlusV = 220.0;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1200.0;
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.28;
        s.defaultTransformerDrive = 0.10;
        s.nominalDriveScaleV = 1.2;
    }

    // 7. 6N16B-V — Soviet Subminiature Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6N16BV)];
        s.type = TubeType::T6N16BV;
        s.name = "6N16B-V";
        s.subtitle = "Soviet Subminiature Triode";
        s.description = "Ruggedized Soviet aerospace subminiature triode. Chewy, assertive midrange harmonic density with early grid warmth.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 25.0;
        s.primary.ex = 1.34;
        s.primary.kg1 = 580.0;
        s.primary.kp = 135.0;
        s.primary.kvb = 175.0;
        s.primary.vct = 0.40;
        s.primary.gridConductionGain = 2.2e-4;
        s.primary.gridOnsetV = -0.22;
        s.primary.cGk_pF = 2.2;
        s.primary.cGp_pF = 1.65;
        s.primary.cPk_pF = 0.50;
        s.primary.rStop_Ohm = 6800.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 28.0;
        s.maxBPlusV = 200.0;
        s.defaultLoadOhm = 24000.0;
        s.defaultRkOhm = 330.0;
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.26;
        s.defaultTransformerDrive = 0.18;
        s.nominalDriveScaleV = 2.1;
    }

    // 8. 6948 — Subminiature High-Mu Low-Current Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6948)];
        s.type = TubeType::T6948;
        s.name = "6948";
        s.subtitle = "Subminiature Starved-Current Triode";
        s.description = "Ultra-low-current (0.5 mA) high-mu subminiature triode. Delicate, wooly lo-fi bloom and spongy compression.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 70.0;
        s.primary.ex = 1.44;
        s.primary.kg1 = 1950.0;
        s.primary.kp = 420.0;
        s.primary.kvb = 220.0;
        s.primary.vct = 0.55;
        s.primary.gridConductionGain = 1.1e-4;
        s.primary.gridOnsetV = -0.30;
        s.primary.cGk_pF = 1.5;
        s.primary.cGp_pF = 1.1;
        s.primary.cPk_pF = 0.24;
        s.primary.rStop_Ohm = 18000.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 24.0;
        s.maxBPlusV = 180.0;
        s.defaultLoadOhm = 220000.0;
        s.defaultRkOhm = 2200.0;
        s.defaultCathodeBypass = 0.55;
        s.defaultSupplySag = 0.40;
        s.defaultTransformerDrive = 0.08;
        s.nominalDriveScaleV = 1.05;
    }

    // 9. 6SN7 — Octal GT Medium-Mu Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6SN7)];
        s.type = TubeType::T6SN7;
        s.name = "6SN7";
        s.subtitle = "Octal Medium-Mu Triode";
        s.description = "Beloved large-bottle octal dual triode. Wide headroom, velvety 2nd-harmonic richness, and effortless Mastering-grade weight.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 20.0;
        s.primary.ex = 1.31;
        s.primary.kg1 = 920.0;
        s.primary.kp = 95.0;
        s.primary.kvb = 300.0;
        s.primary.vct = 0.50;
        s.primary.gridConductionGain = 1.9e-4;
        s.primary.gridOnsetV = -0.28;
        s.primary.cGk_pF = 2.6;
        s.primary.cGp_pF = 3.8;
        s.primary.cPk_pF = 0.7;
        s.primary.rStop_Ohm = 6800.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultLoadOhm = 33000.0;
        s.defaultRkOhm = 1000.0;
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.20;
        s.defaultTransformerDrive = 0.22;
        s.nominalDriveScaleV = 4.2;
    }

    // 10. 6SL7 — Octal GT High-Mu Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6SL7)];
        s.type = TubeType::T6SL7;
        s.name = "6SL7";
        s.subtitle = "Octal High-Mu Triode";
        s.description = "Vintage tweed & hi-fi octal high-mu triode (mu=70). Creamy, liquid asymmetric breakup with warm upper-mid gloss.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 70.0;
        s.primary.ex = 1.38;
        s.primary.kg1 = 1150.0;
        s.primary.kp = 420.0;
        s.primary.kvb = 300.0;
        s.primary.vct = 0.50;
        s.primary.gridConductionGain = 1.2e-4;
        s.primary.gridOnsetV = -0.35;
        s.primary.cGk_pF = 3.0;
        s.primary.cGp_pF = 2.8;
        s.primary.cPk_pF = 3.2;
        s.primary.rStop_Ohm = 12000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1800.0;
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.16;
        s.nominalDriveScaleV = 1.85;
    }

    // 11. 12DW7 — Dissimilar Dual Triode (ECC832)
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T12DW7)];
        s.type = TubeType::T12DW7;
        s.name = "12DW7";
        s.subtitle = "Dissimilar Dual Triode (ECC832)";
        s.description = "One 12AX7 half + one 12AU7 half in one bottle. Default cascades A->B for lush multi-stage harmonic sculpting.";
        s.topology = TubeTopology::DissimilarDualTriode;
        s.primary = make12AX7Koren();
        s.secondary = make12AU7Koren();
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1500.0;
        s.defaultTopologyMode = 0; // Dual Cascade A->B
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.14;
        s.nominalDriveScaleV = 1.45;
    }

    // 12. 5881 — Octal Beam Power Tetrode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T5881)];
        s.type = TubeType::T5881;
        s.name = "5881";
        s.subtitle = "Beam Power Tetrode";
        s.description = "Mil-spec 6L6WGB beam power tetrode coupled to output iron. Bold, muscular punch with sharp beam-knee harmonic bite.";
        s.topology = TubeTopology::BeamTetrode;
        s.primary.mu = 11.5;
        s.primary.ex = 1.42;
        s.primary.kg1 = 210.0;
        s.primary.kg2 = 950.0;
        s.primary.kp = 65.0;
        s.primary.kvb = 26.0; // Sharp beam tetrode knee
        s.primary.vct = 0.60;
        s.primary.vEarly = 720.0;
        s.primary.gridConductionGain = 4.5e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 10.0;
        s.primary.cGp_pF = 0.4;
        s.primary.cPk_pF = 12.0;
        s.primary.rStop_Ohm = 4700.0;
        s.defaultBPlusV = 320.0;
        s.minBPlusV = 110.0;
        s.maxBPlusV = 450.0;
        s.defaultVg2Ratio = 0.84;
        s.defaultLoadOhm = 4200.0;
        s.defaultRkOhm = 270.0;
        s.defaultTopologyMode = 0; // Pentode/Tetrode
        s.defaultCathodeBypass = 0.80;
        s.defaultSupplySag = 0.35;
        s.defaultTransformerDrive = 0.35;
        s.isOutputTransformerCoupled = true;
        s.nominalDriveScaleV = 7.5;
    }

    // 13. 6AU6 — 7-Pin Sharp-Cutoff Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6AU6)];
        s.type = TubeType::T6AU6;
        s.name = "6AU6";
        s.subtitle = "7-Pin Sharp Pentode";
        s.description = "Miniature 7-pin sharp-cutoff pentode (RCA/Altec). Focused, crisp harmonic edge with snappy transient compression.";
        s.topology = TubeTopology::SharpPentode;
        s.primary.mu = 36.0;
        s.primary.ex = 1.37;
        s.primary.kg1 = 1350.0;
        s.primary.kg2 = 3600.0;
        s.primary.kp = 130.0;
        s.primary.kvb = 46.0;
        s.primary.vct = 0.45;
        s.primary.vEarly = 500.0;
        s.primary.gridConductionGain = 1.4e-4;
        s.primary.gridOnsetV = -0.30;
        s.primary.cGk_pF = 5.5;
        s.primary.cGp_pF = 0.0035;
        s.primary.cPk_pF = 5.0;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.50;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1000.0;
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.15;
        s.nominalDriveScaleV = 1.25;
    }

    // 14. 6267 — Industrial Low-Noise Noval Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6267)];
        s.type = TubeType::T6267;
        s.name = "6267";
        s.subtitle = "Industrial Shielded Pentode";
        s.description = "Special-quality industrial EF86 variant with solid internal shield. Slightly higher headroom and glassy harmonic sheen.";
        s.topology = TubeTopology::SharpPentode;
        s.primary.mu = 34.0;
        s.primary.ex = 1.33;
        s.primary.kg1 = 1480.0;
        s.primary.kg2 = 4400.0;
        s.primary.kp = 145.0;
        s.primary.kvb = 38.0;
        s.primary.vct = 0.42;
        s.primary.vEarly = 620.0;
        s.primary.gridConductionGain = 1.1e-4;
        s.primary.gridOnsetV = -0.38;
        s.primary.cGk_pF = 3.8;
        s.primary.cGp_pF = 0.04;
        s.primary.cPk_pF = 5.3;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.56;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1500.0;
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.22;
        s.defaultTransformerDrive = 0.14;
        s.nominalDriveScaleV = 1.55;
    }

    // 15. 6BA6 — Remote-Cutoff Vari-Mu Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6BA6)];
        s.type = TubeType::T6BA6;
        s.name = "6BA6";
        s.subtitle = "Remote-Cutoff Vari-Mu Pentode";
        s.description = "Variable-mu pentode with exponential grid tail. Smooth, swooping asymmetric vari-mu compression without harsh clipping.";
        s.topology = TubeTopology::VariMuPentode;
        s.primary.mu = 24.0;
        s.primary.ex = 1.38;
        s.primary.kg1 = 980.0;
        s.primary.kg2 = 3100.0;
        s.primary.kp = 105.0;
        s.primary.kvb = 48.0;
        s.primary.vct = 0.50;
        s.primary.vEarly = 480.0;
        s.primary.variMuSlope = 0.19; // Exponential remote-cutoff tail
        s.primary.gridConductionGain = 1.5e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 5.5;
        s.primary.cGp_pF = 0.0035;
        s.primary.cPk_pF = 5.0;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.40;
        s.defaultLoadOhm = 47000.0;
        s.defaultRkOhm = 220.0;
        s.defaultCathodeBypass = 0.65;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.15;
        s.nominalDriveScaleV = 3.6;
    }

    // 16. 5718 — Subminiature UHF Medium-Mu Single Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T5718)];
        s.type = TubeType::T5718;
        s.name = "5718";
        s.subtitle = "Subminiature UHF Triode";
        s.description = "UHF-rated subminiature single triode with ultra-low capacitance. Fast, open transient snap with crisp odd/even balance.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 27.0;
        s.primary.ex = 1.33;
        s.primary.kg1 = 540.0;
        s.primary.kp = 130.0;
        s.primary.kvb = 180.0;
        s.primary.vct = 0.42;
        s.primary.gridConductionGain = 2.1e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 2.2;
        s.primary.cGp_pF = 1.3;
        s.primary.cPk_pF = 0.7;
        s.primary.rStop_Ohm = 4700.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 28.0;
        s.maxBPlusV = 200.0;
        s.defaultLoadOhm = 18000.0;
        s.defaultRkOhm = 220.0;
        s.defaultCathodeBypass = 0.60;
        s.defaultSupplySag = 0.20;
        s.defaultTransformerDrive = 0.12;
        s.nominalDriveScaleV = 2.3;
    }

    // 17. 5963 — Noval Computer-Rated Dual Triode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T5963)];
        s.type = TubeType::T5963;
        s.name = "5963";
        s.subtitle = "Computer-Rated Dual Triode";
        s.description = "1950s IBM mainframe pulse-switching triode (mu=21). Firmer, sharper cutoff knee than 12AU7 with snappy punch.";
        s.topology = TubeTopology::Triode;
        s.primary.mu = 21.0;
        s.primary.ex = 1.38;
        s.primary.kg1 = 1020.0;
        s.primary.kp = 115.0;
        s.primary.kvb = 260.0;
        s.primary.vct = 0.48;
        s.primary.gridConductionGain = 1.8e-4;
        s.primary.gridOnsetV = -0.26;
        s.primary.cGk_pF = 1.9;
        s.primary.cGp_pF = 1.5;
        s.primary.cPk_pF = 0.45;
        s.primary.rStop_Ohm = 8200.0;
        s.defaultBPlusV = 200.0;
        s.minBPlusV = 50.0;
        s.maxBPlusV = 320.0;
        s.defaultLoadOhm = 27000.0;
        s.defaultRkOhm = 820.0;
        s.defaultCathodeBypass = 0.60;
        s.defaultSupplySag = 0.22;
        s.defaultTransformerDrive = 0.16;
        s.nominalDriveScaleV = 3.4;
    }

    // 18. 6AL5 — 7-Pin Dual Thermionic Diode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6AL5)];
        s.type = TubeType::T6AL5;
        s.name = "6AL5";
        s.subtitle = "Dual Thermionic Diode";
        s.description = "Pure vacuum-tube Child-Langmuir diode clipper! Soft thermal knee, natural section mismatch, or nasty half-wave rectifier grit.";
        s.topology = TubeTopology::DualDiode;
        s.primary.mu = 1.0;
        s.primary.ex = 1.50;
        s.primary.kg1 = 420.0;
        s.primary.vct = -0.25; // Negative contact offset keeps small-signal gain near unity (~0 dB)
        s.primary.cGk_pF = 3.2;
        s.primary.cGp_pF = 0.0;
        s.primary.cPk_pF = 3.2;
        s.primary.rStop_Ohm = 10000.0;
        s.secondary = s.primary;
        s.secondary.kg1 = 445.0; // Subtle ~6% natural emission mismatch between sections
        s.secondary.vct = -0.29;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 24.0;
        s.maxBPlusV = 250.0;
        s.defaultLoadOhm = 2200.0;
        s.defaultRkOhm = 1000.0;
        s.defaultTopologyMode = 0; // Anti-Parallel Pair
        s.defaultCathodeBypass = 0.50;
        s.defaultSupplySag = 0.15;
        s.defaultTransformerDrive = 0.15;
        s.nominalDriveScaleV = 2.2;
    }

    // 19. 6BN6 — 7-Pin Gated-Beam Limiter Tube
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6BN6)];
        s.type = TubeType::T6BN6;
        s.name = "6BN6";
        s.subtitle = "Gated-Beam Limiter Tube";
        s.description = "Weird FM quadrature-detector tube! Steep S-curve beam-aperture limiting with Quadrature Grid gating & lo-fi sputter.";
        s.topology = TubeTopology::GatedBeam;
        s.primary.mu = 18.0;
        s.primary.ex = 1.40;
        s.primary.kg1 = 850.0;
        s.primary.kp = 60.0;
        s.primary.kvb = 25.0;
        s.primary.vct = 0.35;
        s.primary.gridConductionGain = 1.7e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 4.2;
        s.primary.cGp_pF = 0.004;
        s.primary.cPk_pF = 3.0;
        s.primary.rStop_Ohm = 10000.0;
        s.defaultBPlusV = 100.0;
        s.minBPlusV = 35.0;
        s.maxBPlusV = 220.0;
        s.defaultVg2Ratio = 0.60; // Accelerator grid
        s.defaultLoadOhm = 47000.0;
        s.defaultRkOhm = 330.0;
        s.defaultQuadBias = 0.0;
        s.defaultCathodeBypass = 0.60;
        s.defaultSupplySag = 0.30;
        s.defaultTransformerDrive = 0.14;
        s.nominalDriveScaleV = 1.15;
    }

    // 20. 12AU7 — Noval Medium-Mu Dual Triode (ECC82)
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T12AU7)];
        s.type = TubeType::T12AU7;
        s.name = "12AU7";
        s.subtitle = "Noval Medium-Mu Triode (ECC82)";
        s.description = "Studio workhorse medium-mu triode. Open, clean headroom that blooms into warm, round even-order saturation when pushed.";
        s.topology = TubeTopology::Triode;
        s.primary = make12AU7Koren();
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultLoadOhm = 47000.0;
        s.defaultRkOhm = 1500.0;
        s.defaultCathodeBypass = 0.60;
        s.defaultSupplySag = 0.20;
        s.defaultTransformerDrive = 0.18;
        s.nominalDriveScaleV = 4.0;
    }

    // 21. 12AX7 — Noval High-Mu Dual Triode (ECC83)
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T12AX7)];
        s.type = TubeType::T12AX7;
        s.name = "12AX7";
        s.subtitle = "Noval High-Mu Triode (ECC83)";
        s.description = "Iconic high-mu (mu=100) preamp triode. Rich asymmetric harmonic cascade, singing sustain, and natural Miller roll-off.";
        s.topology = TubeTopology::Triode;
        s.primary = make12AX7Koren();
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 60.0;
        s.maxBPlusV = 350.0;
        s.defaultLoadOhm = 100000.0;
        s.defaultRkOhm = 1500.0;
        s.defaultCathodeBypass = 0.70;
        s.defaultSupplySag = 0.25;
        s.defaultTransformerDrive = 0.15;
        s.nominalDriveScaleV = 1.4;
    }

    // 22. 6V6 — Octal Beam Power Tetrode (6V6GT)
    {
        TubeSpec& s = db[static_cast<int>(TubeType::T6V6)];
        s.type = TubeType::T6V6;
        s.name = "6V6";
        s.subtitle = "Beam Power Tetrode (6V6GT)";
        s.description = "Single-ended Class-A 6V6GT through output iron. Sweet, singing tweed breakup with chewy transformer low-end bloom.";
        s.topology = TubeTopology::BeamTetrode;
        s.primary.mu = 10.5;
        s.primary.ex = 1.39;
        s.primary.kg1 = 360.0;
        s.primary.kg2 = 1550.0;
        s.primary.kp = 55.0;
        s.primary.kvb = 30.0;
        s.primary.vct = 0.55;
        s.primary.vEarly = 620.0;
        s.primary.gridConductionGain = 3.5e-4;
        s.primary.gridOnsetV = -0.28;
        s.primary.cGk_pF = 9.0;
        s.primary.cGp_pF = 0.7;
        s.primary.cPk_pF = 7.5;
        s.primary.rStop_Ohm = 5600.0;
        s.defaultBPlusV = 285.0;
        s.minBPlusV = 90.0;
        s.maxBPlusV = 380.0;
        s.defaultVg2Ratio = 0.87;
        s.defaultLoadOhm = 5000.0;
        s.defaultRkOhm = 330.0;
        s.defaultTopologyMode = 0;
        s.defaultCathodeBypass = 0.75;
        s.defaultSupplySag = 0.35;
        s.defaultTransformerDrive = 0.35;
        s.isOutputTransformerCoupled = true;
        s.nominalDriveScaleV = 7.0;
    }

    // 23. EL34 — Octal True Power Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::EL34)];
        s.type = TubeType::EL34;
        s.name = "EL34";
        s.subtitle = "Octal True Power Pentode";
        s.description = "British true-pentode power valve on output iron. Rounded suppressor-grid knee, aggressive upper-mid crunch, and big iron sag.";
        s.topology = TubeTopology::PowerPentode;
        s.primary.mu = 11.0;
        s.primary.ex = 1.36;
        s.primary.kg1 = 175.0;
        s.primary.kg2 = 720.0;
        s.primary.kp = 62.0;
        s.primary.kvb = 44.0; // Softer true-pentode knee vs 5881
        s.primary.vct = 0.55;
        s.primary.vEarly = 540.0;
        s.primary.gridConductionGain = 5.0e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 15.0;
        s.primary.cGp_pF = 1.1;
        s.primary.cPk_pF = 8.0;
        s.primary.rStop_Ohm = 4700.0;
        s.defaultBPlusV = 360.0;
        s.minBPlusV = 120.0;
        s.maxBPlusV = 450.0;
        s.defaultVg2Ratio = 0.83;
        s.defaultLoadOhm = 3500.0;
        s.defaultRkOhm = 220.0;
        s.defaultTopologyMode = 0;
        s.defaultCathodeBypass = 0.80;
        s.defaultSupplySag = 0.38;
        s.defaultTransformerDrive = 0.38;
        s.isOutputTransformerCoupled = true;
        s.nominalDriveScaleV = 8.5;
    }

    // 24. EL84 — Tall Noval Power Pentode
    {
        TubeSpec& s = db[static_cast<int>(TubeType::EL84)];
        s.type = TubeType::EL84;
        s.name = "EL84";
        s.subtitle = "Noval Power Pentode (6BQ5)";
        s.description = "Single-ended Class-A EL84 chime machine. Early, harmonically complex saturation with sparkly upper-order chime.";
        s.topology = TubeTopology::PowerPentode;
        s.primary.mu = 19.0;
        s.primary.ex = 1.38;
        s.primary.kg1 = 290.0;
        s.primary.kg2 = 1250.0;
        s.primary.kp = 90.0;
        s.primary.kvb = 38.0;
        s.primary.vct = 0.45;
        s.primary.vEarly = 500.0;
        s.primary.gridConductionGain = 3.2e-4;
        s.primary.gridOnsetV = -0.25;
        s.primary.cGk_pF = 10.8;
        s.primary.cGp_pF = 0.55;
        s.primary.cPk_pF = 6.5;
        s.primary.rStop_Ohm = 5600.0;
        s.defaultBPlusV = 250.0;
        s.minBPlusV = 90.0;
        s.maxBPlusV = 350.0;
        s.defaultVg2Ratio = 0.95;
        s.defaultLoadOhm = 5200.0;
        s.defaultRkOhm = 135.0;
        s.defaultTopologyMode = 0;
        s.defaultCathodeBypass = 0.85;
        s.defaultSupplySag = 0.32;
        s.defaultTransformerDrive = 0.30;
        s.isOutputTransformerCoupled = true;
        s.nominalDriveScaleV = 4.8;
    }

    return db;
}

} // namespace

const std::array<TubeSpec, kNumTubes>& TubeDatabase::getAll() noexcept
{
    static const std::array<TubeSpec, kNumTubes> db = buildDatabase();
    return db;
}

const TubeSpec& TubeDatabase::getSpec(TubeType type) noexcept
{
    return getSpec(static_cast<int>(type));
}

const TubeSpec& TubeDatabase::getSpec(int index) noexcept
{
    const auto& all = getAll();
    const int clamped = std::clamp(index, 0, kNumTubes - 1);
    return all[static_cast<size_t>(clamped)];
}

} // namespace addatube
