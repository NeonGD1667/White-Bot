#include "FormatRegistry.hpp"
#include "HydroCodec.hpp"
#include "OxyCodec.hpp"

#include <algorithm>
#include <memory>
#include <utility>

namespace wb::v4 {

namespace {

gdr::Error err(gdr::ErrorCode code, gdr::Format fmt, std::string msg) {
    gdr::Error e;
    e.code = code;
    e.format = fmt;
    e.message = std::move(msg);
    return e;
}

CapabilitySet capsCommonRead() {
    CapabilitySet c;
    c.twoPlayer = true;
    c.platformer = true;
    c.rngSeed = true;
    c.levelMeta = true;
    c.author = true;
    c.extensions = true;
    c.frameFixes = true;
    c.deaths = true;
    return c;
}

class GdrBackedCodec final : public ICodec {
public:
    explicit GdrBackedCodec(FormatDescriptor desc) : m_desc(std::move(desc)) {}

    FormatDescriptor const& descriptor() const override { return m_desc; }

    Confidence sniff(std::span<const std::uint8_t> bytes) const override {
        if (bytes.empty())
            return Confidence::None;
        auto det = gdr::detectFormat(bytes);
        if (det.format != m_desc.gdrFormat)
            return Confidence::None;
        using DC = gdr::Detection::Confidence;
        if (det.confidence == DC::Structure)
            return Confidence::Strong;
        if (det.confidence == DC::MagicOnly)
            return Confidence::Weak;
        return Confidence::None;
    }

    gdr::Result<ReadOutcome> read(std::span<const std::uint8_t> bytes,
                                  Limits const& limits) const override {
        if (bytes.size() > limits.maxFileBytes) {
            return err(gdr::ErrorCode::LimitExceeded, m_desc.gdrFormat, "file exceeds maxFileBytes");
        }
        gdr::ImportOptions opt;
        opt.format = m_desc.gdrFormat;
        auto r = gdr::importReplay(bytes, opt);
        if (!r)
            return r.error();
        if (r.value().inputs.size() > limits.maxInputs ||
            r.value().frameFixes.size() > limits.maxFrameFixes) {
            return err(gdr::ErrorCode::LimitExceeded, m_desc.gdrFormat, "too many inputs or frame fixes");
        }
        ReadOutcome out;
        out.replay = std::move(r.value());
        out.report.add("Inputs", FieldFate::Preserved, out.replay.inputs.size());
        out.report.add("FrameFixes", FieldFate::Preserved, out.replay.frameFixes.size());
        out.report.add("RngSeed", FieldFate::Preserved);
        out.report.summary = "read via gdr";
        return out;
    }

    gdr::Result<WriteOutcome> write(gdr::Replay const& replay,
                                    WriteOptions const& opt) const override {
        if (!m_desc.canWrite) {
            return err(gdr::ErrorCode::UnsupportedFeature, m_desc.gdrFormat, "codec is read-only");
        }
        gdr::ExportOptions eo;
        eo.format = m_desc.gdrFormat;
        eo.lossPolicy = opt.allowLossy ? gdr::LossPolicy::ReportAndDrop : gdr::LossPolicy::Error;
        auto b = gdr::exportReplay(replay, eo);
        if (!b)
            return b.error();
        WriteOutcome out;
        out.bytes = std::move(b.value());
        out.report.add("Inputs", FieldFate::Preserved, replay.inputs.size());
        out.report.summary = "write via gdr";
        return out;
    }

    gdr::Result<gdr::Unit> validate(std::span<const std::uint8_t> bytes,
                                    Limits const& limits) const override {
        auto r = read(bytes, limits);
        if (!r)
            return r.error();
        return gdr::Unit{};
    }

private:
    FormatDescriptor m_desc;
};

FormatDescriptor makeDesc(std::string id, std::string name, std::vector<std::string> ext,
                          gdr::Format fmt, bool canWrite) {
    FormatDescriptor d;
    d.id = std::move(id);
    d.displayName = std::move(name);
    d.extensions = std::move(ext);
    d.gdrFormat = fmt;
    d.canWrite = canWrite;
    d.readCaps = capsCommonRead();
    d.writeCaps = canWrite ? capsCommonRead() : CapabilitySet{};
    return d;
}

} // namespace

void FormatRegistry::add(std::unique_ptr<ICodec> codec) {
    if (codec)
        m_codecs.push_back(std::move(codec));
}

ICodec const* FormatRegistry::findById(std::string_view id) const {
    for (auto const& c : m_codecs)
        if (c->descriptor().id == id)
            return c.get();
    return nullptr;
}

ICodec const* FormatRegistry::findByExtension(std::string_view ext) const {
    for (auto const& c : m_codecs) {
        for (auto const& e : c->descriptor().extensions) {
            if (e == ext)
                return c.get();
        }
    }
    return nullptr;
}

gdr::Result<ICodec const*> FormatRegistry::detect(std::span<const std::uint8_t> bytes) const {
    ICodec const* strong = nullptr;
    ICodec const* weak = nullptr;
    int strongCount = 0;
    for (auto const& c : m_codecs) {
        auto conf = c->sniff(bytes);
        if (conf == Confidence::Strong) {
            ++strongCount;
            strong = c.get();
        } else if (conf == Confidence::Weak && !weak) {
            weak = c.get();
        }
    }
    if (strongCount > 1) {
        gdr::Error e;
        e.code = gdr::ErrorCode::Corrupt;
        e.message = "multiple codecs reported Strong sniff (ambiguous)";
        return e;
    }
    if (strong)
        return strong;
    if (weak)
        return weak;
    gdr::Error e;
    e.code = gdr::ErrorCode::UnknownFormat;
    e.message = "no codec matched";
    return e;
}

std::vector<FormatDescriptor> FormatRegistry::list() const {
    std::vector<FormatDescriptor> out;
    out.reserve(m_codecs.size());
    for (auto const& c : m_codecs)
        out.push_back(c->descriptor());
    return out;
}

void registerBuiltinFormats(FormatRegistry& reg) {
    reg.add(std::make_unique<GdrBackedCodec>(makeDesc(
        "wbr", "White Bot Replay (WBR)", {".wbr"}, gdr::Format::Wbr, true)));
    reg.add(std::make_unique<GdrBackedCodec>(makeDesc(
        "gdr2", "GDR2", {".gdr2"}, gdr::Format::Gdr2, true)));
    reg.add(std::make_unique<GdrBackedCodec>(makeDesc(
        "gdr1-msgpack", "GDR1 MessagePack", {".gdr"}, gdr::Format::Gdr1MsgPack, true)));
    reg.add(std::make_unique<GdrBackedCodec>(makeDesc(
        "gdr1-json", "GDR1 JSON", {".gdr.json"}, gdr::Format::Gdr1Json, true)));
}

void registerExperimentalFormats(FormatRegistry& reg) {
    reg.add(makeHydroCodec());
    reg.add(makeOxyCodec());
}

gdr::Result<WriteOutcome> convert(gdr::Replay const& in, ICodec const& dest, WriteOptions opt) {
    auto w = dest.write(in, opt);
    if (!w)
        return w.error();
    if (!opt.allowLossy && w.value().report.level == ConversionLevel::Lossy) {
        gdr::Error e;
        e.code = gdr::ErrorCode::LossyConversion;
        e.format = dest.descriptor().gdrFormat;
        e.message = "lossy conversion rejected (allowLossy=false)";
        return e;
    }
    return w;
}

} // namespace wb::v4
