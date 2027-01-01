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

// The table the game loaded (0x111120 stores it at VA 0xdeade0): the file,
// then uninitialised padding to 16 bytes, then a NUL. Keeps entries up to
// the first NUL or malformed byte, within `capacity`. Refuses fewer than
// MinimumLoadedGlyphs entries.
constexpr std::size_t MinimumLoadedGlyphs = 0x60;
bool parseLoadedCharset(const std::uint8_t* data, std::size_t capacity, Charset& out);

// Layout 0x79acb0 moves the pen to a column for these 07 xx parameters.
// Columns such as "Yuna", "Lv. 1" and "Gunner" need a word break. 31
// centres the rest of the line and 32 right-aligns it, as the dig counts
// in "Total digs" then "0" on bika0800 page 51.
constexpr bool columnMove(std::uint8_t column) {
    return column==0x31 || column==0x32 || (column>=0x40 && column<0xbe) || (column>=0xe0 && column<0xf0);
}

using FieldIconNames=std::array<std::array<char,64>,14>;
int fieldIconAction(std::uint8_t icon);
// Token 40 draws one animated icon. Dispatch 0x50dab0 cycles it through
// actions 0-3, the tokens below, by the frame counter at 0x16d61b4.
constexpr std::uint8_t DirectionIcon=0x40;
constexpr std::uint8_t DirectionTokens[]={0x41,0x44,0x48,0x42};
// Appends the captured label of icon `icon`; token 40 joins the four
// direction labels with "/". False when a label is missing.
bool appendIconLabel(std::string& out,std::uint8_t icon,const FieldIconNames& icons);

// Decodes at most `length` bytes, stopping at 0x00. Control 03 starts a
// new line; optional captured labels substitute 0b icons. With `values`,
// each 12 3x inserts values[x]; a missing value refuses the whole text.
// Removes Last Mission category marks such as "(D)" attached to an ability name.
void dropAbilityMarks(std::string& text);
using Values=std::array<std::string,3>;
std::string decode(const std::uint8_t* source, std::size_t length, const Charset& charset,
                   const Values* values=nullptr,const FieldIconNames* icons=nullptr);
}
