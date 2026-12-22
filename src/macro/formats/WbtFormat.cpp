#include "WbtFormat.hpp"
#include <cstring>
#include <fstream>
#include <vector>

bool WbtFormat::canLoad(std::string_view path) const {
    if (!(path.ends_with(".wbt") || path.ends_with(".WBT"))) return false;
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return false;
    char mag[4]{};
    f.read(mag, 4);
    return std::memcmp(mag, "WBT1", 4) == 0;
}

Result<MacroData> WbtFormat::load(std::string_view path) {
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return Err("Cannot open WBT");
    char mag[4]{};
    f.read(mag, 4);
    if (std::memcmp(mag, "WBT1", 4) != 0) return Err("Bad WBT magic");
    uint16_t ver = 0;
    f.read(reinterpret_cast<char*>(&ver), 2);
    if (ver != 1) return Err("Unsupported WBT version");
    float tps = 240.f;
    f.read(reinterpret_cast<char*>(&tps), 4);
    uint32_t n = 0;
    f.read(reinterpret_cast<char*>(&n), 4);
    if (n > 5'000'000u) return Err("WBT too many inputs");
    MacroData d;
    d.framerate = tps > 1.f ? tps : 240.f;
    d.description = "WBT";
    d.inputs.reserve(n);
    for (uint32_t i = 0; i < n; ++i) {
        double t = 0;
        uint8_t button = 1, flags = 0;
        f.read(reinterpret_cast<char*>(&t), 8);
        f.read(reinterpret_cast<char*>(&button), 1);
        f.read(reinterpret_cast<char*>(&flags), 1);
        if (!f) return Err("Truncated WBT");
        WBRInput w;
        w.frame = static_cast<uint32_t>(t * d.framerate + 0.5);
        w.button = button ? button : 1;
        w.down = (flags & 1) ? 1 : 0;
        w.player2 = (flags & 2) ? 1 : 0;
        d.inputs.push_back(w);
    }
    return Ok(std::move(d));
}

Result<> WbtFormat::save(const MacroData& data, std::string_view path) {
    std::ofstream f(std::string(path), std::ios::binary | std::ios::trunc);
    if (!f) return Err("Cannot write WBT");
    f.write("WBT1", 4);
    uint16_t ver = 1;
    f.write(reinterpret_cast<char*>(&ver), 2);
    float tps = data.framerate > 1.f ? data.framerate : 240.f;
    f.write(reinterpret_cast<char*>(&tps), 4);
    uint32_t n = static_cast<uint32_t>(data.inputs.size());
    f.write(reinterpret_cast<char*>(&n), 4);
    for (auto const& in : data.inputs) {
        double t = static_cast<double>(in.frame) / static_cast<double>(tps);
        uint8_t button = in.button ? in.button : 1;
        uint8_t flags = static_cast<uint8_t>((in.down ? 1 : 0) | ((in.player2 ? 1 : 0) << 1));
        f.write(reinterpret_cast<char*>(&t), 8);
        f.write(reinterpret_cast<char*>(&button), 1);
        f.write(reinterpret_cast<char*>(&flags), 1);
    }
    return Ok();
}

REGISTER_MACRO_FORMAT(WbtFormat);
