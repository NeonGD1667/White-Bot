#include "RplyFormat.hpp"
#include <cstring>
#include <fstream>
#include <vector>

// Format (ReplayBot v2, MIT):
// magic "RPLY" | u8 version=2 | u8 type (0=XPOS,1=FRAME) | f32 fps
// repeated: (f32 x | u32 frame) + u8 state (bit0=hold, bit1=player2)

bool RplyFormat::canLoad(std::string_view path) const {
    if (!(path.ends_with(".replay") || path.ends_with(".rply") ||
          path.ends_with(".REPLAY") || path.ends_with(".RPLY")))
        return false;
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return false;
    char mag[4]{};
    f.read(mag, 4);
    return std::memcmp(mag, "RPLY", 4) == 0;
}

Result<MacroData> RplyFormat::load(std::string_view path) {
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) return Err("Cannot open RPLY file");
    f.seekg(0, std::ios::end);
    auto fileSize = static_cast<size_t>(f.tellg());
    f.seekg(0);
    char mag[4]{};
    f.read(mag, 4);
    if (std::memcmp(mag, "RPLY", 4) != 0) return Err("Not RPLY magic");
    uint8_t ver = 0, type = 1;
    f.read(reinterpret_cast<char*>(&ver), 1);
    if (ver == 2) f.read(reinterpret_cast<char*>(&type), 1);
    else if (ver != 1) return Err("Unsupported RPLY version");
    float fps = 240.f;
    f.read(reinterpret_cast<char*>(&fps), 4);
    MacroData d;
    d.framerate = fps > 1.f ? fps : 240.f;
    d.description = "ReplayBot RPLY";
    size_t left = fileSize - static_cast<size_t>(f.tellg());
    size_t count = left / 5;
    for (size_t i = 0; i < count; ++i) {
        WBRInput w{};
        if (type == 0) {
            float x = 0;
            f.read(reinterpret_cast<char*>(&x), 4);
            // approximate frame from x at 240 — xpos mode lossy
            w.frame = static_cast<uint32_t>(x > 0 ? x : 0);
        } else {
            uint32_t frame = 0;
            f.read(reinterpret_cast<char*>(&frame), 4);
            w.frame = frame;
        }
        uint8_t state = 0;
        f.read(reinterpret_cast<char*>(&state), 1);
        w.down = (state & 1) ? 1 : 0;
        w.player2 = (state & 2) ? 1 : 0;
        w.button = 1;
        d.inputs.push_back(w);
    }
    return Ok(std::move(d));
}

Result<> RplyFormat::save(const MacroData& data, std::string_view path) {
    std::ofstream f(std::string(path), std::ios::binary | std::ios::trunc);
    if (!f) return Err("Cannot write RPLY");
    f.write("RPLY", 4);
    uint8_t ver = 2, type = 1; // FRAME
    f.write(reinterpret_cast<char*>(&ver), 1);
    f.write(reinterpret_cast<char*>(&type), 1);
    float fps = data.framerate > 1.f ? data.framerate : 240.f;
    f.write(reinterpret_cast<char*>(&fps), 4);
    for (auto const& in : data.inputs) {
        uint32_t frame = in.frame;
        f.write(reinterpret_cast<char*>(&frame), 4);
        uint8_t state = static_cast<uint8_t>((in.down ? 1 : 0) | ((in.player2 ? 1 : 0) << 1));
        f.write(reinterpret_cast<char*>(&state), 1);
    }
    return Ok();
}

REGISTER_MACRO_FORMAT(RplyFormat);
