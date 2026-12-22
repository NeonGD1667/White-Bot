#pragma once
#include "../MacroFormat.hpp"

/// GDR1 MessagePack (.gdr) and JSON (.gdr.json) via gdr library
class GdrMsgPackFormat : public MacroFormat {
public:
    std::string_view id() const override { return "gdr1-msgpack"; }
    std::string_view name() const override { return "GDR1 MessagePack"; }
    std::string_view extension() const override { return ".gdr"; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};

class GdrJsonFormat : public MacroFormat {
public:
    std::string_view id() const override { return "gdr1-json"; }
    std::string_view name() const override { return "GDR1 JSON"; }
    std::string_view extension() const override { return ".gdr.json"; }
    std::vector<std::string> aliases() const override { return {".json"}; }
    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
