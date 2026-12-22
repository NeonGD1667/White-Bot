#include "GdrFormat.hpp"
#include "../../replay/gdr.hpp"
#include <fstream>

static std::vector<uint8_t> readAll(std::string const& path) {
    std::ifstream f(path, std::ios::binary);
    if (!f) return {};
    return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {});
}
static bool writeAll(std::string const& path, std::vector<uint8_t> const& b) {
    std::ofstream f(path, std::ios::binary | std::ios::trunc);
    if (!f) return false;
    f.write(reinterpret_cast<char const*>(b.data()), (std::streamsize)b.size());
    return (bool)f;
}
static MacroData fromReplay(gdr::Replay const& r) {
    MacroData d;
    d.framerate = (float)(r.framerate > 0 ? r.framerate : 240.0);
    d.description = r.description;
    for (auto const& in : r.inputs) {
        WBRInput w;
        w.frame = (uint32_t)in.frame;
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

bool GdrMsgPackFormat::canLoad(std::string_view path) const {
    if (!(path.ends_with(".gdr") || path.ends_with(".GDR"))) return false;
    if (path.ends_with(".gdr.json") || path.ends_with(".GDR.JSON")) return false;
    auto b = readAll(std::string(path));
    if (b.empty()) return false;
    return gdr::detectFormat(b).format == gdr::Format::Gdr1MsgPack;
}
Result<MacroData> GdrMsgPackFormat::load(std::string_view path) {
    auto b = readAll(std::string(path));
    if (b.empty()) return Err("Cannot open GDR file");
    gdr::ImportOptions o; o.format = gdr::Format::Gdr1MsgPack;
    auto r = gdr::importReplay(b, o);
    if (!r) return Err(r.error().toString());
    return Ok(fromReplay(r.value()));
}
Result<> GdrMsgPackFormat::save(const MacroData& data, std::string_view path) {
    gdr::ExportOptions o; o.format = gdr::Format::Gdr1MsgPack;
    auto b = gdr::exportReplay(toReplay(data), o);
    if (!b) return Err(b.error().toString());
    if (!writeAll(std::string(path), b.value())) return Err("Write failed");
    return Ok();
}
REGISTER_MACRO_FORMAT(GdrMsgPackFormat);

bool GdrJsonFormat::canLoad(std::string_view path) const {
    std::string p(path);
    if (p.ends_with(".gdr.json") || p.ends_with(".GDR.JSON")) return true;
    // bare .json only if content looks like gdr
    if (!(p.ends_with(".json") || p.ends_with(".JSON"))) return false;
    auto b = readAll(p);
    if (b.empty()) return false;
    return gdr::detectFormat(b).format == gdr::Format::Gdr1Json;
}
Result<MacroData> GdrJsonFormat::load(std::string_view path) {
    auto b = readAll(std::string(path));
    if (b.empty()) return Err("Cannot open GDR JSON");
    gdr::ImportOptions o; o.format = gdr::Format::Gdr1Json;
    auto r = gdr::importReplay(b, o);
    if (!r) return Err(r.error().toString());
    return Ok(fromReplay(r.value()));
}
Result<> GdrJsonFormat::save(const MacroData& data, std::string_view path) {
    gdr::ExportOptions o; o.format = gdr::Format::Gdr1Json;
    auto b = gdr::exportReplay(toReplay(data), o);
    if (!b) return Err(b.error().toString());
    if (!writeAll(std::string(path), b.value())) return Err("Write failed");
    return Ok();
}
REGISTER_MACRO_FORMAT(GdrJsonFormat);
