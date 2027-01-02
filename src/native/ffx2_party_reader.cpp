// FFX-2 main-story character selector and Creature ability list reader.
// The selector (Party Members, Equip, Abilities, Creature) speaks the focused
// character, "unavailable" when the menu refuses them, and as detail the
// dressphere, level, HP and MP, or the creature's stats and abilities. The
// Creature ability list speaks the slot, the ability, "unavailable" when it
// is not set, and its help line. The native owner copies encoded text and
// numbers into an owned snapshot; the preparation worker decodes them.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_status.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <string>

namespace ffx {
namespace {
constexpr unsigned MenuTextSpace=1;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;
// Party Members takes input in phase 5, the other selector modes in phase 6
// (0x380ab0, 0x3768cb); the Creature ability list in phase 4.
constexpr unsigned PartyPhase=5,SelectorPhase=6,CreaturePhase=4;
// The roster action row (0x385fe8) is menu text 0x1035.
constexpr unsigned RosterAction=0x1035;

enum class Kind : std::uint32_t {Character,Action,Creature};
struct PartySnapshot {
    bool automatic=false;
    std::uint32_t kind=0,unavailable=0,row=0,empty=0,vitals=0;
    std::uint32_t nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
    ffx2menu::StatusVitals vital{};
    ffx2menu::StatusPanel status{};
};

ffx2menu::ListVisit selectorVisit,creatureVisit; // Native owner only.

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}

// Selector input 0x385f50, draw 0x3866d0. Mode +0x84: 0 Party Members (two
// columns: roster, then party side), 1 Equip, 2 Abilities, 3 Creature.
struct CharacterFocus {
    unsigned mode=0,id=0,column=0,side=0,index=0;
    bool action=false,hideDetail=false;
    std::uint64_t position() const {return (std::uint64_t{column}<<32)|(side<<16)|index;}
};
bool selectedCharacter(uintptr_t window,CharacterFocus& focus) {
    if(!window || window>UINTPTR_MAX-ffx2menu::ListWindowBytes || !ffx2MainStory() ||
       read32(ffx2Address(Ffx2Only::CharacterSelectWindow))!=window || read32(window+0x90)!=1) return false;
    focus.mode=read32(window+0x84,~0u);
    const unsigned columns=focus.mode?1u:2u;
    focus.column=read<std::uint8_t>(window+0x48,0xff);
    if(focus.mode>3 || read32(window+0x28,~0u)!=(focus.mode?SelectorPhase:PartyPhase) ||
       read<std::uint8_t>(window+0x45,0)!=columns || focus.column>=columns) return false;
    const auto slot=window+12*focus.column;
    focus.side=read32(slot+0x5c,~0u);
    if(focus.side>(focus.mode?0u:1u)) return false;
    const auto rows=ffx2Address(focus.side?Ffx2Only::PartySlots:Ffx2Only::CharacterRoster);
    const auto count=read32(ffx2Address(focus.side?Ffx2Only::PartySlotCount:Ffx2Only::CharacterRosterCount));
    focus.index=read32(slot+(focus.side?0x64:0x60),~0u);
    if(!count || count>14 || focus.index>count) return false;
    // 0x362d10 excludes hidden slots from the party-side movement range.
    if(focus.side && focus.index>=read32(ffx2Address(Ffx2Only::PartyCursorCount))) return false;
    // 0x3869ae hides the detail while the first column rests on the action.
    if(!focus.mode && focus.column && read32(window+0x5c)==0)
        focus.hideDetail=read32(window+0x60,~0u)==read32(ffx2Address(Ffx2Only::CharacterRosterCount));
    if(focus.index==count) {
        focus.action=!focus.mode && !focus.side;
        focus.id=RosterAction;
        return focus.action;
    }
    const uintptr_t record=read32(rows+4*focus.index);
    focus.id=record?read<std::uint8_t>(record,0xff):0xffu;
    return focus.id<=0x16;
}

// Creature list draw 0x36ed5d: rows 0..7 commands, 8..15 auto-abilities.
// Confirm (0x36cf6d) needs the ability in the creature's four learned slots
// (0x36f860, 0xe38-byte records, auto-abilities at +8).
struct CreatureFocus {unsigned character=0,row=0,id=0;bool unavailable=false;};
bool creatureAbility(uintptr_t panel,CreatureFocus& focus) {
    if(!ffx2MainStory() || read32(ffx2Address(Ffx2Only::CreatureStatusWindow))!=panel ||
       !ffx2menu::creaturePanel(panel) || read32(panel+0x28,~0u)!=CreaturePhase ||
       read<std::uint8_t>(panel+0x42,0)!=1 || read32(panel+0x94)!=1) return false;
    focus.character=read32(ffx2Address(Ffx2Only::CreatureSelection),~0u);
    focus.row=read<std::uint16_t>(panel+0x4c,0xffff);
    if(focus.character<15 || focus.character>22 || focus.row>=16) return false;
    const bool automatic=focus.row>=8;
    const auto count=read32(ffx2Address(automatic?Ffx2Only::CreatureAutoCount:Ffx2Only::CreatureCommandCount),~0u);
    if(count>8) return false;
    const auto index=focus.row%8;
    const auto ids=ffx2Address(automatic?Ffx2Only::CreatureAutoAbilities:Ffx2Only::CreatureCommands);
    focus.id=index<count?read<std::uint16_t>(ids+2*index,0xffff):0xffu;
    if(focus.id==0xff) return true;
    if(focus.id==0xffff || !ffx2menu::statusAbilityTable(focus.id)) return false;
    const auto learned=ffx2Address(Ffx2Only::CreatureLearned)+focus.character*0xe38+(automatic?8:0);
    std::uint16_t slots[4]{};
    if(!copy(learned,slots,sizeof slots)) return false;
    focus.unavailable=true;
    for(auto id:slots) if(id==focus.id) focus.unavailable=false;
    return true;
}

// Preparation worker only.
void preparePartyMenus(const speechq::Header& header,const std::wstring& owned) {
    PartySnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.charsetBytes>s.charset.size()) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    const auto text=[&](const std::uint8_t* bytes,std::uint32_t size) {
        return size?ffx2text::menuLine(ffx2text::decode(bytes,size,charset)):std::wstring{};
    };
    std::wstring line,detail;
    if(s.kind==static_cast<std::uint32_t>(Kind::Creature)) {
        line=(s.row<8?L"Ability ":L"Auto-ability ")+std::to_wstring(s.row%8+1)+L": ";
        if(s.empty) line+=L"Empty";
        else {
            const auto name=text(s.name.data(),s.nameBytes);
            if(name.empty()) return;
            line+=name;
            detail=text(s.help.data(),s.helpBytes);
        }
    } else {
        line=text(s.name.data(),s.nameBytes);
        if(line.empty()) return;
        if(s.kind==static_cast<std::uint32_t>(Kind::Character)) {
            detail=s.vitals?ffx2menu::vitalsDetail(s.vital,charset):ffx2menu::statusDetail(s.status,charset);
        }
    }
    if(s.unavailable) line+=L", unavailable";
    ffx2menu::emitFocus({line,detail},s.automatic,header,"ffx2-party");
}

bool submit(PartySnapshot& s,unsigned epoch) {
    s.charsetBytes=captureFfx2Charset(s.charset);
    return s.charsetBytes && ffx2menu::captureFocus(speechq::Ffx2PartyDomain,s,epoch);
}

void selectorBefore(Event& e) {
    CharacterFocus focus;
    e.before[0]=selectedCharacter(e.args[0],focus);
}
void selectorAfter(Event& e) {
    const auto window=e.args[0];
    CharacterFocus focus;
    if(!selectedCharacter(window,focus)) {if(selectorVisit.window==window) selectorVisit={};return;}
    const auto state=focus.position()|(std::uint64_t{focus.mode}<<56);
    if(e.before[0] && selectorVisit.same(window,e.epoch,e.arrival,focus.index,focus.id,state)) return;
    PartySnapshot s{};
    if(focus.action) {
        s.kind=static_cast<std::uint32_t>(Kind::Action);
        s.nameBytes=captureFfx2TableText(ffx2MenuTextTable(MenuTextSpace),focus.id,ffx2menu::TextNameField,
            s.name.data(),static_cast<unsigned>(s.name.size()));
    } else {
        s.kind=static_cast<std::uint32_t>(Kind::Character);
        // 0x38647b..0x3864c4: Abilities refuses creatures, Creature refuses the heroines.
        s.unavailable=(focus.mode==2 && focus.id>=3) || (focus.mode==3 && focus.id<3);
        if(focus.mode==3) {
            // Heroines have no Creature status. A creature waits for its panel,
            // and the visit is cleared so the published panel speaks.
            if(!ffx2menu::captureCreatureStatus(focus.id,s.status) && !s.unavailable) {selectorVisit={};return;}
        } else if(!focus.hideDetail) {
            s.vitals=1;ffx2menu::captureVitals(focus.id,s.vital);
        }
        s.nameBytes=captureFfx2CharacterName(focus.id,s.name.data(),static_cast<unsigned>(s.name.size()));
    }
    if(s.nameBytes<2) return;
    if(submit(s,e.epoch)) selectorVisit={window,e.epoch,focus.index,focus.id,state};
}

void creatureBefore(Event& e) {
    CreatureFocus focus;
    e.before[0]=creatureAbility(e.args[0],focus);
}
void creatureAfter(Event& e) {
    const auto panel=e.args[0];
    CreatureFocus focus;
    if(!creatureAbility(panel,focus)) {if(creatureVisit.window==panel) creatureVisit={};return;}
    const auto state=std::uint64_t{focus.character}*2+focus.unavailable;
    if(e.before[0] && creatureVisit.same(panel,e.epoch,e.arrival,focus.row,focus.id,state)) return;
    PartySnapshot s{};
    s.kind=static_cast<std::uint32_t>(Kind::Creature);s.row=focus.row;
    s.empty=focus.id==0xff;s.unavailable=!s.empty && focus.unavailable;
    if(!s.empty) {
        const auto table=ffx2menu::statusAbilityTable(focus.id);
        s.nameBytes=captureFfx2TableText(table,focus.id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
        if(s.nameBytes<2) return;
        s.helpBytes=captureFfx2TableText(table,focus.id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    }
    if(submit(s,e.epoch)) creatureVisit={panel,e.epoch,focus.row,focus.id,state};
}

// Both prologues end in the call to the input getter 0x37b250.
// push ebp; mov ebp,esp; push ecx; call rel32.
constexpr std::uint8_t SelectorPrologue[]={0x55,0x8b,0xec,0x51,0xe8};
// push ebp; mov ebp,esp; call 0x37b250 (rel32 0xffdaf2e8).
constexpr std::uint8_t CreaturePrologue[]={0x55,0x8b,0xec,0xe8,0xe8,0xf2,0xda,0xff};
const ffx2menu::InputHook Hooks[]={
    {Ffx2Only::CharacterSelectInput,SelectorPrologue,sizeof SelectorPrologue,selectorBefore,selectorAfter},
    {Ffx2Only::CreatureStatusInput,CreaturePrologue,sizeof CreaturePrologue,creatureBefore,creatureAfter},
};
}

bool installFfx2Party() {
    selectorVisit={};creatureVisit={};
    return ffx2menu::installInputHooks(Hooks,speechq::Ffx2PartyDomain,preparePartyMenus,
        "FFX-2 party hooks refused: prologue mismatch at rva=%x");
}
}
#endif
