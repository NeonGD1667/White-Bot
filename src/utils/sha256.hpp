#pragma once

// Portable SHA-256 for updater package verification.

#include <array>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <string_view>

namespace wb {

class Sha256 {
public:
    static constexpr std::size_t kDigestBytes = 32;

    Sha256() noexcept { reset(); }

    void reset() noexcept;
    void update(std::span<const std::uint8_t> data) noexcept;
    void update(std::string_view s) noexcept {
        update(std::span<const std::uint8_t>(
            reinterpret_cast<const std::uint8_t*>(s.data()), s.size()));
    }
    std::array<std::uint8_t, kDigestBytes> finalize() noexcept;

    static std::string toHex(std::array<std::uint8_t, kDigestBytes> const& d);
    static std::string hashHex(std::span<const std::uint8_t> data);
    static std::string hashHex(std::string_view s) {
        return hashHex(std::span<const std::uint8_t>(
            reinterpret_cast<const std::uint8_t*>(s.data()), s.size()));
    }
    static std::optional<std::string> hashFileHex(std::string const& path);
    static std::string normalizeExpected(std::string_view expected);
    static bool equalHex(std::string_view a, std::string_view b);

private:
    std::uint64_t m_bitlen = 0;
    std::uint32_t m_state[8]{};
    std::uint8_t m_buffer[64]{};
    std::size_t m_bufferLen = 0;
    void transform(std::uint8_t const* chunk) noexcept;
};

} // namespace wb
