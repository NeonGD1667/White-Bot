#include "GDR2Format.hpp"
#include <fstream>
#include <cstring>

namespace {
#pragma pack(push, 1)
struct GDRHeader {
    char     magic[4];   // "GDR\0" or similar
    uint16_t version;
    uint16_t reserved;
    float    fps;
    uint32_t count;
};
#pragma pack(pop)

struct GDREntry {
    uint32_t frame;
    uint8_t  button;   // 1 jump, 2 left, 3 right
    uint8_t  player2;
    uint8_t  down;
    uint8_t  pad;
};
}

bool GDR2Format::canLoad(std::string_view path) const {
    return path.ends_with(".gdr2") || path.ends_with(".gdr")
        || path.ends_with(".GDR2") || path.ends_with(".GDR");
}

Result<MacroData> GDR2Format::load(std::string_view path) {
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return Err("Cannot open GDR file");

    // Try structured header first
    GDRHeader hdr{};
    f.read(reinterpret_cast<char*>(&hdr), sizeof(hdr));
    if (!f) return Err("Truncated GDR header");

    MacroData data;
    bool hasMagic = (hdr.magic[0]=='G' && hdr.magic[1]=='D' && hdr.magic[2]=='R');

    if (hasMagic && hdr.count < 50'000'000u) {
        data.framerate = hdr.fps > 1.f ? hdr.fps : 240.f;
        data.inputs.resize(hdr.count);
        for (uint32_t i = 0; i < hdr.count; ++i) {
            GDREntry e{};
            f.read(reinterpret_cast<char*>(&e), sizeof(e));
            if (!f) return Err("Truncated GDR entries");
            data.inputs[i] = {e.frame, e.button, e.player2, e.down, 0};
        }
    } else {
        // Fallback: treat whole file as raw blob for later conversion
        f.clear();
        f.seekg(0, std::ios::end);
        auto size = static_cast<size_t>(f.tellg());
        f.seekg(0, std::ios::beg);
        data.raw.resize(size);
        f.read(reinterpret_cast<char*>(data.raw.data()), static_cast<std::streamsize>(size));
        data.framerate = 240.f;
        data.description = "GDR raw blob (needs conversion)";
        return Ok(std::move(data));
    }

    data.description = fmt::format("GDR2 – {} inputs @ {:.0f} TPS", data.inputs.size(), data.framerate);
    return Ok(std::move(data));
}

Result<> GDR2Format::save(const MacroData& data, std::string_view path) {
    std::ofstream f(std::string(path), std::ios::binary | std::ios::trunc);
    if (!f) return Err("Cannot create GDR file");

    GDRHeader hdr{};
    std::memcpy(hdr.magic, "GDR\0", 4);
    hdr.version = 2;
    hdr.fps = data.framerate;
    hdr.count = static_cast<uint32_t>(data.inputs.size());
    f.write(reinterpret_cast<const char*>(&hdr), sizeof(hdr));

    for (auto const& in : data.inputs) {
        GDREntry e{in.frame, in.button, in.player2, in.down, 0};
        f.write(reinterpret_cast<const char*>(&e), sizeof(e));
    }
    if (!f) return Err("GDR write failed");
    return Ok();
}

REGISTER_MACRO_FORMAT(GDR2Format);
