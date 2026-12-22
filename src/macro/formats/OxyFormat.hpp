#pragma once
#include "../MacroFormat.hpp"

class OxyFormat : public MacroFormat {
public:
    std::string_view id() const override { return "oxy"; }
    std::string_view name() const override { return "Oxy (OXYGMD)"; }
    std::string_view extension() const override { return ".oxy"; }

    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
