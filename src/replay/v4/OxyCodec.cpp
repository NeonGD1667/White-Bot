#include "OxyCodec.hpp"
#include "BitIO.hpp"

#include <algorithm>
#include <array>
#include <cstdint>
#include <climits>
#include <vector>
#include <cmath>
#ifdef WB_HAVE_LZMA
#include <lzma.h>
#endif

namespace wb::v4 {
namespace {

// 22 input groups order from Oxy README
enum class OxyGroup : int {
    P1JumpClick = 0, P1JumpRel, P2JumpClick, P2JumpRel,
    TpsChange, Death, SetPhysics, Reserved,
    P1LeftClick, P1LeftRel, P1RightClick, P1RightRel,
    P2LeftClick, P2LeftRel, P2RightClick, P2RightRel,
    P1JumpSwift, P2JumpSwift, P1LeftSwift, P1RightSwift, P2LeftSwift, P2RightSwift,
    Count = 22
};

gdr::Error mkErr(gdr::ErrorCode c, std::string m) {
    gdr::Error e; e.code = c; e.message = std::move(m); return e;
}

int groupFor(gdr::Input const& in) {
    // Swift not emitted from gdr (would need same-frame pair)
    if (in.button <= 1) {
        if (in.player2) return in.down ? (int)OxyGroup::P2JumpClick : (int)OxyGroup::P2JumpRel;
        return in.down ? (int)OxyGroup::P1JumpClick : (int)OxyGroup::P1JumpRel;
    }
    if (in.button == 2) {
        if (in.player2) return in.down ? (int)OxyGroup::P2LeftClick : (int)OxyGroup::P2LeftRel;
        return in.down ? (int)OxyGroup::P1LeftClick : (int)OxyGroup::P1LeftRel;
    }
    if (in.player2) return in.down ? (int)OxyGroup::P2RightClick : (int)OxyGroup::P2RightRel;
    return in.down ? (int)OxyGroup::P1RightClick : (int)OxyGroup::P1RightRel;
}

bool inputFromGroup(int g, uint64_t frame, gdr::Input& out) {
    out = {};
    out.frame = frame;
    switch (static_cast<OxyGroup>(g)) {
    case OxyGroup::P1JumpClick: out.button = 1; out.down = true; break;
    case OxyGroup::P1JumpRel: out.button = 1; out.down = false; break;
    case OxyGroup::P2JumpClick: out.button = 1; out.down = true; out.player2 = true; break;
    case OxyGroup::P2JumpRel: out.button = 1; out.down = false; out.player2 = true; break;
    case OxyGroup::P1LeftClick: out.button = 2; out.down = true; break;
    case OxyGroup::P1LeftRel: out.button = 2; out.down = false; break;
    case OxyGroup::P2LeftClick: out.button = 2; out.down = true; out.player2 = true; break;
    case OxyGroup::P2LeftRel: out.button = 2; out.down = false; out.player2 = true; break;
    case OxyGroup::P1RightClick: out.button = 3; out.down = true; break;
    case OxyGroup::P1RightRel: out.button = 3; out.down = false; break;
    case OxyGroup::P2RightClick: out.button = 3; out.down = true; out.player2 = true; break;
    case OxyGroup::P2RightRel: out.button = 3; out.down = false; out.player2 = true; break;
    // swift → expand as click+rel same frame is lossy in reverse; treat as click
    case OxyGroup::P1JumpSwift: out.button = 1; out.down = true; break;
    case OxyGroup::P2JumpSwift: out.button = 1; out.down = true; out.player2 = true; break;
    case OxyGroup::P1LeftSwift: out.button = 2; out.down = true; break;
    case OxyGroup::P1RightSwift: out.button = 3; out.down = true; break;
    case OxyGroup::P2LeftSwift: out.button = 2; out.down = true; out.player2 = true; break;
    case OxyGroup::P2RightSwift: out.button = 3; out.down = true; out.player2 = true; break;
    default: return false;
    }
    return true;
}


#ifdef WB_HAVE_LZMA
// XZ/LZMA2 container around body. CRC32 of plain body is still in Oxy header.
static bool lzma2Compress(std::span<const uint8_t> in, std::vector<uint8_t>& out) {
    // Worst-case bound from liblzma docs
    size_t bound = in.size() + in.size() / 3 + 128;
    if (bound < 4096) bound = 4096;
    out.resize(bound);
    size_t outPos = 0;
    lzma_ret ret = lzma_easy_buffer_encode(
        6,                 // preset
        LZMA_CHECK_NONE,   // Oxy carries its own CRC of decompressed body
        nullptr,
        in.data(), in.size(),
        out.data(), &outPos, out.size());
    if (ret != LZMA_OK) {
        // retry with larger buffer
        out.resize(bound * 2 + 65536);
        outPos = 0;
        ret = lzma_easy_buffer_encode(
            6, LZMA_CHECK_NONE, nullptr,
            in.data(), in.size(),
            out.data(), &outPos, out.size());
        if (ret != LZMA_OK) return false;
    }
    out.resize(outPos);
    return true;
}

static bool lzma2Decompress(std::span<const uint8_t> in, std::vector<uint8_t>& out, size_t maxOut) {
    uint64_t memLimit = 128ull << 20;
    size_t cap = std::min(maxOut, std::max(in.size() * 20 + 4096, size_t(65536)));
    if (cap > maxOut) cap = maxOut;
    out.resize(cap);
    for (int attempt = 0; attempt < 4; ++attempt) {
        size_t inPos = 0, outPos = 0;
        uint64_t mem = memLimit;
        lzma_ret ret = lzma_stream_buffer_decode(
            &mem, 0, nullptr,
            in.data(), &inPos, in.size(),
            out.data(), &outPos, out.size());
        if (ret == LZMA_OK || ret == LZMA_STREAM_END) {
            out.resize(outPos);
            return true;
        }
        if (ret == LZMA_BUF_ERROR && out.size() < maxOut) {
            size_t next = std::min(maxOut, out.size() * 2);
            if (next <= out.size()) break;
            out.resize(next);
            continue;
        }
        return false;
    }
    return false;
}
#endif

class OxyCodec final : public ICodec {
public:
    FormatDescriptor const& descriptor() const override {
        static FormatDescriptor d = [] {
            FormatDescriptor x;
            x.id = "oxy";
            x.displayName = "Oxy (OXYGMD)";
            x.extensions = {".oxy"};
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
        static char const* mag = "OXYGMD";
        if (bytes.size() < 6) return Confidence::None;
        return std::equal(mag, mag + 6, reinterpret_cast<char const*>(bytes.data()))
                   ? Confidence::Strong
                   : Confidence::None;
    }

    gdr::Result<ReadOutcome> read(std::span<const uint8_t> bytes, Limits const& limits) const override {
        if (bytes.size() > limits.maxFileBytes)
            return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: file too large");
        if (sniff(bytes) == Confidence::None)
            return mkErr(gdr::ErrorCode::UnknownFormat, "oxy: bad magic");

        bitio::BitReader r(bytes);
        for (int i = 0; i < 6; ++i) (void)r.readU8();
        uint16_t maj = r.readU16(), min = r.readU16(), pat = r.readU16();
        (void)pat;
        if (maj != 1 || min != 1)
            return mkErr(gdr::ErrorCode::UnsupportedVersion, "oxy: unsupported version");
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
        uint32_t bitmask = r.readU32();
        if (!r.ok()) return mkErr(gdr::ErrorCode::Truncated, "oxy: truncated header");
        (void)replayTime; (void)deathCount; (void)p1c; (void)p2c;

        bool compressed = (bitmask & 1u) != 0;

        size_t bodyBit = r.bitPos();
        if (bodyBit % 8 != 0)
            return mkErr(gdr::ErrorCode::Corrupt, "oxy: body not byte-aligned");
        auto bodyRaw = bytes.subspan(bodyBit / 8);

        std::vector<uint8_t> bodyStorage;
        std::span<const uint8_t> body = bodyRaw;

        if (compressed) {
#ifdef WB_HAVE_LZMA
            size_t maxOut = 64u * 1024u * 1024u;
            if (limits.maxFileBytes > 0 && limits.maxFileBytes < maxOut)
                maxOut = static_cast<size_t>(limits.maxFileBytes);
            if (!lzma2Decompress(bodyRaw, bodyStorage, maxOut))
                return mkErr(gdr::ErrorCode::Corrupt, "oxy: LZMA2 decode failed");
            body = bodyStorage;
#else
            return mkErr(gdr::ErrorCode::NotImplemented,
                "oxy: LZMA2 body requires WB_HAVE_LZMA (liblzma).");
#endif
        }

        if (bitio::crc32(body) != crcExpect)
            return mkErr(gdr::ErrorCode::ChecksumMismatch, "oxy: CRC32 mismatch");

        bitio::BitReader br(body);
        // seeds
        uint32_t nSeeds = br.readU32();
        if (nSeeds > 100000) return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: seeds");
        std::vector<int32_t> seeds;
        for (uint32_t i = 0; i < nSeeds; ++i) seeds.push_back(br.readI32());
        // playerSpawn skipped count
        uint32_t nSpawn = br.readU32();
        if (nSpawn > 100000)
            return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: spawn count");
        for (uint32_t i = 0; i < nSpawn; ++i) {
            (void)br.readF64(); (void)br.readF64();
            if (!br.ok()) return mkErr(gdr::ErrorCode::Truncated, "oxy: spawn truncated");
        }
        // tps
        uint32_t nTps = br.readU32();
        if (nTps > 10000)
            return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: tps count");
        std::vector<double> tps;
        tps.reserve(nTps);
        for (uint32_t i = 0; i < nTps; ++i) {
            tps.push_back(br.readF64());
            if (!br.ok()) return mkErr(gdr::ErrorCode::Truncated, "oxy: tps truncated");
        }

        gdr::Replay rep;
        rep.author = author.empty() ? "N/A" : author;
        rep.description = desc;
        rep.bot.name = botName.empty() ? "Oxy" : botName;
        rep.bot.version = std::to_string(bm)+"."+std::to_string(bn)+"."+std::to_string(bp);
        if (!botNote.empty()) rep.bot.version += "-" + botNote;
        rep.level.id = levelId;
        rep.level.name = levelName.empty() ? name : levelName;
        rep.gameVersion = static_cast<int>(gameVer);
        rep.framerate = tps.empty() ? 240.0 : tps.front();
        if (!seeds.empty()) rep.seed = seeds.front();
        rep.platformer = (bitmask & (1u << 4)) != 0;
        rep.lastRecordedFrame = static_cast<uint32_t>(totalFrames);

        // 22 groups: each is vu128 deltas (frame deltas), length-prefixed u32
        std::vector<gdr::Input> merged;
        for (int g = 0; g < (int)OxyGroup::Count; ++g) {
            uint32_t n = br.readU32();
            if (!br.ok()) return mkErr(gdr::ErrorCode::Truncated, "oxy: group header");
            if (n > limits.maxInputs)
                return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: group too large");
            uint64_t frame = 0;
            for (uint32_t i = 0; i < n; ++i) {
                uint64_t delta = 0;
                if (!bitio::readVu128(br, delta))
                    return mkErr(gdr::ErrorCode::Truncated, "oxy: vu128");
                if (delta > UINT64_MAX - frame)
                    return mkErr(gdr::ErrorCode::Corrupt, "oxy: frame overflow");
                frame += delta;
                gdr::Input gin;
                if (inputFromGroup(g, frame, gin))
                    merged.push_back(gin);
            }
        }
        std::sort(merged.begin(), merged.end(), [](auto const& a, auto const& b) {
            if (a.frame != b.frame) return a.frame < b.frame;
            if (a.player2 != b.player2) return !a.player2;
            return a.button < b.button;
        });
        if (merged.size() > limits.maxInputs)
            return mkErr(gdr::ErrorCode::LimitExceeded, "oxy: inputs");
        rep.inputs = std::move(merged);

        ReadOutcome out;
        out.replay = std::move(rep);
        out.report.add("Inputs", FieldFate::Preserved, out.replay.inputs.size());
        // Oxy may drop multi-input same frame — mark capability
        out.report.add("SameFrameMultiInput", FieldFate::Approximated, 0,
                       "Oxy format may lose multiple inputs on one frame");
        out.report.summary = compressed ? "oxy decode (LZMA2)" : "oxy decode (uncompressed)";
        return out;
    }

    gdr::Result<WriteOutcome> write(gdr::Replay const& replay, WriteOptions const&) const override {
        // Deterministic encode: sort inputs by frame/player/button
        auto inputs = replay.inputs;
        std::sort(inputs.begin(), inputs.end(), [](auto const& a, auto const& b) {
            if (a.frame != b.frame) return a.frame < b.frame;
            if (a.player2 != b.player2) return !a.player2;
            return a.button < b.button;
        });
        std::array<std::vector<uint64_t>, (size_t)OxyGroup::Count> groups{};
        // Absolute frames per group, then convert to deltas (deterministic order)
        std::array<std::vector<uint64_t>, (size_t)OxyGroup::Count> absFrames{};
        for (auto const& in : inputs) {
            int g = groupFor(in);
            if (g >= 0 && g < (int)OxyGroup::Count)
                absFrames[(size_t)g].push_back(in.frame);
        }
        for (size_t g = 0; g < absFrames.size(); ++g) {
            uint64_t cur = 0;
            for (uint64_t f : absFrames[g]) {
                uint64_t d = f >= cur ? f - cur : 0;
                groups[g].push_back(d);
                cur = f;
            }
        }

        bitio::BitWriter body;
        if (replay.seed != 0) {
            body.writeU32(1);
            body.writeI32(replay.seed);
        } else body.writeU32(0);
        body.writeU32(0); // no spawns
        body.writeU32(1);
        body.writeF64(replay.framerate > 0 ? replay.framerate : 240.0);

        uint32_t activeBits = 0;
        for (int g = 0; g < (int)OxyGroup::Count; ++g) {
            body.writeU32(static_cast<uint32_t>(groups[(size_t)g].size()));
            for (uint64_t d : groups[(size_t)g])
                bitio::writeVu128(body, d);
            if (!groups[(size_t)g].empty())
                activeBits |= (1u << g);
        }

        auto bodyBytes = body.take();
        uint32_t crc = bitio::crc32(bodyBytes);

        // bitmask: bit0 = LZMA2 compression, bit4 platformer, bits 9.. active groups
        uint32_t bitmask = (activeBits & 0x3FFFFFu) << 9;
        if (replay.platformer) bitmask |= (1u << 4);

        uint32_t p1 = 0, p2 = 0;
        for (auto const& in : inputs) (in.player2 ? p2 : p1)++;

        std::vector<uint8_t> payload = bodyBytes;
        bool usedLzma = false;
#ifdef WB_HAVE_LZMA
        {
            std::vector<uint8_t> compressedBody;
            // Always try LZMA2 when available (Oxy interop + smaller long macros)
            if (lzma2Compress(bodyBytes, compressedBody) && !compressedBody.empty()) {
                payload = std::move(compressedBody);
                bitmask |= 1u;
                usedLzma = true;
            }
        }
#endif
        // rebuild header with final bitmask (includes compression bit if set)
        bitio::BitWriter hdr2;
        for (char c : std::string("OXYGMD")) hdr2.writeU8(static_cast<uint8_t>(c));
        hdr2.writeU16(1); hdr2.writeU16(1); hdr2.writeU16(0);
        hdr2.writeU32(crc);
        hdr2.writeString(replay.level.name.empty() ? "macro" : replay.level.name);
        hdr2.writeString(replay.author);
        hdr2.writeString(replay.description);
        hdr2.writeU32(static_cast<uint32_t>(replay.gameVersion > 0 ? replay.gameVersion : 22074));
        hdr2.writeString(replay.bot.name.empty() ? "White Bot" : replay.bot.name);
        hdr2.writeU16(4); hdr2.writeU16(0); hdr2.writeU16(0);
        hdr2.writeString("");
        hdr2.writeString(replay.level.name);
        hdr2.writeU32(replay.level.id);
        hdr2.writeU64(0);
        hdr2.writeU64(replay.lastRecordedFrame ? replay.lastRecordedFrame
                     : (inputs.empty() ? 0 : inputs.back().frame));
        hdr2.writeU32(static_cast<uint32_t>(replay.deaths.size()));
        hdr2.writeU32(p1); hdr2.writeU32(p2);
        hdr2.writeU32(bitmask);

        auto outBytes = hdr2.take();
        outBytes.insert(outBytes.end(), payload.begin(), payload.end());

        WriteOutcome out;
        out.bytes = std::move(outBytes);
        out.report.add("Inputs", FieldFate::Preserved, inputs.size());
        out.report.add("SameFrameMultiInput", FieldFate::Approximated, 0,
                       "Oxy groups may lose ordering of multiple inputs on one frame");
        out.report.summary = usedLzma ? "oxy encode (LZMA2)" : "oxy encode (uncompressed)";
        return out;
    }

    gdr::Result<gdr::Unit> validate(std::span<const uint8_t> bytes, Limits const& limits) const override {
        auto r = read(bytes, limits);
        if (!r) return r.error();
        return gdr::Unit{};
    }
};

} // namespace

std::unique_ptr<ICodec> makeOxyCodec() {
    return std::make_unique<OxyCodec>();
}

} // namespace wb::v4
