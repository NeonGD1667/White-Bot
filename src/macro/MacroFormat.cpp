#include "MacroFormat.hpp"

void MacroFormatRegistry::registerFormat(std::unique_ptr<MacroFormat> format) {
    if (!format) return;
    std::string id{format->id()};
    if (m_formats.contains(id)) {
        log::warn("Macro format '{}' already registered", id);
        return;
    }
    m_ordered.push_back(format.get());
    m_formats.emplace(std::move(id), std::move(format));
}

MacroFormat* MacroFormatRegistry::findById(std::string_view id) {
    auto it = m_formats.find(std::string(id));
    return it != m_formats.end() ? it->second.get() : nullptr;
}

MacroFormat* MacroFormatRegistry::findByExtension(std::string_view ext) {
    std::string e{ext};
    if (!e.empty() && e[0] != '.') e = "." + e;
    for (auto* f : m_ordered) {
        if (f->extension() == e) return f;
        for (auto& a : f->aliases()) {
            if (a == e) return f;
        }
    }
    return nullptr;
}

MacroFormat* MacroFormatRegistry::detect(std::string_view path) {
    // try extension first
    auto pos = path.find_last_of('.');
    if (pos != std::string_view::npos) {
        if (auto* f = findByExtension(path.substr(pos))) {
            if (f->canLoad(path)) return f;
        }
    }
    // fallback: ask each format
    for (auto* f : m_ordered) {
        if (f->canLoad(path)) return f;
    }
    return nullptr;
}
