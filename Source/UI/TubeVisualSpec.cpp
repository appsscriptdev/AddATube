#include "TubeVisualSpec.h"
#include <algorithm>

namespace addatube
{

namespace
{
std::array<TubeVisualSpec, kNumTubes> buildVisualSpecs()
{
    std::array<TubeVisualSpec, kNumTubes> v{};

    auto set = [&](TubeType t, const char* lbl, EnvelopeStyle env, SocketStyle sock, InternalStyle intl,
                   float gw, float gh, float bh, bool pip, bool topGet, bool sideGet, bool blue, float warmth)
    {
        auto& s = v[static_cast<size_t>(t)];
        s.type = t;
        s.etchedLabel = lbl;
        s.envelope = env;
        s.socket = sock;
        s.internals = intl;
        s.glassWidthRatio = gw;
        s.glassHeightRatio = gh;
        s.baseHeightRatio = bh;
        s.hasTopPip = pip;
        s.hasTopGetter = topGet;
        s.hasSideGetter = sideGet;
        s.supportsBlueFluorescence = blue;
        s.anodeFinishWarmth = warmth;
    };

    // 1. EF86
    set(TubeType::EF86, "EF86", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::PerforatedMesh,
        0.26f, 0.50f, 0.14f, true, true, false, false, 0.2f);
    // 2. 5879
    set(TubeType::T5879, "5879", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::RibbedBoxPlate,
        0.26f, 0.52f, 0.14f, true, true, false, false, 0.3f);
    // 3. 6SJ7
    set(TubeType::T6SJ7, "6SJ7", EnvelopeStyle::OctalGT, SocketStyle::BakeliteBlackOctal, InternalStyle::SolidDarkShield,
        0.34f, 0.52f, 0.19f, false, false, true, false, 0.8f);
    // 4. 6111
    set(TubeType::T6111, "6111", EnvelopeStyle::Subminiature, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.14f, 0.46f, 0.18f, true, true, false, false, 0.3f);
    // 5. 6021
    set(TubeType::T6021, "6021", EnvelopeStyle::Subminiature, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.14f, 0.48f, 0.18f, true, true, false, false, 0.4f);
    // 6. 6112
    set(TubeType::T6112, "6112", EnvelopeStyle::Subminiature, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.135f, 0.46f, 0.18f, true, true, false, false, 0.2f);
    // 7. 6N16B-V
    set(TubeType::T6N16BV, "6N16B-V", EnvelopeStyle::SubminiatureSoviet, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.145f, 0.49f, 0.18f, true, true, false, false, 0.5f);
    // 8. 6948
    set(TubeType::T6948, "6948", EnvelopeStyle::Subminiature, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.13f, 0.44f, 0.18f, true, true, false, false, 0.15f);
    // 9. 6SN7
    set(TubeType::T6SN7, "6SN7", EnvelopeStyle::OctalGT, SocketStyle::BakeliteBlackOctal, InternalStyle::DualTriodePlates,
        0.35f, 0.54f, 0.19f, false, false, true, false, 0.7f);
    // 10. 6SL7
    set(TubeType::T6SL7, "6SL7", EnvelopeStyle::OctalGT, SocketStyle::BakeliteBrownOctal, InternalStyle::DualTriodePlates,
        0.34f, 0.53f, 0.19f, false, false, true, false, 0.55f);
    // 11. 12DW7
    set(TubeType::T12DW7, "12DW7", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::AsymmetricDualPlates,
        0.26f, 0.52f, 0.14f, true, true, false, false, 0.35f);
    // 12. 5881
    set(TubeType::T5881, "5881", EnvelopeStyle::OctalShouldered, SocketStyle::CoinBaseOctal, InternalStyle::PowerAnodeVents,
        0.41f, 0.54f, 0.16f, false, true, true, true, 0.85f);
    // 13. 6AU6
    set(TubeType::T6AU6, "6AU6", EnvelopeStyle::Miniature7Pin, SocketStyle::Ceramic7Pin, InternalStyle::RibbedBoxPlate,
        0.22f, 0.46f, 0.14f, true, true, false, false, 0.4f);
    // 14. 6267
    set(TubeType::T6267, "6267", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::SolidDarkShield,
        0.26f, 0.50f, 0.14f, true, true, false, false, 0.65f);
    // 15. 6BA6
    set(TubeType::T6BA6, "6BA6", EnvelopeStyle::Miniature7Pin, SocketStyle::Ceramic7Pin, InternalStyle::RibbedBoxPlate,
        0.22f, 0.47f, 0.14f, true, true, false, false, 0.3f);
    // 16. 5718
    set(TubeType::T5718, "5718", EnvelopeStyle::Subminiature, SocketStyle::WireLeadCeramic, InternalStyle::SubminiaturePlate,
        0.13f, 0.43f, 0.18f, true, true, false, false, 0.25f);
    // 17. 5963
    set(TubeType::T5963, "5963", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::DualTriodePlates,
        0.26f, 0.51f, 0.14f, true, true, false, false, 0.45f);
    // 18. 6AL5
    set(TubeType::T6AL5, "6AL5", EnvelopeStyle::Miniature7PinStubby, SocketStyle::Ceramic7Pin, InternalStyle::TwinDiodeCans,
        0.22f, 0.34f, 0.14f, true, true, false, false, 0.2f);
    // 19. 6BN6
    set(TubeType::T6BN6, "6BN6", EnvelopeStyle::Miniature7Pin, SocketStyle::Ceramic7Pin, InternalStyle::GatedBeamCage,
        0.22f, 0.48f, 0.14f, true, true, false, false, 0.5f);
    // 20. 12AU7
    set(TubeType::T12AU7, "12AU7", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::DualTriodePlates,
        0.26f, 0.50f, 0.14f, true, true, false, false, 0.3f);
    // 21. 12AX7
    set(TubeType::T12AX7, "12AX7", EnvelopeStyle::NovalShort, SocketStyle::Ceramic9Pin, InternalStyle::DualTriodePlates,
        0.26f, 0.53f, 0.14f, true, true, false, false, 0.5f);
    // 22. 6V6
    set(TubeType::T6V6, "6V6GT", EnvelopeStyle::OctalGT, SocketStyle::BakeliteBlackOctal, InternalStyle::PowerAnodeVents,
        0.34f, 0.55f, 0.19f, false, false, true, true, 0.8f);
    // 23. EL34
    set(TubeType::EL34, "EL34", EnvelopeStyle::OctalPowerTall, SocketStyle::BakeliteBrownOctal, InternalStyle::PowerAnodeVents,
        0.34f, 0.62f, 0.17f, false, true, false, true, 0.75f);
    // 24. EL84
    set(TubeType::EL84, "EL84", EnvelopeStyle::NovalTall, SocketStyle::Ceramic9Pin, InternalStyle::PowerAnodeVents,
        0.26f, 0.61f, 0.14f, true, true, false, true, 0.65f);

    return v;
}
} // namespace

const TubeVisualSpec& getTubeVisualSpec(TubeType type) noexcept
{
    static const std::array<TubeVisualSpec, kNumTubes> specs = buildVisualSpecs();
    const int idx = std::clamp(static_cast<int>(type), 0, kNumTubes - 1);
    return specs[static_cast<size_t>(idx)];
}

} // namespace addatube
