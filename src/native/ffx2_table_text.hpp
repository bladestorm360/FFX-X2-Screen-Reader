#pragma once
// Text captures shared by the FFX-2 menu readers. Menu text tables
// (menu_txt.bin, read through the text spaces by 0x21e3a0) hold a dword range
// count at +0, 20-byte ranges from +0xc and 8-byte records whose words +0 and
// +4 are the name and help string offsets. A record is at
// table+records+(id-first)*stride; strings start at table+records+strings.
// English menu_txt.bin has one range 0..0x13a, stride 8; ids use 12 bits.
#if FFX2_SUPPORT
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <array>
#include <cstddef>
#include <cstdint>

namespace ffx {
namespace ffx2menu {
// One id range of a loaded menu text table: first, last, stride, strings, records.
struct TextRange {std::uint32_t first=0,last=0,stride=0,strings=0,records=0;};
constexpr unsigned MaxTextRanges=8;
constexpr unsigned TextHeaderBytes=0xc+MaxTextRanges*20;
constexpr unsigned MinTextStride=8,MaxTextStride=0x200;
// Finds the range holding `id & 0xfff` in owned header bytes. The game falls
// back to the first range for an unknown id; this refuses it instead.
bool findTextRange(const std::uint8_t* header,std::size_t size,unsigned id,TextRange&,unsigned minimumStride=MinTextStride);
// Table-relative offset of the record of `id`.
bool textRecordOffset(const TextRange&,unsigned id,std::uint32_t& record,unsigned minimumStride=MinTextStride);
inline std::uint32_t textStringsOffset(const TextRange& range) {return range.strings+range.records;}
// Record word +0 is the name (0x21d840 with space 1, via 0x379170); word +4
// is the help (0x21d7c0 with space 1, via 0x379150).
constexpr unsigned TextNameField=0,TextHelpField=4;
}

// Native owner only. Sequential guarded reads of [source, source+capacity):
// one copy per touched 4 KiB page instead of one per byte, never past
// `capacity`. A failed page copy retries that byte alone, so a read fails
// exactly where a bytewise guarded copy would.
class Ffx2GuardedReader {
public:
    Ffx2GuardedReader(uintptr_t source,unsigned capacity):source(source),capacity(capacity) {}
    bool operator()(unsigned offset,std::uint8_t& value);
private:
    uintptr_t source;
    unsigned capacity,start=0,length=0;
    std::array<std::uint8_t,0x1000> chunk{};
};
// Native owner only. Copy the loaded English charset file exactly; loader
// padding beyond the 310-byte file is never read.
unsigned captureFfx2Charset(std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes);
// Native owner only. Field pages address glyphs past the 310-byte file, so
// copy the loaded table through its NUL. 0 when no NUL fits in `capacity`.
unsigned captureFfx2FieldCharset(std::uint8_t* bytes,unsigned capacity);
// Native owner only. Copy a terminated encoded string; reads stop at the
// terminator's page and within `capacity`. Control parameters may contain
// NUL; refuse an incomplete string.
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity);
// As above, and sets bit x of `valueSlots` for each message value control
// 12 3x (x 0 to 2) the string binds.
unsigned captureFfx2Encoded(uintptr_t source,std::uint8_t* bytes,unsigned capacity,unsigned& valueSlots);
// Last Mission command record byte offsets (static table evidence).
inline constexpr unsigned LmCommandName=0x00;
inline constexpr unsigned LmCommandSecondLabel=0x08;
inline constexpr unsigned LmCommandHelp=0x10;
// Last Mission IDs encode the table in the high nibble and record in the low
// twelve bits. Native owner only; copies the selected field from the loaded LM table.
unsigned captureFfx2LmText(std::uint16_t id,unsigned field,std::uint8_t* out,unsigned capacity);
// Native owner only. Copies word `offset` of record `id` in LM table
// `tableIndex` (0x603960).
bool ffx2LmRecordWord(unsigned tableIndex,unsigned id,unsigned offset,std::uint16_t& value);
// Native owner only. The name of character `index` (0..0x16) from the name
// table 0x20c470 selects: a renamed table, else the default 40-byte records.
unsigned captureFfx2CharacterName(unsigned index,std::uint8_t* out,unsigned capacity);
// Native owner only. The loaded table of menu text space `space` (12-byte
// entries at MenuTextSpaces: byte busy +0, table +8). 0 while busy or empty.
uintptr_t ffx2MenuTextTable(unsigned space);
// Native owner only. Resolves record `id` of a loaded table with the same
// range checks, and only if the record stride and the table hold
// `requiredBytes` from the record start. The kernel item (stride 0x8c) and
// accessory (stride 0x24) tables share this layout.
bool ffx2TableRecord(uintptr_t table,unsigned id,unsigned requiredBytes,uintptr_t& record,uintptr_t& strings);
// Native owner only. Copies the encoded name or help field of `id` from a
// loaded table. 0 when the table, its range or the string is unreadable, or
// the id is outside every range.
unsigned captureFfx2TableText(uintptr_t table,unsigned id,unsigned field,std::uint8_t* out,unsigned capacity);
// Native owner only. Some battle labels use two-byte records.
unsigned captureFfx2ShortLabel(uintptr_t table,unsigned id,std::uint8_t* out,unsigned capacity);
uintptr_t ffx2KernelTextTable(unsigned id);
bool ffx2GridNodeType(unsigned grid,unsigned node,std::int16_t& type);
unsigned ffx2DressphereClassTextId(unsigned dress,unsigned character);
// Native owner only. Copies the bound key or pad label for icon token 0b
// `token` into `icons` once. True for tokens without a button action; false
// when a bound label is unavailable.
bool captureFfx2Icon(std::uint8_t token,ffx2text::FieldIconNames& icons);
// Native owner only. Resolve the bound control names used by a help line.
void captureFfx2Icons(const std::uint8_t* text,unsigned length,ffx2text::FieldIconNames&);
// Preparation worker only. False unless the copy is the complete English
// table: 310 bytes, 192 glyphs and no NUL.
bool parseFfx2Charset(const std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes>& bytes,unsigned size,ffx2text::Charset& out);
// Native owner only. Entry `index` of the language 0 bank at `bankOffset` in
// [TextBanks], bounded by the table's first offset like getter 0x399fd0.
unsigned captureFfx2BankText(unsigned bankOffset,unsigned index,std::uint8_t* out,unsigned capacity);
// Native owner only. Copies an area name from the active field language.
unsigned captureFfx2AreaText(unsigned area,std::uint8_t* out,unsigned capacity);
}
#endif
