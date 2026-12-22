#pragma once
#include "../MacroFormat.hpp"

/// Isolated Toasty TTR probe — does not implement TTR3 wire format (PolyForm Strict).
/// Detects possible Toasty files by extension only and returns a clear error.
class ToastyTtrGate : public MacroFormat {
public:
    std::string_view id() const override { return "toasty-ttr-gate"; }
    std::string_view name() const override { return "Toasty TTR (not bundled)"; }
    std::string_view extension() const override { return ".ttr"; }
    std::vector<std::string> aliases() const override { return {".ttr3", ".ttr2"}; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData&, std::string_view) override;
};
