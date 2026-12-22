#include "XdFormat.hpp"
#include "../../replay/v4/XdAdapter.hpp"
#include <fstream>
#include <sstream>

bool XdFormat::canLoad(std::string_view path) const {
    return path.ends_with(".xd") || path.ends_with(".XD");
}

Result<MacroData> XdFormat::load(std::string_view path) {
    auto r = wb::v4::importXdFile(path);
    if (!r) return Err(r.error().toString());
    MacroData d;
    d.framerate = static_cast<float>(r.value().framerate > 0 ? r.value().framerate : 240.0);
    d.description = r.value().description;
    for (auto const& in : r.value().inputs) {
        WBRInput w;
        w.frame = static_cast<uint32_t>(in.frame);
        w.button = in.button ? in.button : 1;
        w.player2 = in.player2 ? 1 : 0;
        w.down = in.down ? 1 : 0;
        d.inputs.push_back(w);
    }
    return Ok(std::move(d));
}

Result<> XdFormat::save(const MacroData& data, std::string_view path) {
    std::ofstream f(std::string(path), std::ios::trunc);
    if (!f) return Err("Cannot write XD file");
    int fps = data.framerate > 1.f ? static_cast<int>(data.framerate) : 240;
    f << fps << "\n";
    for (auto const& in : data.inputs) {
        f << in.frame << '|' << (in.down ? 1 : 0) << '|'
          << (int)(in.button ? in.button : 1) << '|'
          << (in.player2 ? 1 : 0) << "\n";
    }
    return Ok();
}

REGISTER_MACRO_FORMAT(XdFormat);
