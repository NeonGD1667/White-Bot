#include "MacroFormat.hpp"
#include <Geode/Geode.hpp>

using namespace geode::prelude;

// Formats self-register via REGISTER_MACRO_FORMAT in their TUs.
// Helper used by load UI:

Result<MacroData> wbLoadMacroAuto(std::string const& path) {
    auto* fmt = MacroFormatRegistry::get().detect(path);
    if (!fmt) return Err("Unknown macro format");
    return fmt->load(path);
}
