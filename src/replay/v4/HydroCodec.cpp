#include "HydroCodec.hpp"
#include "BitIO.hpp"

#include <algorithm>
#include <cmath>

namespace wb::v4 {
namespace {

enum class HInput : uint8_t {
    P1JumpDown = 0, P1JumpUp = 1,
    P2JumpDown = 2, P2JumpUp = 3,
    TpsChange = 4, Death = 5, SetPhysics = 6, Reserved = 7,
    P1LeftDown = 8, P1LeftUp = 9, P1RightDown = 10, P1RightUp = 11,
    P2LeftDown = 12, P2LeftUp = 13, P2RightDown = 14, P2RightUp = 15,
};

gdr::Error mkErr(gdr::ErrorCode c, std::string m) {
    gdr::Error e; e.code = c; e.message = std::move(m); return e;
}

uint8_t toHydroType(gdr::Input const& in) {
    // button: 1 jump, 2 left, 3 right
    bool down = in.down;
    if (in.button <= 1) {
        if (in.player2) return static_cast<uint8_t>(down ? HInput::P2JumpDown : HInput::P2JumpUp);
        return static_cast<uint8_t>(down ? HInput::P1JumpDown : HInput::P1JumpUp);
    }
    if (in.button == 2) {
        if (in.player2) return static_cast<uint8_t>(down ? HInput::P2LeftDown : HInput::P2LeftUp);
        return static_cast<uint8_t>(down ? HInput::P1LeftDown : HInput::P1LeftUp);
    }
    if (in.player2) return static_cast<uint8_t>(down ? HInput::P2RightDown : HInput::P2RightUp);
    return static_cast<uint8_t>(down ? HInput::P1RightDown : HInput::P1RightUp);
}

bool fromHydroType(uint8_t t, gdr::Input& out) {
    out = {};
    switch (static_cast<HInput>(t)) {
    case HInput::P1JumpDown: out.button = 1; out.down = true; break;
    case HInput::P1JumpUp: out.button = 1; out.down = false; break;
    case HInput::P2JumpDown: out.button = 1; out.down = true; out.player2 = true; break;
    case HInput::P2JumpUp: out.button = 1; out.down = false; out.player2 = true; break;
    case HInput::P1LeftDown: out.button = 2; out.down = true; break;
    case HInput::P1LeftUp: out.button = 2; out.down = false; break;
    case HInput::P2LeftDown: out.button = 2; out.down = true; out.player2 = true; break;
    case HInput::P2LeftUp: out.button = 2; out.down = false; out.player2 = true; break;
    case HInput::P1RightDown: out.button = 3; out.down = true; break;
    case HInput::P1RightUp: out.button = 3; out.down = false; break;
    case HInput::P2RightDown: out.button = 3; out.down = true; out.player2 = true; break;
    case HInput::P2RightUp: out.button = 3; out.down = false; out.player2 = true; break;
    default: return false; // TPS/death/physics skipped in gdr mapping
    }
    return true;
}

class HydroCodec final : public ICodec {
public:
    FormatDescriptor const& descriptor() const override {
        static FormatDescriptor d = [] {
            FormatDescriptor x;
            x.id = "hydro";
            x.displayName = "Hydro (H2OGMD)";
            x.extensions = {".hydro", ".h2o"};
            x.canWrite = true;
            x.readCaps.twoPlayer = true;
            x.readCaps.platformer = true;
            x.readCaps.rngSeed = true;
            x.readCaps.author = true;
            x.readCaps.levelMeta = true;
            x.writeCaps = x.readCaps;
            return x;
        }();
        return d;
    }

    Confidence sniff(std::span<const uint8_t> bytes) const override {
        static uint8_t const mag[6] = {0x48,0x32,0x4F,0x47,0x4D,0x44}; // H2OGMD
        if (bytes.size() < 6) return Confidence::None;
        return std::equal(mag, mag + 6, bytes.begin()) ? Confidence::Strong : Confidence::None;
    }

    gdr::Result<ReadOutcome> read(std::span<const uint8_t> bytes, Limits const& limits) const override {
        if (bytes.size() > limits.maxFileBytes)
            return mkErr(gdr::ErrorCode::LimitExceeded, "hydro: file too large");
        if (sniff(bytes) == Confidence::None)
            return mkErr(gdr::ErrorCode::UnknownFormat, "hydro: bad magic");

        bitio::BitReader r(bytes);
        for (int i = 0; i < 6; ++i) (void)r.readU8();
        uint16_t maj = r.readU16(), min = r.readU16(), pat = r.readU16();
        if (!r.ok()) return mkErr(gdr::ErrorCode::Truncated, "hydro: truncated header");
        if (!(maj == 1 && min == 1 && pat == 1)) {
            // accept 1.1.x
            if (maj != 1 || min != 1)
                return mkErr(gdr::ErrorCode::UnsupportedVersion, "hydro: unsupported version");
        }
        uint32_t crcExpect = r.readU32();
        std::string name = r.readString();
        std::string author = r.readString();
        std::string desc = r.readString();
        uint32_t gameVer = r.readU32();
        std::string botName = r.readString();
        uint16_t bm = r.readU16(), bn = r.readU16(), bp = r.readU16();
        std::string botNote = r.readString();
        std::string levelName = r.readString();
        uint32_t levelId = r.readU32();
        uint64_t replayTime = r.readU64();
        uint64_t totalFrames = r.readU64();
        uint32_t deathCount = r.readU32();
        uint32_t p1c = r.readU32(), p2c = r.readU32();
        uint16_t bitmask = r.readU16();
        if (!r.ok()) return mkErr(gdr::ErrorCode::Truncated, "hydro: truncated meta");

        // Macro body starts at current bit position — must be byte aligned in reference writer
        size_t bodyBit = r.bitPos();
        if (bodyBit % 8 != 0)
            return mkErr(gdr::ErrorCode::Corrupt, "hydro: body not byte-aligned");
        size_t bodyOff = bodyBit / 8;
        auto body = bytes.subspan(bodyOff);
        if (bitio::crc32(body) != crcExpect)
            return mkErr(gdr::ErrorCode::ChecksumMismatch, "hydro: CRC32 mismatch");

        bitio::BitReader br(body);
        uint32_t nSeeds = br.readU32();
        if (nSeeds > 100000) return mkErr(gdr::ErrorCode::LimitExceeded, "hydro: too many seeds");
        std::vector<int32_t> seeds;
        seeds.reserve(nSeeds);
        for (uint32_t i = 0; i < nSeeds; ++i) seeds.push_back(br.readI32());

        uint32_t nTps = br.readU32();
        if (nTps > 100000) return mkErr(gdr::ErrorCode::LimitExceeded, "hydro: too many tps");
        std::vector<double> tps;
        for (uint32_t i = 0; i < nTps; ++i) tps.push_back(br.readF64());

        uint8_t deltaSize = static_cast<uint8_t>((((bitmask & 0x1C00) >> 10) + 1) << 2);
        if (deltaSize < 4 || deltaSize > 32)
            return mkErr(gdr::ErrorCode::Corrupt, "hydro: bad delta size");
        uint8_t inputSize = static_cast<uint8_t>(((bitmask & 0x0200) >> 9) + 3);

        uint32_t nIn = br.readU32();
        if (nIn > limits.maxInputs)
            return mkErr(gdr::ErrorCode::LimitExceeded, "hydro: too many inputs");

        gdr::Replay rep;
        rep.author = author.empty() ? "N/A" : author;
        rep.description = desc;
        rep.bot.name = botName.empty() ? "Hydro" : botName;
        rep.bot.version = std::to_string(bm) + "." + std::to_string(bn) + "." + std::to_string(bp);
        if (!botNote.empty()) rep.bot.version += "-" + botNote;
        rep.level.id = levelId;
        rep.level.name = levelName.empty() ? name : levelName;
        rep.gameVersion = static_cast<int>(gameVer);
        rep.framerate = tps.empty() ? 240.0 : tps.front();
        if (!seeds.empty()) rep.seed = seeds.front();
        rep.platformer = (bitmask & 0x0200) != 0;
        rep.lastRecordedFrame = static_cast<uint32_t>(totalFrames);
        (void)replayTime; (void)deathCount; (void)p1c; (void)p2c;

        uint64_t frame = 0;
        for (uint32_t i = 0; i < nIn; ++i) {
            uint32_t delta = static_cast<uint32_t>(br.readBits(deltaSize));
            uint8_t action = static_cast<uint8_t>(br.readBits(inputSize));
            if (!br.ok()) return mkErr(gdr::ErrorCode::Truncated, "hydro: truncated inputs");
            frame += delta;
            gdr::Input gin;
            if (fromHydroType(action, gin)) {
                gin.frame = frame;
                rep.inputs.push_back(gin);
            }
        }

        ReadOutcome out;
        out.replay = std::move(rep);
        out.report.add("Inputs", FieldFate::Preserved, out.replay.inputs.size());
        out.report.add("RngSeed", seeds.empty() ? FieldFate::Dropped : FieldFate::Preserved);
        out.report.summary = "hydro decode";
        return out;
    }

    gdr::Result<WriteOutcome> write(gdr::Replay const& replay, WriteOptions const&) const override {
        // Build macro body
        bitio::BitWriter body;
        // seeds
        if (replay.seed != 0) {
            body.writeU32(1);
            body.writeI32(replay.seed);
        } else {
            body.writeU32(0);
        }
        // tps
        body.writeU32(1);
        body.writeF64(replay.framerate > 0 ? replay.framerate : 240.0);

        // deltas
        uint32_t maxDelta = 0;
        std::vector<std::pair<uint32_t, uint8_t>> deltas;
        uint64_t cur = 0;
        auto inputs = replay.inputs;
        std::sort(inputs.begin(), inputs.end(), [](auto const& a, auto const& b) {
            if (a.frame != b.frame) return a.frame < b.frame;
            if (a.player2 != b.player2) return !a.player2;
            return a.button < b.button;
        });
        for (auto const& in : inputs) {
            uint32_t d = static_cast<uint32_t>(in.frame >= cur ? in.frame - cur : 0);
            maxDelta = std::max(maxDelta, d);
            deltas.emplace_back(d, toHydroType(in));
            cur = in.frame;
        }
        uint8_t deltaSize = 4;
        while (deltaSize < 32 && (1ull << deltaSize) <= maxDelta)
            deltaSize = static_cast<uint8_t>(deltaSize + 4);
        if (deltaSize < 4) deltaSize = 4;

        uint16_t bitmask = 0;
        if (replay.platformer) bitmask |= 0x0200;
        // encode delta size in bitmask bits 10-12 as ((size/4)-1)
        uint8_t sizeCode = static_cast<uint8_t>((deltaSize >> 2) - 1);
        bitmask = static_cast<uint16_t>((bitmask & ~0x1C00) | ((sizeCode & 7) << 10));

        uint8_t inputSize = static_cast<uint8_t>(((bitmask & 0x0200) >> 9) + 3);
        body.writeU32(static_cast<uint32_t>(deltas.size()));
        for (auto const& [d, a] : deltas) {
            body.writeBits(d, deltaSize);
            body.writeBits(a, inputSize);
        }

        auto bodyBytes = body.take();
        uint32_t crc = bitio::crc32(bodyBytes);

        bitio::BitWriter hdr;
        // magic
        for (uint8_t b : {0x48,0x32,0x4F,0x47,0x4D,0x44}) hdr.writeU8(b);
        hdr.writeU16(1); hdr.writeU16(1); hdr.writeU16(1);
        hdr.writeU32(crc);
        hdr.writeString(replay.level.name.empty() ? "macro" : replay.level.name);
        hdr.writeString(replay.author);
        hdr.writeString(replay.description);
        hdr.writeU32(static_cast<uint32_t>(replay.gameVersion > 0 ? replay.gameVersion : 22074));
        hdr.writeString(replay.bot.name.empty() ? "White Bot" : replay.bot.name);
        hdr.writeU16(4); hdr.writeU16(0); hdr.writeU16(0);
        hdr.writeString("");
        hdr.writeString(replay.level.name);
        hdr.writeU32(replay.level.id);
        hdr.writeU64(0);
        hdr.writeU64(replay.lastRecordedFrame ? replay.lastRecordedFrame
                     : (replay.inputs.empty() ? 0 : replay.inputs.back().frame));
        hdr.writeU32(static_cast<uint32_t>(replay.deaths.size()));
        uint32_t p1 = 0, p2 = 0;
        for (auto const& in : replay.inputs) (in.player2 ? p2 : p1)++;
        hdr.writeU32(p1); hdr.writeU32(p2);
        hdr.writeU16(bitmask);

        auto outBytes = hdr.take();
        outBytes.insert(outBytes.end(), bodyBytes.begin(), bodyBytes.end());

        WriteOutcome out;
        out.bytes = std::move(outBytes);
        out.report.add("Inputs", FieldFate::Preserved, replay.inputs.size());
        out.report.summary = "hydro encode";
        return out;
    }

    gdr::Result<gdr::Unit> validate(std::span<const uint8_t> bytes, Limits const& limits) const override {
        auto r = read(bytes, limits);
        if (!r) return r.error();
        return gdr::Unit{};
    }
};

} // namespace

std::unique_ptr<ICodec> makeHydroCodec() {
    return std::make_unique<HydroCodec>();
}

} // namespace wb::v4
