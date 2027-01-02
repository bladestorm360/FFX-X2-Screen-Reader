#pragma once
// FFX-2 game text to UTF-8. Mirrors the English path of FFX-2.exe's own
// converter (0x110760, character lookup 0x1109f0).
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ffx::ffx2text {
// Flatten line breaks and discard blank lines. Top-menu help retains its edge spaces.
std::wstring menuLine(const std::string& text,bool trimEdges=true);

// Keep the boundary supplied by the reader. Names, values and descriptions
// can all contain punctuation, so the repeat line cannot be split afterwards.
struct MenuSpeech {
    std::wstring headline,description;
    std::wstring full() const;
};

// ffx2sjistbl_us.bin is UTF-8 text; entry i is its i-th code point.
struct Charset { std::vector<std::string> glyphs; };

// Splits a UTF-8 charset into entries. Refuses an empty or malformed table.
bool parseCharset(const std::uint8_t* data, std::size_t size, Charset& out);

// Layout 0x79acb0 moves the pen to a column for these 07 xx parameters.
// Columns such as "Yuna", "Lv. 1" and "Gunner" need a word break. 31
// centres the rest of the line and 32 right-aligns it, as the dig counts
// in "Total digs" then "0" on bika0800 page 51.
constexpr bool columnMove(std::uint8_t column) {
    return column==0x31 || column==0x32 || (column>=0x40 && column<0xbe) || (column>=0xe0 && column<0xf0);
}

// Decodes at most `length` bytes, stopping at 0x00. Controls produce no text,
// except 0x03, which becomes "\n". With `values`, a message value control
// 12 3x inserts values[x]; an unbound or empty value refuses the whole text.
using Values=std::array<std::string,3>;
std::string decode(const std::uint8_t* source, std::size_t length, const Charset& charset,
                   const Values* values=nullptr);
}
