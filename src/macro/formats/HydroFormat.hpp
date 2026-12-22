#pragma once
#include "../MacroFormat.hpp"

class HydroFormat : public MacroFormat {
public:
    std::string_view id() const override { return "hydro"; }
    std::string_view name() const override { return "Hydro (H2OGMD)"; }
    std::string_view extension() const override { return ".hydro"; }
    std::vector<std::string> aliases() const override { return {".h2o"}; }

    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
