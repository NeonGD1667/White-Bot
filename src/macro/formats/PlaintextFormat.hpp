#pragma once
#include "../MacroFormat.hpp"

/// Simple "frame down button player2" lines (export interop / debugging)
class PlaintextFormat : public MacroFormat {
public:
    std::string_view id() const override { return "plaintext"; }
    std::string_view name() const override { return "Plaintext Macro"; }
    std::string_view extension() const override { return ".txt"; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
