// FFX-2 main-story Abilities menu reader. Hooks the input of the learn pane
// (the abilities of the chosen dressphere, with AP progress) and of the
// ability pane. It speaks the focused ability, "Learning" for the current
// target, its AP or "Master", the help line, "Empty slot" for a hidden row,
// and the confirmation message after choosing a learning target. The native
// owner copies encoded text and numbers into an owned snapshot; the
// preparation worker decodes and builds the line.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <string>

namespace ffx {
namespace {
// Both panes take input in phase 5: learn pane phase 4 (0x3772a8) and 0x10
// (0x377230), ability pane phase 4 (0x376f9e). The learn pane opens the
// learning message in phase 10.
constexpr unsigned InputPhase=5,LearningPhase=10,RowBytes=16;
// Learn pane blocks are 0x110 bytes from 0xdba200 (0x378843): a header, then
// 16 rows (0x378d57 sets the row count). DressphereRows is the first row of
// block 0. 0x378eb0..0x378ecf search 32 entries.
constexpr unsigned BlockRows=17,LearnRows=16,BlockCount=32;
// The ability row array bound is not known; 64 rows is a guard, not evidence.
constexpr unsigned AbilityRowLimit=64;
constexpr std::size_t NameCapacity=96,HelpCapacity=256;

enum class Kind : std::uint32_t {Row,EmptySlot,Learning};
struct AbilitiesSnapshot {
    bool automatic=false;
    std::uint32_t kind=0,progress=0,mastered=0,learning=0,currentAp=0,maxAp=0;
    std::uint32_t nameBytes=0,helpBytes=0,charsetBytes=0;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,NameCapacity> name{};
    std::array<std::uint8_t,HelpCapacity> help{};
    ffx2text::FieldIconNames icons{};
};
struct Entry {unsigned row=0,id=0,currentAp=0,maxAp=0;bool empty=false,progress=false,mastered=false,learning=false;};
struct Pane {Ffx2Only window,rows;unsigned limit;bool learn;};
constexpr Pane LearnPane{Ffx2Only::DressphereListWindow,Ffx2Only::DressphereRows,LearnRows,true};
constexpr Pane AbilityPane{Ffx2Only::AbilityListWindow,Ffx2Only::AbilityRows,AbilityRowLimit,false};

// One visit for both panes: moving to the other pane speaks its row.
ffx2menu::ListVisit visit; // Native owner only.

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t read32(uintptr_t p,std::uint32_t fallback=0) {return read<std::uint32_t>(p,fallback);}

// Abilities 3xxx, auto-abilities 8xxx and dresspheres 5000..5021.
uintptr_t textTable(unsigned id) {
    if(id>0xffff) return 0;
    switch(id>>12) {
    case 3: return read32(ffx2Address(Ffx2Only::KernelAbilityText));
    case 5: return (id&0xfff)<=0x21?read32(ffx2Address(Ffx2Only::KernelDressphereText)):0;
    case 8: return read32(ffx2Address(Ffx2Only::KernelAutoAbilityText));
    default: return 0;
    }
}

// The learn pane rows start at block [CharacterBlocks + 2 * character] * 17
// (0x378eb0 reads the block byte; 0x378843 places the blocks).
bool firstLearnRow(unsigned& first) {
    const auto character=read<std::int8_t>(ffx2Address(Ffx2Only::AbilityCharacter),-1);
    if(character<0 || static_cast<unsigned>(character)>=BlockCount) return false;
    const auto block=read<std::uint8_t>(ffx2Address(Ffx2Only::CharacterBlocks)+2u*static_cast<unsigned>(character),0xff);
    if(block>=BlockCount) return false;
    first=block*BlockRows;
    return true;
}

// Rows: byte shown +0, byte Master +2, byte learning +3, dword id +4,
// dword current AP +8, dword AP to master +12.
bool readEntry(const Pane& pane,uintptr_t window,Entry& entry) {
    entry={};
    if(!window || window>UINTPTR_MAX-ffx2menu::ListWindowBytes || !ffx2MainStory() ||
       read32(ffx2Address(pane.window))!=window) return false;
    std::uint8_t bytes[ffx2menu::ListWindowBytes]{};
    unsigned index=0,first=0;
    if(!copy(window,bytes,sizeof bytes) || !ffx2menu::listRowIndex(bytes,pane.limit,index) ||
       (pane.learn && !firstLearnRow(first))) return false;
    entry.row=first+index;
    std::uint8_t row[RowBytes]{};
    if(!copy(ffx2Address(pane.rows)+RowBytes*entry.row,row,sizeof row)) return false;
    // 0x377bd3 hides the ability and its help when byte zero is clear. The
    // cursor is still on a slot; its hidden id and AP are discarded.
    if(pane.learn && !row[0]) {entry.empty=true;return true;}
    entry.id=ffx2menu::windowDword(row,4);
    if(row[0]!=1 || !textTable(entry.id)) return false;
    // Draw tests +3 (0x3781d6) and +2 (0x3782d3), then draws the maximum and
    // current AP (0x378341, 0x378348), for abilities and auto-abilities only.
    if(pane.learn && ((entry.id>>12)==3 || (entry.id>>12)==8)) {
        entry.progress=true;entry.mastered=row[2]==1;entry.learning=row[3]==1 && !entry.mastered;
        entry.currentAp=ffx2menu::windowDword(row,8);entry.maxAp=ffx2menu::windowDword(row,12);
    }
    return true;
}

// Preparation worker only.
void prepareAbilities(const speechq::Header& header,const std::wstring& owned) {
    AbilitiesSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.kind==static_cast<std::uint32_t>(Kind::EmptySlot)) {
        ffx2menu::emitFocus({L"Empty slot",{}},true,header,"ffx2-abilities");
        return;
    }
    if(s.nameBytes>s.name.size() || s.helpBytes>s.help.size() || s.charsetBytes>s.charset.size()) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    const auto name=ffx2text::decode(s.name.data(),s.nameBytes,charset);
    if(s.kind==static_cast<std::uint32_t>(Kind::Learning)) {
        const ffx2text::Values values{"",name};
        ffx2menu::emitFocus({ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,&values,&s.icons)),{}},
            true,header,"ffx2-abilities");
        return;
    }
    auto line=ffx2text::menuLine(name);
    if(line.empty()) return;
    if(s.learning) line+=L". Learning";
    if(s.progress) line+=s.mastered?L". Master":L". "+std::to_wstring(s.currentAp)+L"/"+std::to_wstring(s.maxAp)+L" AP";
    ffx2menu::emitFocus({line,
        ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset,nullptr,&s.icons))},s.automatic,header,"ffx2-abilities");
}

bool submit(AbilitiesSnapshot& s,unsigned epoch) {
    if(s.kind!=static_cast<std::uint32_t>(Kind::EmptySlot)) {
        if(s.helpBytes) captureFfx2Icons(s.help.data(),s.helpBytes,s.icons);
        s.charsetBytes=captureFfx2Charset(s.charset);
        if(!s.charsetBytes) return false;
    }
    return ffx2menu::captureFocus(speechq::Ffx2AbilitiesDomain,s,epoch);
}
bool captureName(AbilitiesSnapshot& s,unsigned id) {
    s.nameBytes=captureFfx2TableText(textTable(id),id,ffx2menu::TextNameField,s.name.data(),static_cast<unsigned>(s.name.size()));
    return s.nameBytes>=2;
}
void leave(uintptr_t window) {if(visit.window==window) visit={};}

// Phase 7 selects the message template and binds the ability name to value
// slot 1 (12 31); phase 9 opens it. +0x80 is zero on the refusal path.
void learningMessage(Event& e) {
    const auto window=e.args[0];
    Entry entry;
    if(!readEntry(LearnPane,window,entry) || entry.empty || !entry.progress || entry.mastered ||
       read32(window+0x80)!=1) {leave(window);return;}
    constexpr std::uint64_t Message=~std::uint64_t{0};
    if(visit.same(window,e.epoch,e.arrival,entry.row,entry.id,Message)) return;
    AbilitiesSnapshot s{};s.kind=static_cast<std::uint32_t>(Kind::Learning);
    unsigned slots=0;
    s.helpBytes=captureFfx2Encoded(read32(window+0x24),s.help.data(),static_cast<unsigned>(s.help.size()),slots);
    if(!s.helpBytes || slots!=(1u<<1) || !captureName(s,entry.id)) return;
    if(submit(s,e.epoch)) visit={window,e.epoch,entry.row,entry.id,Message};
}

void paneAfter(const Pane& pane,Event& e) {
    const auto window=e.args[0];
    const auto phase=read32(window+0x28,~0u);
    if(pane.learn && phase==LearningPhase) {learningMessage(e);return;}
    Entry entry;
    if(phase!=InputPhase || !readEntry(pane,window,entry)) {leave(window);return;}
    // Learning, Master and AP are part of the row: the learning mark moves
    // after a confirmation.
    constexpr std::uint64_t Hidden=~std::uint64_t{0}-1;
    const auto state=entry.empty?Hidden:(std::uint64_t{entry.learning}<<49)|(std::uint64_t{entry.mastered}<<48)|
        (std::uint64_t{entry.currentAp&0xffffff}<<24)|(entry.maxAp&0xffffff);
    // The row stays in this visit when the native update republishes its
    // cursor. Losing the input phase or opening the message leaves the row.
    if(visit.same(window,e.epoch,e.arrival,entry.row,entry.id,state)) return;
    AbilitiesSnapshot s{};
    s.kind=static_cast<std::uint32_t>(entry.empty?Kind::EmptySlot:Kind::Row);
    if(!entry.empty) {
        s.progress=entry.progress;s.mastered=entry.mastered;s.learning=entry.learning;
        s.currentAp=entry.currentAp;s.maxAp=entry.maxAp;
        if(!captureName(s,entry.id)) return;
        s.helpBytes=captureFfx2TableText(textTable(entry.id),entry.id,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    }
    if(submit(s,e.epoch)) visit={window,e.epoch,entry.row,entry.id,state};
}
void learnAfter(Event& e) {paneAfter(LearnPane,e);}
void abilityAfter(Event& e) {paneAfter(AbilityPane,e);}

// Each prologue ends in the call to the input getter 0x37b250.
// push ebp; mov ebp,esp; push ecx; push ebx; push esi; push edi; call rel32.
constexpr std::uint8_t LearnPrologue[]={0x55,0x8b,0xec,0x51,0x53,0x56,0x57,0xe8};
// push ebp; mov ebp,esp; push ebx; push esi; call rel32.
constexpr std::uint8_t AbilityPrologue[]={0x55,0x8b,0xec,0x53,0x56,0xe8};
const ffx2menu::InputHook Hooks[]={
    {Ffx2Only::DressphereListInput,LearnPrologue,sizeof LearnPrologue,nullptr,learnAfter},
    {Ffx2Only::AbilityListInput,AbilityPrologue,sizeof AbilityPrologue,nullptr,abilityAfter},
};
}

bool installFfx2Abilities() {
    return ffx2menu::installInputHooks(Hooks,speechq::Ffx2AbilitiesDomain,prepareAbilities,
        "FFX-2 abilities hooks refused: prologue mismatch at rva=%x");
}
}
#endif
