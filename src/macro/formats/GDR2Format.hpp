#pragma once
#include "../MacroFormat.hpp"

// GDR / GDR2 – compatible with popular GD bots (xdBot family style)
// Typical layout (simplified, little-endian):
//   magic / version header
//   fps float
//   count u32
//   entries: frame u32, buttons bitfield / state

class GDR2Format : public MacroFormat {
public:
    std::string_view id() const override { return "gdr2"; }
    std::string_view name() const override { return "GDR2"; }
    std::string_view extension() const override { return ".gdr2"; }
    std::vector<std::string> aliases() const override { return {".gdr"}; }

    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
