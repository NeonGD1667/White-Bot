#pragma once
#include "../MacroFormat.hpp"

/// White Bot Tick (.wbt) — independent time-based format (not Toasty TTR / PolyForm).
class WbtFormat : public MacroFormat {
public:
    std::string_view id() const override { return "wbt"; }
    std::string_view name() const override { return "White Bot Tick (WBT)"; }
    std::string_view extension() const override { return ".wbt"; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
