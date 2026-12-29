// FFX-2 main-story Config submenu reader. Hooks the Config input phase
// 0x388c40 and speaks the focused setting on entry (the call that ends the
// opening animation) and when the row or its choice changes: the game's
// label, the selected value and the value help line the game shows
// (0x3891b4..0x3891cc passes that help id to 0x3638a0). The native owner
// copies encoded text into an owned snapshot; the preparation worker decodes.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_config.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_table_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <cstring>

namespace ffx {
namespace {
using ffx2menu::ConfigChange;
using ffx2menu::ConfigRecordSelection;
using ffx2menu::ConfigSnapshot;
constexpr unsigned PhaseOffset=0x28,MainRows=9,MenuTextSpace=1;

uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
std::uint32_t readPhase(const Event& e) {return read<std::uint32_t>(e.args[0]+PhaseOffset,0xffffffffu);}

// Main story only: the active table must be the 9-row main table. Other
// story modes pick tables 0x9638d8 (modes 1 and 0x12) and 0x9638fc (modes
// 2 to 5) at 0x3889c0; this reader does not claim them.
bool readSelection(const Event& e,ConfigRecordSelection& out) {
    if(readPhase(e)!=ffx2menu::ConfigInputPhase) return false;
    if(!ffx2MainStory()) return false;
    const auto table=read<uintptr_t>(ffx2Address(Ffx2Only::ConfigTable),0);
    if(table!=ffx2Address(Ffx2Only::ConfigMainTable)) return false;
    if(read<std::uint8_t>(ffx2Address(Ffx2Only::ConfigCount),0)!=MainRows) return false;
    const auto cursor=read<std::uint32_t>(ffx2Address(Ffx2Only::ConfigCursor),0xffffffffu);
    if(cursor>=MainRows) return false;
    const auto record=read<uintptr_t>(table+cursor*4,0);
    std::uint8_t prefix[16]{};
    return record && copy(record,prefix,sizeof prefix) &&
        ffx2menu::parseConfigRecord(static_cast<int>(cursor),prefix,sizeof prefix,out);
}

void prepareConfig(const speechq::Header& header,const std::wstring& owned) {
    ConfigSnapshot s;
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.labelBytes>s.label.size() || s.valueBytes>s.value.size() || s.helpBytes>s.help.size()) return;
    ffx2text::Charset charset;
    if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return;
    const auto speech=ffx2menu::configSpeech(static_cast<ConfigChange>(s.change),
        ffx2text::decode(s.label.data(),s.labelBytes,charset),
        ffx2text::decode(s.value.data(),s.valueBytes,charset),
        ffx2text::decode(s.help.data(),s.helpBytes,charset));
    recordLog("FFX-2 config change=%u",s.change);
    ffx2menu::emitFocus(speech,s.automatic,header,"ffx2-config");
}

void configBefore(Event& e) {
    ConfigRecordSelection state;
    e.before[0]=readSelection(e,state);
    e.before[1]=static_cast<intptr_t>(state.index);
    e.before[2]=static_cast<intptr_t>(state.labelId);
    e.before[3]=static_cast<intptr_t>(state.valueIndex);
    e.before[4]=static_cast<intptr_t>(readPhase(e));
}
void configAfter(Event& e) {
    ConfigRecordSelection before,after;
    if(!readSelection(e,after)) return;
    before.index=static_cast<unsigned>(e.before[1]);
    before.labelId=static_cast<unsigned>(e.before[2]);
    before.valueIndex=static_cast<unsigned>(e.before[3]);
    const auto change=ffx2menu::configTransition(e.before[0]!=0,static_cast<unsigned>(e.before[4]),before,after);
    if(change==ConfigChange::None) return;
    const auto table=ffx2MenuTextTable(MenuTextSpace);
    if(!table) return;
    ConfigSnapshot s{};s.change=static_cast<std::uint32_t>(change);
    if(change==ConfigChange::Row)
        s.labelBytes=captureFfx2TableText(table,after.labelId,ffx2menu::TextNameField,s.label.data(),static_cast<unsigned>(s.label.size()));
    s.valueBytes=captureFfx2TableText(table,after.valueId,ffx2menu::TextNameField,s.value.data(),static_cast<unsigned>(s.value.size()));
    s.helpBytes=captureFfx2TableText(table,after.valueId,ffx2menu::TextHelpField,s.help.data(),static_cast<unsigned>(s.help.size()));
    s.charsetBytes=captureFfx2Charset(s.charset);
    ffx2menu::captureFocus(speechq::Ffx2ConfigDomain,s,e.epoch);
}
}

bool installFfx2Config() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    const auto rva=ffx2Rva(Ffx2Only::ConfigInput);
    const auto target=address(0)+rva;
    // push ebp; mov ebp,esp; sub esp,1c; call rel32 (frame gate 0x51c100).
    static constexpr std::uint8_t prologue[]={0x55,0x8b,0xec,0x83,0xec,0x1c,0xe8};
    std::uint8_t actual[sizeof prologue]{};
    if(!copy(target,actual,sizeof actual) || std::memcmp(actual,prologue,sizeof prologue)) {
        recordLog("FFX-2 config hook refused: prologue mismatch at rva=%x",rva);return false;
    }
    speechq::registerDomain(speechq::Ffx2ConfigDomain,prepareConfig,nullptr);
    return hookAddress(target,ffx2HookId(rva),configBefore,configAfter);
}
}
#endif
