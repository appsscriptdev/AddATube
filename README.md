# AddATube

**24 Virtual Vacuum Tubes. Zero Artificial EQ. Pure Physical Circuit Saturation.**

[![macOS Apple Silicon](https://img.shields.io/badge/macOS-Apple%20Silicon-000000?style=flat-square&logo=apple)](https://github.com/appsscriptdev/AddATube/releases/latest)
[![Formats](https://img.shields.io/badge/Formats-AU%20%7C%20VST3%20%7C%20Standalone-ff9a38?style=flat-square)](https://github.com/appsscriptdev/AddATube/releases/latest)
[![C++20 / JUCE](https://img.shields.io/badge/C%2B%2B20-JUCE%208-22252c?style=flat-square)](https://github.com/juce-framework/JUCE)
[![License: MIT](https://img.shields.io/badge/License-MIT-34c759?style=flat-square)](LICENSE)

**[Download AddATube v1.1.0 Installer (.dmg)](https://github.com/appsscriptdev/AddATube/releases/download/v1.1.0/AddATube-Installer.dmg)** · **[Website & Interactive Demo](https://appsscriptdev.github.io/addatube/)**

---

**AddATube** (a play on *“Attitude”*) is a minimalist AU, VST3, and Standalone audio plugin that virtualizes a single-tube analog stage—just a tube socket, input/output transformer, and the strictly necessary biasing and coupling components.

On the surface: a tube selector, **Input Gain**, **Output Gain**, and a photorealistic vacuum tube against pure `#000000` black that glows warm amber when powered on and brightens organically as your audio saturates. Under the hood: a real-time implicit circuit solver and a hidden **Circuit Lab** for dialing plate voltage, triode/pentode strapping, PSU sag, heater starvation, and more.

<p align="center">
  <img src="docs/images/addatube-compact-idle.png" width="320" alt="AddATube EF86 Idle" />
  &nbsp;&nbsp;&nbsp;
  <img src="docs/images/addatube-compact-saturated.png" width="320" alt="AddATube EF86 Saturating" />
</p>

<p align="center">
  <img src="docs/images/addatube-tubes-strip.png" width="820" alt="AddATube Rare and Classic Vacuum Tubes" />
</p>

---

## Why AddATube?

- **Zero Artificial EQ**: No tone stacks, tilt filters, or baked-in high-pass/low-pass curves. Low-level frequency response is flat within **±0.28 dB (20 Hz – 10 kHz)** across all 24 tubes; the only high-frequency shaping comes from real physical **Miller capacitance** (`C_gk + (1 + |Av|) · C_gp`) and plate capacitance (`C_pk`).
- **One Tube, Real Circuit Physics**: Solves exact DC operating points via monotonic 34-step bisection and runs a warm-started Newton-Raphson per-sample solver with grid-conduction coupling-cap blocking, cathode bypass dynamics, screen-grid sag, and Faraday-flux transformer iron.
- **Photorealistic, Saturation-Reactive Tube UI**: Each of the 24 tubes renders its authentic glass envelope, socket/wire-leads, internal plates/mesh/shield, and etched designation—glowing with asymmetric thermal inertia (`25 ms` rise, `180 ms` decay) and subtle cobalt-violet glass fluorescence on high-B+ power valves.
- **Hidden Circuit Lab (`LAB`)**: Expand the side panel to tweak `Topology`, `Plate (B+)`, `Bias Trim`, `Load (RL)`, `Cathode Bypass`, `PSU Sag`, `Heater`, `Iron Drive` + `Bypass Iron`, `Quad Bias` (for `6BN6`), `Oversample` (`2x` / `4x` / `8x`), `Auto-Gain`, and view live DC operating telemetry (`Vp`, `Ip`, `Vg`, `Av`) alongside the real-time **Transfer Curve**.

<p align="center">
  <img src="docs/images/addatube-circuit-lab.png" width="760" alt="AddATube Hidden Circuit Lab on 12DW7" />
</p>

---

## The 24-Tube Roster

| Tube | Family / Topology | Character & Optimal Setup |
| :--- | :--- | :--- |
| **EF86** | Noval Audio Pentode | Perforated mesh shield; rich 2nd/3rd harmonic bloom & screen sag (`250V`) |
| **5879** | American Noval Pentode | Punchy midrange grit & firmer knee than EF86 (`250V`) |
| **6SJ7** | Octal GT Pentode | 1940s broadcast pentode; thick, woody low-mid weight (`250V`) |
| **6AU6** | 7-Pin Sharp Pentode | Focused, crisp harmonic edge with snappy transient compression (`250V`) |
| **6267** | Industrial Shielded Pentode | Solid internal shield; higher headroom & glassy harmonic sheen (`250V`) |
| **6BA6** | Remote-Cutoff Vari-Mu Pentode | Exponential variable-mu grid tail for swooping asymmetric compression (`250V`) |
| **6111** | Subminiature Medium-Mu Triode | Wire-lead mil-spec subminiature; tight transients & 2nd-harmonic warmth (`100V`) |
| **6021** | Subminiature Hi-Rel Triode | `μ = 35` subminiature sitting right between 12AU7 and 12AX7 (`100V`) |
| **6112** | Subminiature High-Mu Triode | `μ = 70` subminiature; singing, compressed asymmetric breakup (`100V`) |
| **6N16B-V** | Soviet Subminiature Triode | Ruggedized aerospace wire-lead tube; chewy midrange density (`100V`) |
| **6948** | Subminiature Starved Triode | Ultra-low `~0.3 mA` plate current; wooly lo-fi bloom & spongy sag (`100V`) |
| **5718** | Subminiature UHF Triode | Ultra-low capacitance; fast, open snap with crisp odd/even balance (`100V`) |
| **6SN7** | Octal Medium-Mu Triode | Large-bottle octal; wide headroom & velvety mastering-grade weight (`250V`) |
| **6SL7** | Octal High-Mu Triode | Vintage tweed & hi-fi octal (`μ = 70`); creamy liquid breakup (`250V`) |
| **12DW7** | Dissimilar Dual Triode (`ECC832`) | One `12AX7` half + one `12AU7` half; defaults to `A → B` dual cascade (`250V`) |
| **5963** | Computer-Rated Dual Triode | 1950s mainframe pulse-switching triode; sharper cutoff knee (`200V`) |
| **12AU7** | Noval Medium-Mu Triode (`ECC82`) | Open studio headroom blooming into round even-order warmth (`250V`) |
| **12AX7** | Noval High-Mu Triode (`ECC83`) | Iconic `μ = 100` preamp triode; singing sustain & natural Miller roll-off (`250V`) |
| **5881** | Beam Power Tetrode | Output-iron coupled `6L6WGB`; muscular punch & sharp beam knee (`320V`) |
| **6V6** | Beam Power Tetrode (`6V6GT`) | Single-ended Class-A tweed breakup with transformer low-end bloom (`285V`) |
| **EL34** | Octal True Power Pentode | Rounded suppressor-grid knee, upper-mid crunch & big iron sag (`360V`) |
| **EL84** | Noval Power Pentode (`6BQ5`) | Single-ended Class-A chime machine with sparkly upper-order harmonics (`250V`) |
| **6AL5** | Dual Thermionic Diode | Child-Langmuir `V^(3/2)` vacuum diode clipper (`Anti-Parallel`, `Half-Wave`, `Series Sag`) |
| **6BN6** | Gated-Beam Limiter Tube | Weird FM quadrature-detector S-curve limiter with live `Quad Bias` gating (`100V`) |

---

## Verified DSP, Efficiency & Validation (`v1.1.0`)

- **8.2x CPU Speedup (`48 kHz / 4x OS`)**:
  - Single stereo `EF86` instance: **`2.34%` of 1 core** (down from `19.23%` in `v1.0.0`).
  - 20 mixed stereo instances (single-threaded): **`61.93%` of 1 core** (spread across M4's Performance cores at ~15% total).
- **Direct Newton-Raphson vs. L1-Resident LUT Residual (`@ 0 dBFS, 192 kHz`)**:
  - `EF86`: `-74.12 dB` · `12AX7`: `-76.53 dB` · `5881`: `-67.83 dB` · `6BA6`: `-66.34 dB`
  - `6AL5`: `-100.24 dB` · `6BN6`: `-85.62 dB` · `12DW7`: `-61.02 dB` · `EL34`: `-70.72 dB`
- **`AddATubeAnalyzer` (24-Tube Sweep)**: `0` failures across all 24 tubes (`0.21–0.27 dB` max EQ deviation 20 Hz–10 kHz, `±0.17 dB` unity-gain calibration, zero `NaN`/`Inf` from `44.1 kHz` to `192 kHz`).
- **`auval -v aufx AdTu AdTb`**: `AU VALIDATION SUCCEEDED`.

---

## Installation (macOS)

1. Download **[AddATube-Installer.dmg](https://github.com/appsscriptdev/AddATube/releases/download/v1.1.0/AddATube-Installer.dmg)**.
2. Open the `.dmg` and double-click **`Install AddATube.pkg`** to install:
   - Audio Unit: `/Library/Audio/Plug-Ins/Components/AddATube.component`
   - VST3: `/Library/Audio/Plug-Ins/VST3/AddATube.vst3`
   - Standalone App: `/Applications/AddATube.app`
3. *Note on macOS Gatekeeper*: Because this is a free, ad-hoc signed open-source build, right-click `Install AddATube.pkg` → **Open** (or run `xattr -cr` on the downloaded `.dmg` if blocked).

---

## Building from Source

Requires macOS, Xcode Command Line Tools, CMake ≥ 3.22, and Ninja (JUCE `8.0.18-security` is fetched automatically via CMake `FetchContent`):

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 8
```

Every build automatically installs the AU, VST3, and Standalone targets locally and packages `dist/AddATube-Installer.dmg` via [`scripts/package_dmg.sh`](scripts/package_dmg.sh).

Run the 24-tube DSP & CPU analyzer:

```bash
./build/AddATubeAnalyzer_artefacts/Release/AddATubeAnalyzer
```

---

## Support

AddATube is 100% free and MIT-licensed. If it adds attitude to your mixes, consider [tipping `$tylerneedsdollars` on Cash App](https://cash.app/$tylerneedsdollars).
