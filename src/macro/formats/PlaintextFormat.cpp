
#include "PlaintextFormat.hpp"
#include "../../utils/safe_parse.hpp"
#include <fstream>
#include <sstream>

bool PlaintextFormat::canLoad(std::string_view path) const {
    return path.ends_with(".txt") || path.ends_with(".TXT");
}

Result<MacroData> PlaintextFormat::load(std::string_view path) {
    std::ifstream f{std::string(path)};
    if (!f) return Err("Cannot open plaintext macro");

    MacroData d;
    d.framerate = 240.f;
    std::string line;
    bool first = true;

    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;

        std::stringstream ss(line);
        std::string a, b, c, e;
        if (!(ss >> a)) continue;

        if (first) {
            first = false;
            if (auto fps = wb::parseFloat(a)) {
                if (*fps > 1.f && *fps < 10000.f && !(ss >> b)) {
                    d.framerate = *fps;
                    continue;
                }
            }
        }

        // frame down button [player2]
        auto frame = wb::parseInt(a, 0, 100000000);
        if (!frame) continue;

        ss >> b >> c >> e;

        WBRInput w;
        w.frame = (uint32_t)*frame;
        w.down = (b == "1" || b == "true" || b == "down") ? 1 : 0;
        w.button = (uint8_t)(wb::parseInt(c, 1, 3).value_or(1));
        w.player2 = (e == "1" || e == "true" || e == "p2") ? 1 : 0;

        d.inputs.push_back(w);
    }

    return Ok(std::move(d));
}

Result<> PlaintextFormat::save(const MacroData& data, std::string_view path) {
    std::ofstream f{std::string(path), std::ios::trunc};
    if (!f) return Err("Cannot write plaintext");

    f << "# White Bot plaintext macro\n" << data.framerate << "\n";

    for (auto const& in : data.inputs) {
        f << in.frame << ' ' << (int)in.down << ' '
          << (int)(in.button ? in.button : 1) << ' ' << (int)in.player2 << "\n";
    }

    return Ok();
}

REGISTER_MACRO_FORMAT(PlaintextFormat);
