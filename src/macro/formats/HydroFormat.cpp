#include "HydroFormat.hpp"
#include "../../replay/v4/HydroCodec.hpp"
#include <fstream>

using namespace wb::v4;

static std::vector<uint8_t> readFileBytes(std::string const& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return std::vector<uint8_t>(
        (std::istreambuf_iterator<char>(f)),
        std::istreambuf_iterator<char>());
}

static bool writeFileBytes(std::string const& path, std::vector<uint8_t> const& b) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<char const*>(b.data()), static_cast<std::streamsize>(b.size()));
    return static_cast<bool>(f);
}

static MacroData fromReplay(gdr::Replay const& r) {
    MacroData d;
    d.framerate = static_cast<float>(r.framerate > 0 ? r.framerate : 240.0);
    d.description = r.description;
    d.inputs.reserve(r.inputs.size());
    for (auto const& in : r.inputs) {
        WBRInput w;
        w.frame = static_cast<uint32_t>(in.frame);
        w.button = in.button ? in.button : 1;
        w.player2 = in.player2 ? 1 : 0;
        w.down = in.down ? 1 : 0;
        d.inputs.push_back(w);
    }
    return d;
}

static gdr::Replay toReplay(MacroData const& d) {
    gdr::Replay r;
    r.framerate = d.framerate > 1.f ? d.framerate : 240.f;
    r.description = d.description;
    r.bot.name = "White Bot";
    r.bot.version = "v4";
    for (auto const& w : d.inputs) {
        gdr::Input in;
        in.frame = w.frame;
        in.button = w.button ? w.button : 1;
        in.player2 = w.player2 != 0;
        in.down = w.down != 0;
        r.inputs.push_back(in);
    }
    return r;
}

bool HydroFormat::canLoad(std::string_view path) const {
    if (!(path.ends_with(".hydro") || path.ends_with(".HYDRO") ||
          path.ends_with(".h2o") || path.ends_with(".H2O")))
        return false;
    auto bytes = readFileBytes(std::string(path));
    if (bytes.size() < 6) return false;
    return makeHydroCodec()->sniff(bytes) == Confidence::Strong;
}

Result<MacroData> HydroFormat::load(std::string_view path) {
    auto bytes = readFileBytes(std::string(path));
    if (bytes.empty()) return Err("Cannot open Hydro file");
    auto codec = makeHydroCodec();
    auto r = codec->read(bytes, {});
    if (!r) return Err(r.error().toString());
    return Ok(fromReplay(r.value().replay));
}

Result<> HydroFormat::save(const MacroData& data, std::string_view path) {
    auto codec = makeHydroCodec();
    auto w = codec->write(toReplay(data), {});
    if (!w) return Err(w.error().toString());
    if (!writeFileBytes(std::string(path), w.value().bytes))
        return Err("Failed to write Hydro file");
    return Ok();
}

REGISTER_MACRO_FORMAT(HydroFormat);
