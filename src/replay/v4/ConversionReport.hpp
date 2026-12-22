#pragma once

// M2: structured conversion fidelity report (White Bot V4).

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace wb::v4 {

enum class FieldFate : std::uint8_t {
    Preserved = 0,
    Approximated,
    Dropped,
    NotRepresentable,
};

enum class ConversionLevel : std::uint8_t {
    Exact = 0,
    Approximate,
    Lossy,
    Rejected,
};

struct FieldReport {
    std::string capability; // e.g. "SubTick", "RngSeed", "FrameFixes"
    FieldFate fate = FieldFate::Preserved;
    std::uint64_t count = 0;
    std::string reason;
};

struct ConversionReport {
    ConversionLevel level = ConversionLevel::Exact;
    std::vector<FieldReport> fields;
    std::string summary;

    void add(std::string capability, FieldFate fate, std::uint64_t count = 0,
             std::string reason = {}) {
        fields.push_back(FieldReport{std::move(capability), fate, count, std::move(reason)});
        if (fate == FieldFate::Dropped || fate == FieldFate::NotRepresentable) {
            if (level == ConversionLevel::Exact)
                level = ConversionLevel::Lossy;
        } else if (fate == FieldFate::Approximated) {
            if (level == ConversionLevel::Exact)
                level = ConversionLevel::Approximate;
        }
    }

    [[nodiscard]] bool isExact() const noexcept {
        return level == ConversionLevel::Exact;
    }
};

[[nodiscard]] inline std::string_view fieldFateName(FieldFate f) noexcept {
    switch (f) {
    case FieldFate::Preserved: return "Preserved";
    case FieldFate::Approximated: return "Approximated";
    case FieldFate::Dropped: return "Dropped";
    case FieldFate::NotRepresentable: return "NotRepresentable";
    }
    return "?";
}

[[nodiscard]] inline std::string_view conversionLevelName(ConversionLevel l) noexcept {
    switch (l) {
    case ConversionLevel::Exact: return "Exact";
    case ConversionLevel::Approximate: return "Approximate";
    case ConversionLevel::Lossy: return "Lossy";
    case ConversionLevel::Rejected: return "Rejected";
    }
    return "?";
}

} // namespace wb::v4
