#pragma once
#include "../MacroFormat.hpp"

struct WBRHeader {
    char     magic[4] = {'W','B','R','\0'};
    uint16_t version = 1;
    uint16_t flags = 0;
    float    framerate = 240.f;
    uint32_t inputCount = 0;
};

class WBRFormat : public MacroFormat {
public:
    std::string_view id() const override { return "wbr"; }
    std::string_view name() const override { return "White Bot Replay"; }
    std::string_view extension() const override { return ".wbr"; }

    bool canLoad(std::string_view path) const override;
    Result<MacroData> load(std::string_view path) override;
    Result<> save(const MacroData& data, std::string_view path) override;
};
