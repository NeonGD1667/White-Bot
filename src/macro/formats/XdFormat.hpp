#pragma once
#include "../MacroFormat.hpp"

class XdFormat : public MacroFormat {
public:
    std::string_view id() const override { return "xd"; }
    std::string_view name() const override { return "XD Text Macro"; }
    std::string_view extension() const override { return ".xd"; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
