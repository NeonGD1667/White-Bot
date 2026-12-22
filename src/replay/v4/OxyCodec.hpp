#pragma once
#include "FormatRegistry.hpp"

namespace wb::v4 {

/// Clean-room Oxy (OXYGMD) v1.1.0 codec (uncompressed path). Encode + decode.
std::unique_ptr<ICodec> makeOxyCodec();

} // namespace wb::v4
