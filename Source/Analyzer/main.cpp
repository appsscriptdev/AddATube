#include "../DSP/AddATubeEngine.h"
#include "../DSP/TubeDatabase.h"
#include "../Plugin/PluginProcessor.h"
#include "../Plugin/PluginEditor.h"
#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_graphics/juce_graphics.h>
#include <cmath>
#include <cstdio>
#include <vector>
#include <chrono>

using namespace addatube;

namespace
{
constexpr double kTwoPi = 6.28318530717958647692;

struct HarmonicStats
{
    double fundDb = -120.0;
    double thdPct = 0.0;
    double h2Dbc = -120.0;
    double h3Dbc = -120.0;
    double h4Dbc = -120.0;
    double h5Dbc = -120.0;
    double dcOffset = 0.0;
    bool hasNan = false;
};

CircuitParams makeDefaultParams(TubeType t)
{
    const auto& s = TubeDatabase::getSpec(t);
    CircuitParams cp;
    cp.tubeType = t;
    cp.topologyMode = s.defaultTopologyMode;
    cp.plateVoltage = s.defaultBPlusV;
    cp.biasTrim = s.defaultBiasTrim;
    cp.loadScale = 1.0;
    cp.cathodeBypass = s.defaultCathodeBypass;
    cp.supplySag = s.defaultSupplySag;
    cp.heater = s.defaultHeater;
    cp.transformerDrive = s.defaultTransformerDrive;
    cp.transformerBypass = s.defaultTransformerBypass;
    cp.quadBias = s.defaultQuadBias;
    cp.autoGain = true;
    return cp;
}

double measureSineGainDb(AddATubeEngine& engine, const CircuitParams& cp, double fs, double freqHz, float amp)
{
    engine.prepare(fs, 512, 2);
    const int settleSamples = static_cast<int>(fs * 0.4);
    const int measSamples = static_cast<int>(fs * 0.25);

    auto runChunk = [&](int count, int offset) -> double
    {
        double sumSq = 0.0;
        juce::AudioBuffer<float> buf(2, 512);
        int done = 0;
        while (done < count)
        {
            const int n = std::min(512, count - done);
            buf.setSize(2, n, false, false, true);
            for (int i = 0; i < n; ++i)
            {
                const float x = amp * static_cast<float>(std::sin(kTwoPi * freqHz * static_cast<double>(offset + done + i) / fs));
                buf.setSample(0, i, x);
                buf.setSample(1, i, x);
            }
            engine.process(buf, cp, 0.0f, 0.0f, 1);
            for (int i = 0; i < n; ++i)
            {
                const float y = buf.getSample(0, i);
                sumSq += static_cast<double>(y) * static_cast<double>(y);
            }
            done += n;
        }
        return std::sqrt(sumSq / static_cast<double>(count));
    };

    runChunk(settleSamples, 0);
    const double rmsOut = runChunk(measSamples, settleSamples);
    const double rmsIn = static_cast<double>(amp) / std::sqrt(2.0);
    return 20.0 * std::log10(std::max(1.0e-9, rmsOut / rmsIn));
}

HarmonicStats measureHarmonics(AddATubeEngine& engine, const CircuitParams& cp, double fs, float inGainDb)
{
    engine.prepare(fs, 512, 2);
    const double freqHz = 1000.0;
    const int settleSamples = static_cast<int>(fs * 0.85);
    const int N = 4800; // Exact 100 cycles of 1 kHz at 48 kHz (zero fractional-cycle DC leakage)

    juce::AudioBuffer<float> buf(2, 512);
    int idx = 0;
    while (idx < settleSamples)
    {
        const int n = std::min(512, settleSamples - idx);
        buf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * static_cast<float>(std::sin(kTwoPi * freqHz * static_cast<double>(idx + i) / fs));
            buf.setSample(0, i, x);
            buf.setSample(1, i, x);
        }
        engine.process(buf, cp, inGainDb, 0.0f, 1);
        idx += n;
    }

    std::vector<double> cap(static_cast<size_t>(N), 0.0);
    int collected = 0;
    while (collected < N)
    {
        const int n = std::min(512, N - collected);
        buf.setSize(2, n, false, false, true);
        for (int i = 0; i < n; ++i)
        {
            const float x = 0.5f * static_cast<float>(std::sin(kTwoPi * freqHz * static_cast<double>(idx + i) / fs));
            buf.setSample(0, i, x);
            buf.setSample(1, i, x);
        }
        engine.process(buf, cp, inGainDb, 0.0f, 1);
        for (int i = 0; i < n; ++i)
            cap[static_cast<size_t>(collected + i)] = static_cast<double>(buf.getSample(0, i));
        idx += n;
        collected += n;
    }

    HarmonicStats st;
    double mean = 0.0;
    for (double v : cap)
    {
        if (!std::isfinite(v))
            st.hasNan = true;
        mean += v;
    }
    st.dcOffset = std::abs(mean / static_cast<double>(N));

    auto binMag = [&](double targetHz) -> double
    {
        double re = 0.0, im = 0.0, wSum = 0.0;
        for (int n = 0; n < N; ++n)
        {
            const double w = 0.5 * (1.0 - std::cos(kTwoPi * static_cast<double>(n) / static_cast<double>(N - 1)));
            const double ph = kTwoPi * targetHz * static_cast<double>(n) / fs;
            re += cap[static_cast<size_t>(n)] * w * std::cos(ph);
            im -= cap[static_cast<size_t>(n)] * w * std::sin(ph);
            wSum += w;
        }
        return (2.0 * std::sqrt(re * re + im * im)) / std::max(1.0, wSum);
    };

    const double m1 = binMag(1000.0);
    const double m2 = binMag(2000.0);
    const double m3 = binMag(3000.0);
    const double m4 = binMag(4000.0);
    const double m5 = binMag(5000.0);

    st.fundDb = 20.0 * std::log10(std::max(1.0e-9, m1));
    st.h2Dbc = 20.0 * std::log10(std::max(1.0e-9, m2 / std::max(1.0e-9, m1)));
    st.h3Dbc = 20.0 * std::log10(std::max(1.0e-9, m3 / std::max(1.0e-9, m1)));
    st.h4Dbc = 20.0 * std::log10(std::max(1.0e-9, m4 / std::max(1.0e-9, m1)));
    st.h5Dbc = 20.0 * std::log10(std::max(1.0e-9, m5 / std::max(1.0e-9, m1)));
    st.thdPct = 100.0 * std::sqrt(m2 * m2 + m3 * m3 + m4 * m4 + m5 * m5) / std::max(1.0e-9, m1);
    return st;
}

void saveComponentPng(juce::Component& comp, const juce::File& file)
{
    auto img = comp.createComponentSnapshot(comp.getLocalBounds(), true, 2.0f);
    juce::PNGImageFormat png;
    file.deleteFile();
    if (auto stream = file.createOutputStream())
        png.writeImageToStream(img, *stream);
}

void renderVisualSnapshots(const juce::String& outDirPath)
{
    juce::ScopedJuceInitialiser_GUI guiInit;
    juce::File outDir(outDirPath);
    outDir.createDirectory();

    AddATubeProcessor proc;
    proc.prepareToPlay(48000.0, 512);

    std::unique_ptr<AddATubeEditor> editor(dynamic_cast<AddATubeEditor*>(proc.createEditor()));
    if (!editor)
        return;

    // 1. Compact EF86 idle & saturated
    editor->getTubeRenderer().setTubeType(TubeType::EF86);
    editor->getTubeRenderer().setInstantGlowForSnapshot(0.0f, 1.0f, 0.0f);
    saveComponentPng(*editor, outDir.getChildFile("addatube-compact-idle.png"));

    editor->getTubeRenderer().setInstantGlowForSnapshot(0.95f, 1.0f, 0.0f);
    saveComponentPng(*editor, outDir.getChildFile("addatube-compact-saturated.png"));

    // 2. Expanded Circuit Lab on 12DW7
    if (auto* p = proc.getAPVTS().getParameter(params::tubeType))
        p->setValueNotifyingHost(p->convertTo0to1(static_cast<float>(TubeType::T12DW7)));
    proc.resetCurrentTubeToOptimal();
    editor->getTubeRenderer().setTubeType(TubeType::T12DW7);
    editor->getTubeRenderer().setInstantGlowForSnapshot(0.65f, 1.0f, 0.0f);
    editor->setLabExpanded(true);
    saveComponentPng(*editor, outDir.getChildFile("addatube-circuit-lab.png"));

    // 3. 1200x360 horizontal showcase strip of 6 distinct tubes
    const TubeType stripTubes[] = {
        TubeType::EF86, TubeType::T6N16BV, TubeType::T5881,
        TubeType::T6AL5, TubeType::EL34, TubeType::T12DW7
    };
    {
        juce::Image strip(juce::Image::ARGB, 1200, 360, true);
        juce::Graphics g(strip);
        g.fillAll(juce::Colours::black);

        TubeRenderer tr;
        tr.setSize(190, 270);
        for (int i = 0; i < 6; ++i)
        {
            const auto& spec = TubeDatabase::getSpec(stripTubes[i]);
            tr.setTubeType(stripTubes[i]);
            tr.setInstantGlowForSnapshot(0.92f, 1.0f, spec.isOutputTransformerCoupled ? 0.85f : 0.0f);

            const int x = 20 + i * 195;
            {
                juce::Graphics::ScopedSaveState ss(g);
                g.addTransform(juce::AffineTransform::translation(static_cast<float>(x), 12.0f));
                tr.paintEntireComponent(g, false);
            }

            g.setColour(juce::Colour(0xfff0ece4));
            g.setFont(juce::Font(juce::FontOptions(17.0f).withStyle("Bold")));
            g.drawText(spec.name, x, 288, 190, 24, juce::Justification::centred, false);

            g.setColour(juce::Colour(0xff9a968e));
            g.setFont(juce::Font(juce::FontOptions(12.0f)));
            g.drawText(spec.subtitle, x - 6, 312, 202, 20, juce::Justification::centred, true);
        }

        juce::PNGImageFormat png;
        auto f = outDir.getChildFile("addatube-tubes-strip.png");
        f.deleteFile();
        if (auto s = f.createOutputStream())
            png.writeImageToStream(strip, *s);
    }

    // 4. 1200x630 Open Graph Social Card
    {
        juce::Image og(juce::Image::ARGB, 1200, 630, true);
        juce::Graphics g(og);
        g.fillAll(juce::Colours::black);

        // Subtle warm studio radial backdrop on right
        juce::ColourGradient bgGlow(juce::Colour(0x30ff6a00), 860.0f, 315.0f,
                                    juce::Colours::transparentBlack, 1200.0f, 315.0f, true);
        g.setGradientFill(bgGlow);
        g.fillRect(0, 0, 1200, 630);

        // Left typography block
        g.setColour(juce::Colour(0xffff9a38));
        g.setFont(juce::Font(juce::FontOptions(16.0f).withStyle("Bold")));
        g.drawText("OPEN-SOURCE AU / VST3 / STANDALONE FOR MACOS", 68, 130, 560, 24, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xfff5f2eb));
        g.setFont(juce::Font(juce::FontOptions(72.0f).withStyle("Bold")));
        g.drawText("AddATube", 64, 168, 560, 82, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xffc9c4ba));
        g.setFont(juce::Font(juce::FontOptions(25.0f)));
        g.drawFittedText("24 Virtual Vacuum Tubes. Zero Artificial EQ.\nPhysical Circuit Saturation with Real-Time Glow.",
                           68, 268, 530, 86, juce::Justification::topLeft, 3);

        // Pills
        const char* pills[] = { "EF86  5881  6N16B-V  6AL5  6BN6  12DW7", "Apple Silicon Native  |  v1.0.0  |  MIT Free" };
        g.setColour(juce::Colour(0xff141519));
        g.fillRoundedRectangle(68.0f, 386.0f, 470.0f, 38.0f, 8.0f);
        g.setColour(juce::Colour(0xff2c2f38));
        g.drawRoundedRectangle(68.0f, 386.0f, 470.0f, 38.0f, 8.0f, 1.0f);
        g.setColour(juce::Colour(0xffffb648));
        g.setFont(juce::Font(juce::FontOptions(15.0f).withStyle("Bold")));
        g.drawText(pills[0], 82, 386, 442, 38, juce::Justification::centredLeft, false);

        g.setColour(juce::Colour(0xff8f949e));
        g.setFont(juce::Font(juce::FontOptions(15.0f)));
        g.drawText(pills[1], 68, 444, 480, 26, juce::Justification::centredLeft, false);

        // Right 4 glowing tubes showcase
        const TubeType ogTubes[] = { TubeType::EF86, TubeType::T6N16BV, TubeType::T5881, TubeType::T6AL5 };
        TubeRenderer tr;
        tr.setSize(165, 340);
        for (int i = 0; i < 4; ++i)
        {
            const auto& spec = TubeDatabase::getSpec(ogTubes[i]);
            tr.setTubeType(ogTubes[i]);
            tr.setInstantGlowForSnapshot(0.95f, 1.0f, spec.isOutputTransformerCoupled ? 0.88f : 0.0f);
            juce::Graphics::ScopedSaveState ss(g);
            g.addTransform(juce::AffineTransform::translation(595.0f + static_cast<float>(i) * 142.0f, 130.0f));
            tr.paintEntireComponent(g, false);
        }

        juce::PNGImageFormat png;
        auto f = outDir.getChildFile("addatube-og.png");
        f.deleteFile();
        if (auto s = f.createOutputStream())
            png.writeImageToStream(og, *s);
    }

    std::printf("Rendered visual snapshots to %s\n", outDirPath.toRawUTF8());
}
} // namespace

int main(int argc, char* argv[])
{
    for (int i = 1; i + 1 < argc; ++i)
    {
        if (std::string(argv[i]) == "--render")
        {
            renderVisualSnapshots(argv[i + 1]);
            return 0;
        }
    }

    AddATubeEngine engine;
    constexpr double fs = 48000.0;
    const double freqs[] = { 20.0, 100.0, 1000.0, 5000.0, 10000.0, 18000.0 };

    std::printf("=== AddATube 24-Tube Physical Verification ===\n");
    std::printf("%-8s | %6s | %7s | %6s | %6s | %6s | %6s | %6s\n",
                "Tube", "1kGain", "MaxEQ20-10k", "18kDb", "THD-12", "THD 0", "THD+12", "H2/H3@0dB");
    std::printf("--------------------------------------------------------------------------------\n");

    int failures = 0;

    for (int i = 0; i < kNumTubes; ++i)
    {
        const TubeType t = static_cast<TubeType>(i);
        const auto& spec = TubeDatabase::getSpec(t);
        const auto cp = makeDefaultParams(t);

        double g1k = 0.0;
        double g18k = 0.0;
        double minG = 999.0, maxG = -999.0;
        for (double f : freqs)
        {
            const double g = measureSineGainDb(engine, cp, fs, f, 0.06f); // -24 dBFS
            if (f == 1000.0) g1k = g;
            if (f == 18000.0) g18k = g;
            if (f <= 10000.0)
            {
                minG = std::min(minG, g);
                maxG = std::max(maxG, g);
            }
        }
        const double maxEqDev = maxG - minG;

        const auto hLow  = measureHarmonics(engine, cp, fs, -6.0f);
        const auto hZero = measureHarmonics(engine, cp, fs,  6.0f);
        const auto hHigh = measureHarmonics(engine, cp, fs, 18.0f);

        if (std::abs(g1k) > 0.6 || maxEqDev > 0.6 || hHigh.hasNan || hHigh.dcOffset > 0.002)
        {
            std::printf("  [FAIL %s: g1k=%.2f eq=%.2f nan=%d dc=%.5f]\n",
                        spec.name, g1k, maxEqDev, hHigh.hasNan ? 1 : 0, hHigh.dcOffset);
            ++failures;
        }

        const auto& op = [&]() {
            TubeCircuit tc;
            tc.prepare(fs);
            tc.setParams(cp);
            return tc.getOperatingPoint();
        }();

        std::printf("%-8s | %+5.2fdB | %6.2fdB | %+5.2fdB | %5.2f%% | %5.2f%% | %5.2f%% | %+5.1f / %+5.1f | Vp=%5.1f Vk=%4.2f Ip=%5.2fmA Av=%5.1f\n",
                    spec.name, g1k, maxEqDev, g18k - g1k,
                    hLow.thdPct, hZero.thdPct, hHigh.thdPct,
                    hZero.h2Dbc, hZero.h3Dbc,
                    op.vp0, op.vk0, op.ip0 * 1000.0, op.smallSignalGain);
    }

    // Pentode vs Triode-Strapped verification
    std::printf("\n=== Pentode vs Triode-Strapped Comparison ===\n");
    for (TubeType t : { TubeType::EF86, TubeType::T5881, TubeType::T6BA6, TubeType::EL34 })
    {
        const auto& spec = TubeDatabase::getSpec(t);
        auto cpPent = makeDefaultParams(t);
        cpPent.topologyMode = 0;
        auto cpTri = cpPent;
        cpTri.topologyMode = 2;

        const auto stP = measureHarmonics(engine, cpPent, fs, 6.0f);
        const auto stT = measureHarmonics(engine, cpTri, fs, 6.0f);
        std::printf("%-6s: Pentode THD=%5.2f%% (H2=%+5.1f, H3=%+5.1f) | Triode THD=%5.2f%% (H2=%+5.1f, H3=%+5.1f)\n",
                    spec.name, stP.thdPct, stP.h2Dbc, stP.h3Dbc, stT.thdPct, stT.h2Dbc, stT.h3Dbc);
    }

    // Stress test & CPU benchmark
    std::printf("\n=== Stability & Real-Time CPU Benchmark (48kHz / 4x OS) ===\n");
    for (double testFs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        engine.prepare(testFs, 512, 2);
        auto cp = makeDefaultParams(TubeType::T12DW7);
        cp.plateVoltage = 24.0;
        cp.biasTrim = 1.0;
        juce::AudioBuffer<float> buf(2, 512);
        for (int i = 0; i < 512; ++i)
        {
            const float sq = (i % 64 < 32) ? 1.0f : -1.0f;
            buf.setSample(0, i, sq);
            buf.setSample(1, i, sq);
        }
        engine.process(buf, cp, 36.0f, 0.0f, 1);
        for (int i = 0; i < 512; ++i)
        {
            if (!std::isfinite(buf.getSample(0, i)))
            {
                std::printf("ERROR: Non-finite output at %.0f Hz!\n", testFs);
                ++failures;
                break;
            }
        }
    }

    engine.prepare(48000.0, 512, 2);
    auto cpBench = makeDefaultParams(TubeType::EF86);
    juce::AudioBuffer<float> benchBuf(2, 512);
    for (int i = 0; i < 512; ++i)
    {
        const float s = 0.5f * static_cast<float>(std::sin(kTwoPi * 440.0 * i / 48000.0));
        benchBuf.setSample(0, i, s);
        benchBuf.setSample(1, i, s);
    }

    const int blocks = 2000; // ~21.3 seconds of stereo audio
    const auto t0 = std::chrono::high_resolution_clock::now();
    for (int b = 0; b < blocks; ++b)
        engine.process(benchBuf, cpBench, 6.0f, 0.0f, 1);
    const auto t1 = std::chrono::high_resolution_clock::now();
    const double elapsedSec = std::chrono::duration<double>(t1 - t0).count();
    const double audioSec = static_cast<double>(blocks * 512) / 48000.0;
    const double cpuPct = 100.0 * (elapsedSec / audioSec);
    std::printf("CPU Load (1 stereo EF86 @ 48kHz, 4x OS): %.2f%% of 1 core\n", cpuPct);
    if (cpuPct > 3.5)
        ++failures;

    // 20-instance stereo CPU benchmark (mixed topologies)
    std::array<AddATubeEngine, 20> rack;
    std::array<CircuitParams, 20> rackParams;
    const TubeType rackTubes[] = {
        TubeType::EF86, TubeType::T12AX7, TubeType::T5881, TubeType::T6BA6,
        TubeType::T6AL5, TubeType::T6BN6, TubeType::T12DW7, TubeType::EL34
    };
    for (size_t i = 0; i < 20; ++i)
    {
        rack[i].prepare(48000.0, 512, 2);
        rackParams[i] = makeDefaultParams(rackTubes[i % 8]);
    }
    const int rackBlocks = 250; // ~2.67s of 20-instance stereo audio
    const auto rt0 = std::chrono::high_resolution_clock::now();
    for (int b = 0; b < rackBlocks; ++b)
    {
        for (size_t i = 0; i < 20; ++i)
            rack[i].process(benchBuf, rackParams[i], 6.0f, 0.0f, 1);
    }
    const auto rt1 = std::chrono::high_resolution_clock::now();
    const double rackElapsed = std::chrono::duration<double>(rt1 - rt0).count();
    const double rackAudioSec = static_cast<double>(rackBlocks * 512) / 48000.0;
    const double rackCpuPct = 100.0 * (rackElapsed / rackAudioSec);
    std::printf("CPU Load (20 stereo instances mixed @ 48kHz, 4x OS, single thread): %.2f%% of 1 core\n", rackCpuPct);
    if (rackCpuPct > 65.0)
        ++failures;

    // Direct Newton-Raphson vs. Optimized LUT Residual Verification
    std::printf("\n=== Direct Newton-Raphson vs. LUT Residual (@ 0 dBFS, 192 kHz) ===\n");
    for (TubeType t : rackTubes)
    {
        const auto& spec = TubeDatabase::getSpec(t);
        const auto cp = makeDefaultParams(t);
        TubeCircuit directC, lutC;
        directC.prepare(192000.0);
        lutC.prepare(192000.0);
        directC.setParams(cp);
        lutC.setParams(cp);

        constexpr int N = 4096;
        std::vector<float> lutBuf(N, 0.0f);
        double errSq = 0.0, sigSq = 0.0;
        for (int i = 0; i < N; ++i)
        {
            const float x = 0.8f * static_cast<float>(std::sin(kTwoPi * 1000.0 * i / 192000.0));
            lutBuf[static_cast<size_t>(i)] = x;
        }
        lutC.processBlock(lutBuf.data(), N);
        for (int i = 0; i < N; ++i)
        {
            const float x = 0.8f * static_cast<float>(std::sin(kTwoPi * 1000.0 * i / 192000.0));
            const double dOut = directC.processSampleDirect(static_cast<double>(x));
            const double lOut = static_cast<double>(lutBuf[static_cast<size_t>(i)]);
            const double diff = dOut - lOut;
            errSq += diff * diff;
            sigSq += dOut * dOut;
        }
        const double rmsDb = 10.0 * std::log10(std::max(1.0e-12, errSq / std::max(1.0e-12, sigSq)));
        std::printf("%-8s: Direct-vs-LUT RMS Residual = %6.2f dB\n", spec.name, rmsDb);
        if (rmsDb > -50.0)
            ++failures;
    }

    std::printf("\nSummary: %d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
