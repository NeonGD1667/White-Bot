#include "WBRFormat.hpp"
#include <fstream>
#include <cstring>

bool WBRFormat::canLoad(std::string_view path) const {
    if (!(path.ends_with(".wbr") || path.ends_with(".WBR"))) return false;
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return false;
    char magic[4]{};
    f.read(magic, 4);
    return magic[0]=='W' && magic[1]=='B' && magic[2]=='R';
}

Result<MacroData> WBRFormat::load(std::string_view path) {
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return Err("Cannot open file");

    WBRHeader hdr{};
    f.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
    if (!f) return Err("Truncated header");
    if (hdr.magic[0]!='W' || hdr.magic[1]!='B' || hdr.magic[2]!='R') {
        return Err("Bad magic");
    }
    if (hdr.version != 1) return Err("Unsupported WBR version");

    MacroData data;
    data.framerate = hdr.framerate;
    data.inputs.resize(hdr.inputCount);
    if (hdr.inputCount) {
        f.read(reinterpret_cast<char*>(data.inputs.data()),
               static_cast<std::streamsize>(hdr.inputCount * sizeof(WBRInput)));
        if (!f) return Err("Truncated input table");
    }
    data.description = fmt::format("WBR v{} – {} inputs @ {:.0f} TPS",
        hdr.version, hdr.inputCount, hdr.framerate);
    return Ok(std::move(data));
}

Result<> WBRFormat::save(const MacroData& data, std::string_view path) {
    std::ofstream f(std::string(path), std::ios::binary | std::ios::trunc);
    if (!f) return Err("Cannot create file");

    WBRHeader hdr{};
    hdr.framerate = data.framerate;
    hdr.inputCount = static_cast<uint32_t>(data.inputs.size());
    f.write(reinterpret_cast<const char*>(&hdr), sizeof(hdr));
    if (!data.inputs.empty()) {
        f.write(reinterpret_cast<const char*>(data.inputs.data()),
                static_cast<std::streamsize>(data.inputs.size() * sizeof(WBRInput)));
    }
    if (!f) return Err("Write failed");
    return Ok();
}

REGISTER_MACRO_FORMAT(WBRFormat);
