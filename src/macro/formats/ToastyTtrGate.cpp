#include "ToastyTtrGate.hpp"

bool ToastyTtrGate::canLoad(std::string_view path) const {
    return path.ends_with(".ttr") || path.ends_with(".ttr3") || path.ends_with(".ttr2") ||
           path.ends_with(".TTR") || path.ends_with(".TTR3");
}

Result<MacroData> ToastyTtrGate::load(std::string_view) {
    return Err(
        "Toasty TTR/TTR3 is PolyForm Strict licensed and is not bundled in White Bot. "
        "Use .wbt (White Bot Tick) or convert via an authorized tool. "
        "Place written permission in docs/permissions/ before enabling TTR interop."
    );
}

Result<> ToastyTtrGate::save(const MacroData&, std::string_view) {
    return Err("Saving Toasty TTR is not available (PolyForm Strict). Use .wbt instead.");
}

REGISTER_MACRO_FORMAT(ToastyTtrGate);
