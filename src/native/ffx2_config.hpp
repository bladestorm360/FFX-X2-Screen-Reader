#pragma once
// FFX-2 Config submenu (slot 8, update 0x388880, input phase 0x388c40):
// pure helpers for the selected record and the spoken line. Addresses and
// evidence: profile.hpp (ffx2OnlyAddresses) and ffx2_config_reader.cpp.
#if FFX2_SUPPORT
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <array>
#include <cstddef>
#include <cstdint>
#include <string>

namespace ffx::ffx2menu {
// Main-story setting record prefix: word +2 label id, word +4 choice count,
// words +6/+8/+0xa choice label ids, signed word +0xc current choice.
struct ConfigRecordSelection {unsigned index=0,labelId=0,valueId=0,valueIndex=0,valueCount=0;};
// Parses a caller-owned 16-byte prefix; callbacks are never followed.
bool parseConfigRecord(int cursor,const std::uint8_t* selectedRecord,std::size_t size,ConfigRecordSelection&);

enum class ConfigChange : std::uint32_t {None,Row,Value};
// The row is the setting cursor; a same-row change of the selected choice is
// a value change. Anything else (first sight, a different record) is silent.
ConfigChange configChange(const ConfigRecordSelection& before,const ConfigRecordSelection& after);
// Input phase dword at window +0x28 (0x388ca2). Phase 1 runs the opening
// animation and, in the same call, sets phase 3 once it ends (0x38925c); that
// one call is the entry signal, spoken like a row move.
constexpr unsigned ConfigEntryPhase=1,ConfigInputPhase=3;
ConfigChange configTransition(bool readyBefore,unsigned phaseBefore,
    const ConfigRecordSelection& before,const ConfigRecordSelection& after);

// Owned capture of one Config change: encoded label, value name and the value
// help line the input phase sets through 0x3638a0 (0x3891c0 to 0x3891cc).
struct ConfigSnapshot {
    bool automatic=false;
    std::uint32_t change=0,labelBytes=0,valueBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,64> label{},value{};
    std::array<std::uint8_t,128> help{};
};

// Row: "Subtitles: ON. Display subtitles." Value: "OFF. Hide subtitles."
// Empty parts are left out; a value change without a value name is silent.
ffx2text::MenuSpeech configSpeech(ConfigChange,const std::string& label,const std::string& value,const std::string& help);
}
#endif
