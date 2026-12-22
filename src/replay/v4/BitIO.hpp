#pragma once
// MSB-first bit packer/reader + CRC32 (poly 0xEDB88320) for Hydro/Oxy clean-room codecs.
#include <cstdint>
#include <cstring>
#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace wb::v4::bitio {

inline uint32_t crc32(std::span<const uint8_t> data) {
    static uint32_t table[256];
    static bool init = false;
    if (!init) {
        for (uint32_t i = 0; i < 256; ++i) {
            uint32_t c = i;
            for (int j = 0; j < 8; ++j)
                c = (c & 1) ? (c >> 1) ^ 0xEDB88320u : (c >> 1);
            table[i] = c;
        }
        init = true;
    }
    uint32_t crc = 0xFFFFFFFFu;
    for (uint8_t b : data)
        crc = (crc >> 8) ^ table[(crc ^ b) & 0xFFu];
    return crc ^ 0xFFFFFFFFu;
}

class BitWriter {
public:
    void writeBits(uint64_t value, size_t bitCount) {
        for (size_t i = 0; i < bitCount; ++i) {
            ensureByte();
            size_t shift = bitCount - 1 - i;
            uint8_t bit = static_cast<uint8_t>((value >> shift) & 1ull);
            buffer_.back() |= static_cast<uint8_t>(bit << (7 - bitPos_));
            ++bitPos_;
        }
    }
    void writeU8(uint8_t v) { writeBits(v, 8); }
    void writeU16(uint16_t v) { writeBits(v, 16); }
    void writeU32(uint32_t v) { writeBits(v, 32); }
    void writeU64(uint64_t v) { writeBits(v, 64); }
    void writeI32(int32_t v) { writeBits(static_cast<uint32_t>(v), 32); }
    void writeF64(double v) {
        uint64_t bits = 0;
        static_assert(sizeof(double) == 8);
        std::memcpy(&bits, &v, 8);
        writeBits(bits, 64);
    }
    void writeString(std::string_view s) {
        for (unsigned char ch : s)
            writeBits(ch, 8);
        writeBits(0, 8);
    }
    std::vector<uint8_t> const& data() const { return buffer_; }
    std::vector<uint8_t> take() { return std::move(buffer_); }

private:
    std::vector<uint8_t> buffer_;
    uint8_t bitPos_ = 0;
    void ensureByte() {
        if (buffer_.empty() || bitPos_ == 8) {
            buffer_.push_back(0);
            bitPos_ = 0;
        }
    }
};

class BitReader {
public:
    explicit BitReader(std::span<const uint8_t> data) : data_(data) {}

    bool ok() const { return !fail_; }
    size_t bitPos() const { return bitPos_; }

    uint64_t readBits(size_t count) {
        uint64_t value = 0;
        for (size_t i = 0; i < count; ++i) {
            size_t byteIndex = (bitPos_ + i) / 8;
            if (byteIndex >= data_.size()) {
                fail_ = true;
                return 0;
            }
            size_t bitIndex = 7 - ((bitPos_ + i) % 8);
            uint8_t bit = (data_[byteIndex] >> bitIndex) & 1;
            value = (value << 1) | bit;
        }
        bitPos_ += count;
        return value;
    }
    uint8_t readU8() { return static_cast<uint8_t>(readBits(8)); }
    uint16_t readU16() { return static_cast<uint16_t>(readBits(16)); }
    uint32_t readU32() { return static_cast<uint32_t>(readBits(32)); }
    uint64_t readU64() { return readBits(64); }
    int32_t readI32() { return static_cast<int32_t>(readU32()); }
    double readF64() {
        uint64_t raw = readBits(64);
        double d = 0;
        std::memcpy(&d, &raw, 8);
        return d;
    }
    std::string readString(size_t maxLen = 1 << 20) {
        std::string s;
        for (size_t i = 0; i < maxLen; ++i) {
            char c = static_cast<char>(readBits(8));
            if (!ok())
                return {};
            if (c == '\0')
                return s;
            s.push_back(c);
        }
        fail_ = true;
        return {};
    }

private:
    std::span<const uint8_t> data_;
    size_t bitPos_ = 0;
    bool fail_ = false;
};

// vu128 unsigned (Oxy) — see https://john-millikin.com/vu128-efficient-variable-length-integers
inline void writeVu128(BitWriter& w, uint64_t v) {
    // Encode as little-endian 7-bit groups with continuation in high bit of each byte,
    // written as whole bytes via writeU8 for simplicity (byte-aligned section).
    // Spec uses bit stream; we keep byte-aligned vu128 in compressed-off Oxy body after header.
    while (v >= 0x80) {
        w.writeU8(static_cast<uint8_t>((v & 0x7f) | 0x80));
        v >>= 7;
    }
    w.writeU8(static_cast<uint8_t>(v & 0x7f));
}

// Little-endian 7-bit groups; at most 10 bytes for uint64_t.
// Byte 10 (index 9) may only carry the final bit and must not continue.
inline bool readVu128(BitReader& r, uint64_t& out, size_t maxBytes = 10) {
    out = 0;
    if (maxBytes == 0 || maxBytes > 10)
        maxBytes = 10;
    for (size_t i = 0; i < maxBytes; ++i) {
        uint8_t b = r.readU8();
        if (!r.ok())
            return false;
        if (i >= 9) {
            // Only bit 0 of the payload may be set; continuation bit must be clear.
            if ((b & 0xFEu) != 0)
                return false;
            out |= static_cast<uint64_t>(b & 0x01u) << 63;
            return true;
        }
        out |= static_cast<uint64_t>(b & 0x7fu) << (7 * i);
        if ((b & 0x80u) == 0)
            return true;
    }
    return false; // unterminated / too many continuation bytes
}

} // namespace wb::v4::bitio
