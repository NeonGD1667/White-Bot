#pragma once

#include "MacroFormat.hpp"
#include "../macro.hpp"

inline Macro macroFromData(MacroData const& md) {
    Macro m;
    m.framerate = md.framerate > 1.f ? md.framerate : 240.f;
    m.inputs.reserve(md.inputs.size());
    for (auto const& in : md.inputs) {
        m.inputs.emplace_back(
            static_cast<int>(in.frame),
            static_cast<int>(in.button ? in.button : 1),
            in.player2 != 0,
            in.down != 0
        );
    }
    return m;
}

inline MacroData dataFromMacro(Macro const& m) {
    MacroData md;
    md.framerate = m.framerate;
    md.inputs.reserve(m.inputs.size());
    for (auto const& in : m.inputs) {
        WBRInput w;
        w.frame = static_cast<uint32_t>(in.frame);
        w.button = static_cast<uint8_t>(in.button);
        w.player2 = in.player2 ? 1 : 0;
        w.down = in.down ? 1 : 0;
        md.inputs.push_back(w);
    }
    return md;
}

inline Result<> saveMacroWithRegistry(Macro const& m, std::string const& path) {
    auto* fmt = MacroFormatRegistry::get().detect(path);
    if (!fmt) {
        // try by extension only
        auto pos = path.find_last_of('.');
        if (pos != std::string::npos)
            fmt = MacroFormatRegistry::get().findByExtension(path.substr(pos));
    }
    if (!fmt) return Err("No macro format for path");
    return fmt->save(dataFromMacro(m), path);
}
