#pragma once

// M2: Format registry + capability model for White Bot V4.
// Codecs are registered explicitly (no static-init). Detection prefers Strong sniff.
//
// QĐ-1 (default until user overrides): time is integer tick at baseTps + optional
//   sub-tick fixed-point Q0.32 (stored in gdr via frame index at framerate).
// QĐ-2 (default): keep existing WBR as writable native; WBR2 reserved id for future.

#include "../gdr.hpp"
#include "ConversionReport.hpp"

#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wb::v4 {

enum class Confidence : std::uint8_t { None = 0, Weak, Strong };

struct VersionRange {
    int minMajor = 0, minMinor = 0;
    int maxMajor = 999, maxMinor = 999;
};

struct CapabilitySet {
    bool subTick = false;
    bool tpsEvents = false;
    bool checkpoints = false;
    bool snapshots = false;
    bool deaths = false;
    bool twoPlayer = false;
    bool platformer = false;
    bool rngSeed = false;
    bool rngPerAttempt = false;
    bool levelMeta = false;
    bool author = false;
    bool extensions = false;
    bool frameFixes = false;
};

struct FormatDescriptor {
    std::string id;          // "gdr2", "wbr", "gdr1-json", ...
    std::string displayName;
    std::vector<std::string> extensions; // including dot
    VersionRange readable{};
    VersionRange writable{};
    CapabilitySet readCaps{};
    CapabilitySet writeCaps{};
    bool canWrite = false;
    gdr::Format gdrFormat = gdr::Format::Unknown; // mapped codec, if any
};

struct Limits {
    std::size_t maxFileBytes = 64u * 1024u * 1024u;
    std::size_t maxInputs = 5'000'000;
    std::size_t maxFrameFixes = 5'000'000;
};

struct ReadOutcome {
    gdr::Replay replay;
    ConversionReport report; // identity read → mostly Preserved
};

struct WriteOutcome {
    std::vector<std::uint8_t> bytes;
    ConversionReport report;
};

struct WriteOptions {
    bool allowLossy = false;
};

class ICodec {
public:
    virtual ~ICodec() = default;
    virtual FormatDescriptor const& descriptor() const = 0;
    virtual Confidence sniff(std::span<const std::uint8_t> bytes) const = 0;
    virtual gdr::Result<ReadOutcome> read(std::span<const std::uint8_t> bytes,
                                          Limits const& limits) const = 0;
    virtual gdr::Result<WriteOutcome> write(gdr::Replay const& replay,
                                            WriteOptions const& opt) const = 0;
    virtual gdr::Result<gdr::Unit> validate(std::span<const std::uint8_t> bytes,
                                       Limits const& limits) const = 0;
};

class FormatRegistry {
public:
    void add(std::unique_ptr<ICodec> codec);
    [[nodiscard]] std::size_t size() const noexcept { return m_codecs.size(); }
    [[nodiscard]] ICodec const* findById(std::string_view id) const;
    [[nodiscard]] ICodec const* findByExtension(std::string_view ext) const;

    /// Sniff all codecs; exactly one Strong → that codec; multiple Strong → error; else best Weak.
    [[nodiscard]] gdr::Result<ICodec const*> detect(std::span<const std::uint8_t> bytes) const;

    [[nodiscard]] std::vector<FormatDescriptor> list() const;

private:
    std::vector<std::unique_ptr<ICodec>> m_codecs;
};

/// Register GDR1/GDR2/WBR codecs backed by existing gdr:: library (explicit, not static-init).
void registerBuiltinFormats(FormatRegistry& reg);
void registerExperimentalFormats(FormatRegistry& reg);

/// Convert between formats with default reject-on-timing-loss unless allowLossy.
gdr::Result<WriteOutcome> convert(gdr::Replay const& in, ICodec const& dest, WriteOptions opt);

} // namespace wb::v4
