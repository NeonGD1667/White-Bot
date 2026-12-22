#pragma once
#include "../MacroFormat.hpp"

/// ReplayBot "RPLY" binary (MIT — matcool/ReplayBot). Frame-mode only on write.
class RplyFormat : public MacroFormat {
public:
    std::string_view id() const override { return "rply"; }
    std::string_view name() const override { return "ReplayBot RPLY"; }
    std::string_view extension() const override { return ".replay"; }
    std::vector<std::string> aliases() const override { return {".rply"}; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
