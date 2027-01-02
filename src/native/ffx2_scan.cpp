#if FFX2_SUPPORT
#include "ffx2_scan.hpp"
#include "ffx2_battle.hpp"
#include "ffx2_table_text.hpp"
#include "profile.hpp"
#include "speech_domains.hpp"

namespace ffx::ffx2battle {
namespace {
uintptr_t at(Ffx2Only site) {return address(0)+ffx2Rva(site);}
// Filled by 0x35b430. Use the displayed snapshot, never combatant HP.
struct Panel {
    uint8_t active,phase;
    uint16_t extent,actor,mode;
    unsigned hp,maxHp,mp,maxMp;
    uint8_t effects[6];
};
static_assert(offsetof(Panel,effects)==0x18);
unsigned shownEpoch=0,shownActor=CharacterSlots;

void label(ScanLabel& out,uintptr_t table,unsigned id) {
    out.length=captureFfx2ShortLabel(table,id,out.bytes.data(),static_cast<unsigned>(out.bytes.size()));
}
void captureStrip(ScanStrip& out,uintptr_t base,bool immune) {
    // 0x35f570 and 0x35f8f0 draw all occupied slots. Only the caption
    // index rotates. Never carry the native label pointers to preparation.
    struct Cell {uint8_t icon,padding;int16_t value;uintptr_t text;};
    static_assert(sizeof(Cell)==8);
    const unsigned count=read<uint8_t>(base+(immune?0xe8:0x25));
    if(!count || count>out.size()) return;
    std::array<Cell,24> cells;
    if(!copy(base+(immune?0xec:0x28),cells.data(),sizeof cells)) return;
    unsigned occupied=0;
    for(const auto& cell:cells) if(cell.icon!=0xff) ++occupied;
    if(occupied!=count) return;
    for(unsigned i=0;i<cells.size();++i) {
        const auto& cell=cells[i];
        if(cell.icon==0xff || !cell.text) continue;
        auto& name=out[i].name;
        name.length=captureFfx2Encoded(cell.text,name.bytes.data(),static_cast<unsigned>(name.bytes.size()));
        // Stat icons select the sign-specific label at construction and
        // draw the absolute value separately at 0x35f5e2.
        if(!immune && cell.icon>=0x14 && cell.icon<=0x1a)
            out[i].magnitude=cell.value<0?-cell.value:cell.value;
    }
}
void details(ScanSnapshot& s,const Panel& panel,uintptr_t base) {
    captureStrip(s.status,base,false);
    captureStrip(s.immune,base,true);
    const auto description=read<uintptr_t>(base+0x1ac);
    if(description) s.length=captureFfx2Encoded(description,s.description.data(),static_cast<unsigned>(s.description.size()));
    const auto type=read<unsigned>(base+0x1b0);
    if(type) label(s.classification,read<uintptr_t>(at(Ffx2Only::ScanClasses)),type&0xfff);
    const auto table=read<uintptr_t>(at(Ffx2Only::BattleLabels));
    for(unsigned i=0;i<s.elements.size();++i) {
        if(panel.effects[i]>=4) continue;
        label(s.elements[i],table,0x11+i);
        label(s.effects[i],table,0x19+panel.effects[i]);
    }
}
}
void closeScan() {
    if(shownEpoch) {++scanVersion;shownEpoch=0;shownActor=CharacterSlots;}
}
void observeScan(unsigned epoch,bool running) {
    const auto base=at(Ffx2Only::ScanPanel);
    Panel panel{};
    // 0x357e40 requires the interactive phase and visible window. The
    // target name is drawn only at full extent (0x357f32).
    if(!running || !copy(base,&panel,offsetof(Panel,effects)+sizeof panel.effects) ||
       panel.active!=1 || panel.phase!=4 || panel.extent!=0x1000 ||
       !read<unsigned>(at(Ffx2Only::ScanVisible)) || panel.actor>=CharacterSlots) {
        closeScan();return;
    }
    if(shownEpoch==epoch && shownActor==panel.actor) return;
    closeScan();
    if(read<uint8_t>(at(Ffx2Only::BattleLabelsBusy),1)) return;
    const auto actor=character(panel.actor);
    if(!actor || !panel.maxHp || panel.hp>panel.maxHp || panel.mp>panel.maxMp ||
       panel.maxHp>INT32_MAX || panel.maxMp>INT32_MAX) return;
    ScanSnapshot s;
    s.name.length=captureFfx2Encoded(actor+NameOffset,s.name.bytes.data(),NameBytes);
    if(!s.name.length || !captureFfx2Charset(s.charset)) return;
    s.hp=panel.hp;s.maxHp=panel.maxHp;s.mp=panel.mp;s.maxMp=panel.maxMp;
    s.version=scanVersion.load();s.episode=episode.load();
    details(s,panel,base);
    if(speechq::captureDomain(speechq::Ffx2BattleEventsDomain,s,epoch)) {
        shownEpoch=epoch;shownActor=panel.actor;
    }
}
}
#endif
