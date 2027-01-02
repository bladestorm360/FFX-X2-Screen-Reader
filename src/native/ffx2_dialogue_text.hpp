#pragma once
// FFX-2 field dialogue pages, decoded on the preparation worker from bytes
// the native owner copied. Reader: ffx2_dialogue_reader.cpp.
#include "ffx2_text.hpp"
#include <array>
#include <vector>

namespace ffx::ffx2text {
constexpr unsigned ChoiceLimit=32;
struct FieldPage {
    std::string prompt;
    std::array<std::string,ChoiceLimit> choices;
    // Text of each 03-separated line, and the line each choice marker starts.
    std::vector<std::string> lines;
    std::array<unsigned,ChoiceLimit> choiceLines{};
    bool valid=false,selector=false;
    unsigned numberDigits=0; // 10 50..56: the numeric entry value is shown here
};
// One current page only: 00/01/02 terminate. Unsupported substitutions fail
// closed rather than silently deleting names, values or button instructions.
struct FieldTime {std::int32_t seconds=-1,final=-1;};
struct FieldTimes {FieldTime global,slot;};
FieldPage decodeFieldPage(const std::uint8_t*,std::size_t,const Charset&,const FieldTimes& times={},
                          const FieldIconNames& icons={});

// Table-backed tokens of getter 0x399fd0: names, token 12 value records and
// token 12 button text. Other formatted tokens stay unresolved, so the
// decoder refuses their page.
enum class MacroSource {None,Character,Item,Bank,Value,Button,AutoAbility,Accessory};
struct FieldMacro {MacroSource source=MacroSource::None;unsigned bankOffset=0,index=0;};
FieldMacro fieldMacro(std::uint8_t code,std::uint8_t parameter);
// Native time token snapshot. Components are validated seconds/final units;
// formatting is preparation-worker work and returns native glyph codes.
bool validFieldTime(FieldTime value);
std::vector<std::uint8_t> formatFieldTime(FieldTime value,unsigned selector);
// Value-record types 0x13..0x23 use the same normalized macro dispatch as
// encoded text tokens. Only table types 0x33 and 0x36 mask the ID.
FieldMacro fieldValueMacro(std::uint8_t type,std::uint32_t value);
// Token 12 value records are 16 bytes: type byte +1, value or string +4.
// Type 0 points at text; 1, 2 and 0x2b..0x32 are numbers (0x39b660).
enum class ValueKind {None,Text,Number};
ValueKind fieldValueKind(std::uint8_t type);
// The digits 0x39b660 shows for a number, as text codes 0x30 + digit.
// Negatives clamp to 0; padding and digit separators are not written.
unsigned fieldValueDigits(std::int32_t value,std::uint8_t* out,unsigned capacity);
// Numeric entry 0x392490 shows `digits` places with leading zeros.
constexpr unsigned NumberDigitLimit=8;
std::wstring numberText(std::uint32_t value,unsigned digits);
// The digit under the entry cursor; empty when the cursor is out of range.
std::wstring numberDigit(std::uint32_t value,unsigned digits,unsigned cursor);
}
