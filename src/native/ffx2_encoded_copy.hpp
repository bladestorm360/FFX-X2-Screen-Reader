#pragma once

#include <cstdint>
#include <cstring>

// Bounded walker for X-2's encoded field text. Resolution and native reads
// stay with the caller; this owns only token boundaries and output placement.
namespace ffx2copy {
constexpr unsigned KeepToken = ~0u;
constexpr unsigned FailToken = ~0u - 1u;

// Replacement strings include their trailing zero, as capture helpers do.
inline unsigned replaceWithEncoded(std::uint8_t* out, unsigned capacity,
                                   const std::uint8_t* replacement, unsigned length) {
    if (!out || !replacement || !length || length - 1 > capacity) return KeepToken;
    std::memcpy(out, replacement, length - 1);
    return length - 1;
}

enum class End { Page, String };
template<class ReadByte, class VisitToken>
unsigned copyEncoded(std::uint8_t* out, unsigned capacity, End end,
                    ReadByte&& readByte, VisitToken&& visitToken) {
    if (!out) return 0;
    for (unsigned at = 0, from = 0; at < capacity && from < capacity;) {
        if (!readByte(from, out[at])) return 0;
        const auto code = out[at];
        if (!code || (end == End::Page && code <= 2)) return at + 1;

        unsigned width = 1;
        if (code == 4 || (code >= 6 && code <= 0x2f)) {
            if (at + 1 >= capacity || from + 1 >= capacity || !readByte(from + 1, out[at + 1])) return 0;
            width = code == 4 && out[at + 1] <= 0x2f ? 3 : 2;
        }
        if (width > capacity - at || width > capacity - from ||
            (width == 3 && !readByte(from + 2, out[at + 2]))) return 0;
        from += width;

        const auto action = width == 2
            ? visitToken(code, out[at + 1], out + at, capacity - at)
            : KeepToken;
        if (action == FailToken) return 0;
        if (action != KeepToken && action > capacity - at) return 0;
        at += action == KeepToken ? width : action;
    }
    return 0;
}
} // namespace ffx2copy
