// X-2 main-story battle command and displayed party data. See
// Docs/ffx2-addresses.md for the HUD call sites and native field evidence.
#if FFX2_SUPPORT
#include "ffx2_battle.hpp"
#include "ffx2_battle_events.hpp"
#include "ffx2_table_text.hpp"
#include "vitals_text.hpp"
#include "speech_domains.hpp"
#include <algorithm>
#include <cmath>
#include "profile.hpp"
#include <cstring>

namespace ffx::ffx2battle {
namespace {
uintptr_t at(Ffx2Only site) {return address(0)+ffx2Rva(site);}
enum class BattleRead {Turn,Stats,Meter,Order,Panels,Meters};
struct BattlePanel {
    unsigned actor=255,mask=0;
    std::array<int,4> values{}; // HP, max HP, MP and max MP.
};
struct BattleMeter {unsigned actor=255;float fill=0,maximum=0;};
constexpr unsigned StatusOffset=0x450,RowStride=0x11c;
constexpr unsigned HpPair=3,MpPair=12,CurrentHpMp=5;
struct Hud {
    unsigned epoch=0,episode=0;
    std::array<BattlePanel,3> panels{};
    std::array<BattleMeter,3> meters{};
} pending,displayed;
struct PartyCapture {
    BattleRead request=BattleRead::Turn;
    std::array<BattlePanel,3> panels{};
    std::array<BattleMeter,3> meters{};
    unsigned review=0,charsetBytes=0;
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    struct Name {std::array<uint8_t,NameBytes> data{};unsigned size=0;};
    std::array<Name,3> names{};
    bool ko=false;
};

bool available() {
    return ffx2MainStory() && read<uint8_t>(at(Ffx2Only::BattlePhase))==1 &&
           !rewardsActive();
}
bool fresh(const Hud& hud,unsigned epoch) {
    return epoch && hud.epoch==epoch && hud.episode==episode.load();
}
uintptr_t copyAlly(unsigned index,PartyCapture::Name& name) {
    const auto actor=character(index);
    if(!actor || (read<uint16_t>(actor+IdOffset,0xffff)>>12)!=0) return 0;
    name.size=captureFfx2Encoded(actor+NameOffset,name.data.data(),NameBytes);
    return name.size?actor:0;
}
bool active(PartyCapture& s,unsigned epoch) {
    const auto id=read<uint16_t>(at(Ffx2Only::BattleActor),0xff);
    const auto actor=copyAlly(id,s.names[0]);
    if(!actor) return false;
    if(s.request==BattleRead::Turn) return true;
    if(s.request==BattleRead::Meter) {
        if(fresh(displayed,epoch)) for(const auto& meter:displayed.meters)
            if(meter.actor==id) {s.meters[0]=meter;return true;}
        return false;
    }
    auto& panel=s.panels[0];
    panel.actor=id;panel.mask=CurrentHpMp;
    if(!copy(actor+HpOffset,&panel.values[0],4) || !copy(actor+MpOffset,&panel.values[2],4)) return false;
    s.ko=(read<uint32_t>(actor+StatusOffset)&1)!=0;
    return panel.values[0]>=0 && panel.values[2]>=0;
}
void captureParty(BattleRead request) {
    const auto epoch=generation();
    PartyCapture s;s.review=combatReview.load();
    s.request=request;
    if(request==BattleRead::Turn || request==BattleRead::Stats || request==BattleRead::Meter) {
        if(!active(s,epoch) && request!=BattleRead::Turn) return;
    } else if(request!=BattleRead::Order && fresh(displayed,epoch)) {
        for(unsigned i=0;i<s.names.size();++i) {
            const auto id=request==BattleRead::Panels?displayed.panels[i].actor:displayed.meters[i].actor;
            if(!copyAlly(id,s.names[i])) continue;
            s.panels[i]=displayed.panels[i];s.meters[i]=displayed.meters[i];
        }
    }
    s.charsetBytes=captureFfx2Charset(s.charset);
    if(s.charsetBytes || request==BattleRead::Turn || request==BattleRead::Order) speechq::captureDomain(speechq::Ffx2BattlePartyDomain,s,epoch);
}
std::wstring panelVital(const BattlePanel& panel,unsigned field) {
    const bool current=(panel.mask&(1u<<field))!=0,maximum=(panel.mask&(2u<<field))!=0;
    if(!current && !maximum) return {};
    if(current && maximum) return resourcePairText(field!=0,panel.values[field],panel.values[field+1]);
    const auto label=field==0?(current?L"HP ":L"Maximum HP "):(current?L"MP ":L"Maximum MP ");
    return label+std::to_wstring(panel.values[field+!current]);
}
std::wstring reviewRow(const PartyCapture& s,const std::wstring& name,unsigned i) {
    if(name.empty()) return {};
    if(s.request==BattleRead::Turn) return L"Command: "+name;
    if(s.request==BattleRead::Stats || s.request==BattleRead::Panels) {
        const auto values=join({panelVital(s.panels[i],0),panelVital(s.panels[i],2)},L" ");
        if(values.empty()) return {};
        return name+L" "+values+(s.ko?L". Status: KO":L"");
    }
    const auto& meter=s.meters[i];
    if(!std::isfinite(meter.fill) || !std::isfinite(meter.maximum) || meter.maximum<=0) return {};
    const auto percent=std::lround(std::clamp(100.0*meter.fill/meter.maximum,0.0,100.0));
    return name+L" ATB "+std::to_wstring(percent)+L"%";
}
void prepareParty(const speechq::Header& original,const std::wstring& owned) {
    PartyCapture s;
    if(!speechq::ownedSnapshot(original,owned,s) || s.review!=combatReview.load()) return;
    auto header=original;header.ticketSource=&combatReview;header.ticket=s.review;
    ffx2text::Charset charset;
    const bool ready=parseFfx2Charset(s.charset,s.charsetBytes,charset);
    std::vector<std::wstring> rows;
    for(unsigned i=0;ready && i<s.names.size();++i) {
        const auto& name=s.names[i];
        if(name.size>name.data.size()) return;
        if(!name.size) continue;
        rows.push_back(reviewRow(s,ffx2text::menuLine(ffx2text::decode(name.data.data(),name.size,charset)),i));
    }
    auto line=join(rows);
    if(line.empty()) switch(s.request) {
    case BattleRead::Turn:line=s.names[0].size?L"Command unavailable.":L"No active command.";break;
    case BattleRead::Order:line=L"No turn order displayed";break;
    case BattleRead::Panels:line=L"No HP or MP panels displayed";break;
    case BattleRead::Meters:line=L"No ATB meters displayed";break;
    default:return;
    }
    speechq::emitOwned(std::move(line),header,"ffx2-battle-party",false,true);
}
template<BattleRead request> void review(bool) {
    if(available()) captureParty(request);
}
}

void hudBefore(Event& e) {
    pending={};
    if(available()) {pending.epoch=e.epoch;pending.episode=episode.load();}
}
void hudAfter(Event& e) {
    displayed=fresh(pending,e.epoch)?pending:Hud{};
    pending={};
}
void hudRow(Event& e) {
    const auto slot=e.args[0];
    if(slot>=pending.panels.size() || !fresh(pending,e.epoch)) return;
    // Only the three numeric cases of the panel mode switch call this site.
    // The fourth page shows statuses. Never reconstruct its hidden numbers.
    const auto caller=e.caller-address(0);
    const unsigned mask=caller==0x358dbd?CurrentHpMp:caller==0x359063?HpPair:caller==0x359293?MpPair:0;
    if(!mask) return;
    const auto row=at(Ffx2Only::BattleHudRows)+slot*RowStride;
    BattlePanel panel;
    panel.actor=read<uint16_t>(row,0xff);
    if(panel.actor>=CharacterSlots) return;
    constexpr unsigned fields[]={0x14,0x18,0x40,0x44};
    for(unsigned i=0;i<panel.values.size();++i) if(mask&(1u<<i)) {
        if(!copy(row+fields[i],&panel.values[i],4) || panel.values[i]<0) return;
    }
    panel.mask=mask;pending.panels[slot]=panel;
}
void hudGauge(Event& e) {
    const auto slot=e.args[0];
    if(e.caller!=address(0)+0x35665c || !fresh(pending,e.epoch) || slot>=pending.panels.size()) return;
    const auto actor=pending.panels[slot].actor;
    // Low byte 1 selects the separate charge gauge. Bit 8 is the ready highlight.
    const auto mode=e.args[5]&0xff;
    if(actor>=CharacterSlots || mode==1 || mode>7) return;
    auto& meter=pending.meters[slot];meter.actor=actor;
    std::memcpy(&meter.fill,&e.args[3],sizeof(float));
    std::memcpy(&meter.maximum,&e.args[4],sizeof(float));
}
void installPartyReader() {
    speechq::registerDomain(speechq::Ffx2BattlePartyDomain,prepareParty,nullptr);
    // Plain T and H are fallbacks: an open dialogue page keeps its T chord.
    hotkeyWhen('T',review<BattleRead::Turn>,available);
    hotkeyWhen('H',review<BattleRead::Stats>,available);
    hotkeyChordWhen('O',false,review<BattleRead::Meter>,available);
    hotkeyChordWhen('T',true,review<BattleRead::Order>,available);
    hotkeyChordWhen('H',true,review<BattleRead::Panels>,available);
    hotkeyChordWhen('O',true,review<BattleRead::Meters>,available);
}
}
#endif
