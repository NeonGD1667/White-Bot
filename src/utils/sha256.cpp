#include "sha256.hpp"

#include <algorithm>
#include <cctype>
#include <cstring>
#include <fstream>

namespace wb {
namespace {

constexpr std::uint32_t rotr(std::uint32_t x, std::uint32_t n) {
    return (x >> n) | (x << (32 - n));
}

constexpr std::uint32_t K[64] = {
    0x428a2f98u, 0x71374491u, 0xb5c0fbcfu, 0xe9b5dba5u, 0x3956c25bu, 0x59f111f1u, 0x923f82a4u, 0xab1c5ed5u,
    0xd807aa98u, 0x12835b01u, 0x243185beu, 0x550c7dc3u, 0x72be5d74u, 0x80deb1feu, 0x9bdc06a7u, 0xc19bf174u,
    0xe49b69c1u, 0xefbe4786u, 0x0fc19dc6u, 0x240ca1ccu, 0x2de92c6fu, 0x4a7484aau, 0x5cb0a9dcu, 0x76f988dau,
    0x983e5152u, 0xa831c66du, 0xb00327c8u, 0xbf597fc7u, 0xc6e00bf3u, 0xd5a79147u, 0x06ca6351u, 0x14292967u,
    0x27b70a85u, 0x2e1b2138u, 0x4d2c6dfcu, 0x53380d13u, 0x650a7354u, 0x766a0abbu, 0x81c2c92eu, 0x92722c85u,
    0xa2bfe8a1u, 0xa81a664bu, 0xc24b8b70u, 0xc76c51a3u, 0xd192e819u, 0xd6990624u, 0xf40e3585u, 0x106aa070u,
    0x19a4c116u, 0x1e376c08u, 0x2748774cu, 0x34b0bcb5u, 0x391c0cb3u, 0x4ed8aa4au, 0x5b9cca4fu, 0x682e6ff3u,
    0x748f82eeu, 0x78a5636fu, 0x84c87814u, 0x8cc70208u, 0x90befffau, 0xa4506cebu, 0xbef9a3f7u, 0xc67178f2u,
};

} // namespace

void Sha256::reset() noexcept {
    m_bitlen = 0;
    m_bufferLen = 0;
    m_state[0] = 0x6a09e667u;
    m_state[1] = 0xbb67ae85u;
    m_state[2] = 0x3c6ef372u;
    m_state[3] = 0xa54ff53au;
    m_state[4] = 0x510e527fu;
    m_state[5] = 0x9b05688cu;
    m_state[6] = 0x1f83d9abu;
    m_state[7] = 0x5be0cd19u;
}

void Sha256::transform(std::uint8_t const* chunk) noexcept {
    std::uint32_t w[64];
    for (int i = 0; i < 16; ++i) {
        w[i] = (std::uint32_t(chunk[i * 4]) << 24) |
               (std::uint32_t(chunk[i * 4 + 1]) << 16) |
               (std::uint32_t(chunk[i * 4 + 2]) << 8) |
               (std::uint32_t(chunk[i * 4 + 3]));
    }
    for (int i = 16; i < 64; ++i) {
        std::uint32_t s0 = rotr(w[i - 15], 7) ^ rotr(w[i - 15], 18) ^ (w[i - 15] >> 3);
        std::uint32_t s1 = rotr(w[i - 2], 17) ^ rotr(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    std::uint32_t a = m_state[0], b = m_state[1], c = m_state[2], d = m_state[3];
    std::uint32_t e = m_state[4], f = m_state[5], g = m_state[6], h = m_state[7];

    for (int i = 0; i < 64; ++i) {
        std::uint32_t S1 = rotr(e, 6) ^ rotr(e, 11) ^ rotr(e, 25);
        std::uint32_t ch = (e & f) ^ ((~e) & g);
        std::uint32_t t1 = h + S1 + ch + K[i] + w[i];
        std::uint32_t S0 = rotr(a, 2) ^ rotr(a, 13) ^ rotr(a, 22);
        std::uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        std::uint32_t t2 = S0 + maj;
        h = g;
        g = f;
        f = e;
        e = d + t1;
        d = c;
        c = b;
        b = a;
        a = t1 + t2;
    }

    m_state[0] += a;
    m_state[1] += b;
    m_state[2] += c;
    m_state[3] += d;
    m_state[4] += e;
    m_state[5] += f;
    m_state[6] += g;
    m_state[7] += h;
}

void Sha256::update(std::span<const std::uint8_t> data) noexcept {
    m_bitlen += static_cast<std::uint64_t>(data.size()) * 8;
    std::size_t off = 0;
    while (off < data.size()) {
        std::size_t take = std::min(data.size() - off, 64 - m_bufferLen);
        std::memcpy(m_buffer + m_bufferLen, data.data() + off, take);
        m_bufferLen += take;
        off += take;
        if (m_bufferLen == 64) {
            transform(m_buffer);
            m_bufferLen = 0;
        }
    }
}

std::array<std::uint8_t, Sha256::kDigestBytes> Sha256::finalize() noexcept {
    std::uint8_t pad[128];
    std::size_t padLen = 0;
    pad[padLen++] = 0x80;
    std::size_t total = m_bufferLen + 1;
    std::size_t zeros = (total <= 56) ? (56 - total) : (56 + 64 - total);
    for (std::size_t i = 0; i < zeros; ++i)
        pad[padLen++] = 0;
    std::uint64_t bl = m_bitlen;
    for (int i = 7; i >= 0; --i)
        pad[padLen++] = static_cast<std::uint8_t>((bl >> (i * 8)) & 0xff);

    update(std::span<const std::uint8_t>(pad, padLen));

    std::array<std::uint8_t, kDigestBytes> out{};
    for (int i = 0; i < 8; ++i) {
        out[i * 4] = static_cast<std::uint8_t>((m_state[i] >> 24) & 0xff);
        out[i * 4 + 1] = static_cast<std::uint8_t>((m_state[i] >> 16) & 0xff);
        out[i * 4 + 2] = static_cast<std::uint8_t>((m_state[i] >> 8) & 0xff);
        out[i * 4 + 3] = static_cast<std::uint8_t>(m_state[i] & 0xff);
    }
    reset();
    return out;
}

std::string Sha256::toHex(std::array<std::uint8_t, kDigestBytes> const& d) {
    static constexpr char kHex[] = "0123456789abcdef";
    std::string s(64, '0');
    for (std::size_t i = 0; i < 32; ++i) {
        s[i * 2] = kHex[(d[i] >> 4) & 0xf];
        s[i * 2 + 1] = kHex[d[i] & 0xf];
    }
    return s;
}

std::string Sha256::hashHex(std::span<const std::uint8_t> data) {
    Sha256 h;
    h.update(data);
    return toHex(h.finalize());
}

std::optional<std::string> Sha256::hashFileHex(std::string const& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in)
        return std::nullopt;
    Sha256 h;
    std::array<char, 1 << 16> buf{};
    while (in) {
        in.read(buf.data(), static_cast<std::streamsize>(buf.size()));
        auto n = in.gcount();
        if (n > 0) {
            h.update(std::span<const std::uint8_t>(
                reinterpret_cast<const std::uint8_t*>(buf.data()),
                static_cast<std::size_t>(n)));
        }
    }
    if (in.bad())
        return std::nullopt;
    return toHex(h.finalize());
}

std::string Sha256::normalizeExpected(std::string_view expected) {
    std::string s(expected);
    auto notSpace = [](unsigned char c) { return !std::isspace(c); };
    s.erase(s.begin(), std::find_if(s.begin(), s.end(), notSpace));
    s.erase(std::find_if(s.rbegin(), s.rend(), notSpace).base(), s.end());
    if (s.size() >= 7) {
        std::string lower = s;
        std::transform(lower.begin(), lower.end(), lower.begin(),
                       [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        if (lower.rfind("sha256:", 0) == 0)
            s = s.substr(7);
    }
    auto sp = s.find_first_of(" \t");
    if (sp != std::string::npos)
        s = s.substr(0, sp);
    std::transform(s.begin(), s.end(), s.begin(),
                   [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return s;
}

bool Sha256::equalHex(std::string_view a, std::string_view b) {
    auto na = normalizeExpected(a);
    auto nb = normalizeExpected(b);
    if (na.size() != 64 || nb.size() != 64)
        return false;
    unsigned char diff = 0;
    for (std::size_t i = 0; i < 64; ++i)
        diff |= static_cast<unsigned char>(na[i]) ^ static_cast<unsigned char>(nb[i]);
    return diff == 0;
}

} // namespace wb
