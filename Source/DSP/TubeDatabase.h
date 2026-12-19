#pragma once

#include "TubeSpec.h"
#include <array>

namespace addatube
{

class TubeDatabase
{
public:
    static const std::array<TubeSpec, kNumTubes>& getAll() noexcept;
    static const TubeSpec& getSpec(TubeType type) noexcept;
    static const TubeSpec& getSpec(int index) noexcept;
    static int getCount() noexcept { return kNumTubes; }
};

} // namespace addatube
