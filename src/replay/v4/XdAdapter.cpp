#include "XdAdapter.hpp"
#include "../../utils/safe_parse.hpp"
#include <fstream>
#include <sstream>
#include <vector>

namespace wb::v4 {

gdr::Result<gdr::Replay> importXd(std::span<const char> text, size_t maxBytes) {
    if (text.size() > maxBytes) {
        gdr::Error e; e.code = gdr::ErrorCode::LimitExceeded; e.message = "XD: too large";
        return e;
    }
    gdr::Replay r;
    r.bot.name = "XD";
    r.bot.version = "1";
    r.framerate = 240;
    float fpsMul = 1.f;
    std::string content(text.begin(), text.end());
    std::stringstream ss(content);
    std::string line;
    while (std::getline(ss, line)) {
        std::stringstream ls(line);
        std::string item;
        std::vector<std::string> action;
        while (std::getline(ls, item, '|'))
            action.push_back(item);
        if (action.empty()) continue;
        if (action.size() < 4) {
            if (action[0] == "android") fpsMul = 4.f;
            else if (auto fps = wb::parseInt(action[0], 1, 100000))
                fpsMul = 240.f / static_cast<float>(*fps);
            continue;
        }
        auto frameTok = wb::parseInt(action[0], 0, 100000000);
        auto buttonTok = wb::parseInt(action[2], 0, 32);
        if (!frameTok || !buttonTok) continue;
        gdr::Input in;
        in.frame = static_cast<uint64_t>(std::lround(static_cast<float>(*frameTok) * fpsMul));
        in.button = static_cast<uint8_t>(*buttonTok);
        in.down = action[1] == "1";
        in.player2 = action.size() > 3 && action[3] == "1";
        r.inputs.push_back(in);
    }
    if (!r.inputs.empty())
        r.lastRecordedFrame = static_cast<uint32_t>(r.inputs.back().frame);
    return r;
}

gdr::Result<gdr::Replay> importXdFile(std::string_view path, size_t maxBytes) {
    std::ifstream f(std::string(path), std::ios::binary);
    if (!f) {
        gdr::Error e; e.code = gdr::ErrorCode::Io; e.message = "XD: open failed";
        return e;
    }
    f.seekg(0, std::ios::end);
    auto sz = f.tellg();
    if (sz < 0 || static_cast<size_t>(sz) > maxBytes) {
        gdr::Error e; e.code = gdr::ErrorCode::LimitExceeded; e.message = "XD: too large";
        return e;
    }
    f.seekg(0);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    return importXd(std::span<const char>(s.data(), s.size()), maxBytes);
}

} // namespace wb::v4
