#pragma once

#include "../DSP/TubeSpec.h"
#include <array>

namespace addatube
{

enum class EnvelopeStyle
{
    NovalShort,
    NovalTall,
    Miniature7Pin,
    Miniature7PinStubby,
    OctalGT,
    OctalShouldered,
    OctalPowerTall,
    Subminiature,
    SubminiatureSoviet
};

enum class SocketStyle
{
    Ceramic9Pin,
    Ceramic7Pin,
    BakeliteBlackOctal,
    BakeliteBrownOctal,
    CoinBaseOctal,
    WireLeadCeramic
};

enum class InternalStyle
{
    PerforatedMesh,
    SolidDarkShield,
    RibbedBoxPlate,
    DualTriodePlates,
    AsymmetricDualPlates,
    PowerAnodeVents,
    TwinDiodeCans,
    GatedBeamCage,
    SubminiaturePlate
};

struct TubeVisualSpec
{
    TubeType type = TubeType::EF86;
    const char* etchedLabel = "EF86";
    EnvelopeStyle envelope = EnvelopeStyle::NovalShort;
    SocketStyle socket = SocketStyle::Ceramic9Pin;
    InternalStyle internals = InternalStyle::PerforatedMesh;

    float glassWidthRatio = 0.28f;   // Relative to component height
    float glassHeightRatio = 0.52f;  // Relative to component height
    float baseHeightRatio = 0.14f;
    bool hasTopPip = true;
    bool hasSideGetter = false;
    bool hasTopGetter = true;
    bool supportsBlueFluorescence = false;
    float anodeFinishWarmth = 0.0f;  // 0 = cool gunmetal, 1 = dark charcoal/blackened
};

const TubeVisualSpec& getTubeVisualSpec(TubeType type) noexcept;

} // namespace addatube
