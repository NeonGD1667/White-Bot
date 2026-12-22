#pragma once

// White Bot M0 — safe numeric parsing for untrusted input (files, network, UI, level strings).
// Does not throw. Prefer these over std::stoi/stof/stoull on external data.

#include <cctype>
#include <cerrno>
#include <charconv>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>

namespace wb {

inline std::string_view trimView(std::string_view s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.front())))
        s.remove_prefix(1);
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back())))
        s.remove_suffix(1);
    return s;
}

template <typename T>
inline std::optional<T> parseInt(std::string_view s, T minV, T maxV) {
    static_assert(std::is_integral_v<T>);
    s = trimView(s);
    if (s.empty())
        return std::nullopt;

    T value{};
    auto* first = s.data();
    auto* last = s.data() + s.size();
    auto res = std::from_chars(first, last, value, 10);
    if (res.ec != std::errc{} || res.ptr != last)
        return std::nullopt;
    if (value < minV || value > maxV)
        return std::nullopt;
    return value;
}

inline std::optional<int> parseInt(std::string_view s) {
    return parseInt<int>(s, INT_MIN, INT_MAX);
}

inline std::optional<int> parseInt(std::string_view s, int minV, int maxV) {
    return parseInt<int>(s, minV, maxV);
}

inline std::optional<unsigned long long> parseUll(std::string_view s, int base = 0) {
    s = trimView(s);
    if (s.empty())
        return std::nullopt;

    // from_chars does not support base 0 auto-detect; handle common cases.
    int useBase = base;
    if (useBase == 0) {
        if (s.size() >= 2 && s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
            useBase = 16;
            s.remove_prefix(2);
        } else if (s.size() >= 2 && s[0] == '0' && (s[1] == 'b' || s[1] == 'B')) {
            useBase = 2;
            s.remove_prefix(2);
        } else {
            useBase = 10;
        }
    }
    if (s.empty())
        return std::nullopt;

    unsigned long long value = 0;
    auto res = std::from_chars(s.data(), s.data() + s.size(), value, useBase);
    if (res.ec != std::errc{} || res.ptr != s.data() + s.size())
        return std::nullopt;
    return value;
}

inline std::optional<float> parseFloat(std::string_view s) {
    s = trimView(s);
    if (s.empty())
        return std::nullopt;

    // Prefer from_chars when available for float; fall back carefully.
#if defined(__cpp_lib_to_chars) || defined(_MSC_VER) || defined(__GNUC__)
    float value = 0.f;
    auto res = std::from_chars(s.data(), s.data() + s.size(), value);
    if (res.ec != std::errc{} || res.ptr != s.data() + s.size()) {
        // Some libstdc++ lack float from_chars — use strtof with full consumption check.
        errno = 0;
        char* end = nullptr;
        std::string tmp(s);
        float v = std::strtof(tmp.c_str(), &end);
        if (end == tmp.c_str() || end != tmp.c_str() + tmp.size() || errno == ERANGE)
            return std::nullopt;
        if (!std::isfinite(v))
            return std::nullopt;
        return v;
    }
    if (!std::isfinite(value))
        return std::nullopt;
    return value;
#else
    errno = 0;
    char* end = nullptr;
    std::string tmp(s);
    float v = std::strtof(tmp.c_str(), &end);
    if (end == tmp.c_str() || end != tmp.c_str() + tmp.size() || errno == ERANGE)
        return std::nullopt;
    if (!std::isfinite(v))
        return std::nullopt;
    return v;
#endif
}

inline std::optional<double> parseDouble(std::string_view s) {
    s = trimView(s);
    if (s.empty())
        return std::nullopt;
    errno = 0;
    char* end = nullptr;
    std::string tmp(s);
    double v = std::strtod(tmp.c_str(), &end);
    if (end == tmp.c_str() || end != tmp.c_str() + tmp.size() || errno == ERANGE)
        return std::nullopt;
    if (!std::isfinite(v))
        return std::nullopt;
    return v;
}

/// Default import size ceiling aligned with GDR Limits::maxFileBytes when available.
inline constexpr std::size_t kDefaultMaxMacroFileBytes = 64u * 1024u * 1024u; // 64 MiB

} // namespace wb
