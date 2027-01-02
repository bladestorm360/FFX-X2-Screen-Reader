#pragma once
// FFX-2 battle command menu and target selection: pure helpers for the
// battle reader (ffx2_battle_reader.cpp). All layouts are static
// evidence from FFX-2.exe, UNVERIFIED in game; see Docs/ffx2-addresses.md
// (Battle command menu and targets).
#include "ffx2_menu_snapshot.hpp"
#include "ffx2_text.hpp"
#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace ffx::ffx2battle {
// Battle characters 0..0x1e: [0xe0ebac] + index * 0x17e0 (0x611420). The
// target mask 0x11b64b8 has one bit per index, so only these slots matter.
constexpr unsigned CharacterSlots=0x1f,CharacterStride=0x17e0;
// Name +0x358 (0x625bf0), maximum HP +0x384 (0x625b00), HP +0x3b4 (0x625ae0).
constexpr unsigned NameOffset=0x358,MaxHpOffset=0x384,HpOffset=0x3b4,NameBytes=40;
constexpr unsigned MpOffset=0x3b8,MaxTargets=8;
// Character id word +0xe; 0x6103b0 returns id >> 12, 0 for player characters
// and 1 for monsters. Live 2026-11-25: party ids 0..8, Goons 0x1085 at index
// 0x10 and 0x11. (0x610470, idx <= 0x16, is not a side test.)
constexpr unsigned IdOffset=0xe;

enum class Kind : std::uint32_t {Command=1,Target=2,Grid=3,Refused};
struct Target {std::uint32_t hp=0,maxHp=0,ally=0,nameBytes=0;std::array<std::uint8_t,NameBytes> name{};};
// 0x220ba0 supplies the battle list count. Keep the inventory search on
// preparation. A partial capture leaves the ordinary name and help intact.
struct ItemStock {
    std::array<std::uint16_t,68> ids{};
    std::array<std::uint8_t,68> counts{};
    std::uint16_t item=0,reserved=0;
    int available() const;
};
struct SkillCost {
    unsigned status=0,mp=~0u;
    uint16_t passives=0;
    uint8_t base=0,category=0,abilities=0;
    unsigned amount() const;
};
struct Snapshot {
    ItemStock stock{};
    SkillCost cost{};
    unsigned command=0;
    std::uint32_t kind=0,actorBytes=0,nameBytes=0,helpBytes=0,targetCount=0,charsetBytes=0;
    unsigned episode=0,unboundCommand=~0u,gridVisit=0,gridVersion=0,node=32;
    bool locked=false,automatic=false;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameBytes> actor{};
    std::array<std::uint8_t,64> name{};
    std::array<std::uint8_t,256> help{};
    ffx2text::FieldIconNames icons{};
    std::array<Target,MaxTargets> targets{};
};

// The command help setter 0x75d100 runs every input tick of every battle
// command list. Speaks when the id changes, and once after each reset (the
// command menu opened or target selection began, so a return re-speaks).
class CommandFocus {
public:
    void reset() {last=None;}
    bool changed(unsigned id) {if(id==last) return false;last=id;return true;}
private:
    static constexpr unsigned None=0xffffffffu;
    unsigned last=None;
};

// Battle character indices set in the target mask, lowest first, at most
// MaxTargets of them. Bits 31 and up are not characters.
unsigned targetIndices(std::uint32_t mask,std::array<unsigned,MaxTargets>& indices);

// "Yuna. Attack. Attacks one enemy." The actor only when the menu just
// opened (the turn cue); the help only when the game has one. The actor
// alone when the command has no readable name; silent without either.
ffx2text::MenuSpeech commandSpeech(const std::string& actor,const std::string& name,const std::string& help,int quantity=-1,unsigned mp=0);

// One target: "Yuna: HP 120/340" for an ally, the name alone for an enemy
// (the battle screen draws no enemy HP without Scan). Several targets are
// joined with ", "; nameless targets are skipped.
struct TargetText {std::string name;bool ally=false;std::uint32_t hp=0,maxHp=0;};
std::wstring targetSpeech(const std::vector<TargetText>& targets);
}
