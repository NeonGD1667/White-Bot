#pragma once
#include "FormatRegistry.hpp"

namespace wb::v4 {

/// Clean-room Hydro (H2OGMD) v1.1.1 codec. Encode + decode. MIT-format spec; no Hydro source copied.
std::unique_ptr<ICodec> makeHydroCodec();

} // namespace wb::v4
