#pragma once
// FFX-2 status details shared by the character selector, the Creature menu
// and Equip. Native owner: the capture functions copy bounded numbers and
// encoded names into owned structs. Preparation worker: statusLevel,
// vitalsDetail and statusDetail decode and format them.
#if FFX2_SUPPORT
#include "ffx2_panel.hpp"
#include "ffx2_table_text.hpp"
#include "ffx2_text.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <array>
#include <cstdint>
#include <iterator>
#include <string>

namespace ffx::ffx2menu {
// 23 player records of 0x80 bytes (0x20cc10).
constexpr unsigned PlayerRecordBytes=0x80,StatusNameCapacity=40,StatusAbilities=16;
inline uintptr_t statusAddress(Ffx2Only name) {return address(0)+ffx2Rva(name);}
inline uintptr_t playerRecord(unsigned id) {return statusAddress(Ffx2Only::PlayerStatus)+id*PlayerRecordBytes;}

// Dressphere, EXP with the level growth factors, and HP/MP of one character.
struct StatusVitals {
    std::int32_t experience=-1,hp=0,mp=0,maxHp=0,maxMp=0;
    std::uint32_t growth=0,base=0,dressBytes=0;
    std::array<std::uint8_t,StatusNameCapacity> dress{};
};
// Eight stats (player record +0x2d) and up to 8 commands then 8 auto-abilities.
struct StatusPanel {
    std::uint32_t visible=0;
    std::array<std::uint8_t,8> stats{};
    struct Ability {std::uint32_t length=0;std::array<std::uint8_t,StatusNameCapacity> name{};};
    std::array<Ability,StatusAbilities> abilities{};
};

// The portrait getter passes the equipped dressphere (+0x36) through
// 0x21ddc0, which remaps it for classes 0..2.
inline unsigned equippedDress(unsigned id) {
    const auto raw=read<std::uint16_t>(playerRecord(id)+0x36,0xffff);
    if(raw<0x5000 || raw>0x5021) return 0;
    const auto cls=playerClass(id);
    if(cls>2) return raw;
    const auto slot=3u*(raw&0xfff)+cls;
    const auto mapped=read<std::uint16_t>(statusAddress(Ffx2Only::DressphereTextRemap)+2*slot,0xffff)&0xfff;
    return mapped<DresspheresPerClass?0x5000u|mapped:0;
}

// The character selector draws the dressphere, level, HP and MP. EXP and
// the growth factors come from the class record (characters 3..8 fold onto
// classes 0..2); growth records are 7 bytes with factors at +5.
inline void captureVitals(unsigned id,StatusVitals& out) {
    if(id>0x16) return;
    const auto cls=playerClass(id);
    const auto experience=read<std::int32_t>(playerRecord(cls)+0x14,-1);
    uintptr_t growth=0,end=0;
    const auto table=read<std::uint32_t>(statusAddress(Ffx2Only::PlayerGrowth),0);
    std::uint8_t factors[2]{};
    if(experience>=0 && ffx2TableRecord(table,cls,7,growth,end) && growth<=end && end-growth>=7 &&
       copy(growth+5,factors,sizeof factors)) {
        out.experience=experience;out.growth=factors[0];out.base=factors[1];
    }
    // 0x210410 bypasses the dressphere test for creatures (15 and up).
    // Others show dashes instead of vitals without a dressphere.
    if(id<15) {
        const auto dress=equippedDress(id);
        if(!dress || dress==0x5000) return;
        out.dressBytes=captureFfx2TableText(read<std::uint32_t>(statusAddress(Ffx2Only::KernelDressphereText),0),dress,
            TextNameField,out.dress.data(),static_cast<unsigned>(out.dress.size()));
    }
    std::int32_t values[4]{};
    if(!copy(playerRecord(id)+0x1c,values,sizeof values)) return;
    out.hp=values[0];out.mp=values[1];out.maxHp=values[2];out.maxMp=values[3];
}

// Commands 3xxx and 4xxx, auto-abilities 8xxx (0x225130).
inline uintptr_t statusAbilityTable(unsigned id) {
    switch(id>>12) {
    case 3: return read<std::uint32_t>(statusAddress(Ffx2Only::KernelAbilityText),0);
    case 4: return read<std::uint32_t>(statusAddress(Ffx2Only::KernelMonsterCommandText),0);
    case 8: return read<std::uint32_t>(statusAddress(Ffx2Only::KernelAutoAbilityText),0);
    default: return 0;
    }
}

// Displayed names only. A name with an unknown family or table is omitted.
inline void captureStatusAbilities(StatusPanel& out,uintptr_t ids,unsigned count,unsigned first) {
    if(!ids || ids>UINTPTR_MAX-16 || !count || count>8) return;
    std::uint16_t rows[8]{};
    if(!copy(ids,rows,count*sizeof rows[0])) return;
    for(unsigned i=0;i<count;++i) {
        auto& ability=out.abilities[first+i];
        ability.length=captureFfx2TableText(statusAbilityTable(rows[i]),rows[i],TextNameField,
            ability.name.data(),static_cast<unsigned>(ability.name.size()));
    }
}

// The Creature panel is the one whose draw callback (+0x10) is 0x36e260.
inline bool creaturePanel(uintptr_t panel) {
    return panel && panel<=UINTPTR_MAX-0x9c &&
        read<std::uint32_t>(panel+0x10,0)==statusAddress(Ffx2Only::CreatureStatusDraw);
}

// The Creature module publishes the new selection after resolving the
// roster. A stale panel returns false so the next input observation retries.
inline bool captureCreatureStatus(unsigned id,StatusPanel& out) {
    const uintptr_t panel=read<std::uint32_t>(statusAddress(Ffx2Only::CreatureStatusWindow),0);
    if(!creaturePanel(panel) || read<std::uint32_t>(panel+0x28,0)!=2 || read<std::uint32_t>(panel+0x5c,0)!=15 ||
       read<std::uint32_t>(statusAddress(Ffx2Only::CreatureSelection),~0u)!=id) return false;
    out.visible=copy(playerRecord(id)+0x2d,out.stats.data(),out.stats.size());
    const auto commands=read<std::uint32_t>(statusAddress(Ffx2Only::CreatureCommandCount),0);
    if(commands && commands<=8 && read<std::uint32_t>(panel+0x68+4*(commands-1),0)==15)
        captureStatusAbilities(out,statusAddress(Ffx2Only::CreatureCommands),commands,0);
    if(read<std::uint32_t>(panel+0x60,0)==15)
        captureStatusAbilities(out,statusAddress(Ffx2Only::CreatureAutoAbilities),
            read<std::uint32_t>(statusAddress(Ffx2Only::CreatureAutoCount),0),8);
    return true;
}

// Passive panels sit under the interactive picker: match draw ownership
// (+0x30) and steady phase (+6), not the input flag of the top panel.
inline bool statusPanelReady(Ffx2Only site,Ffx2Only draw) {
    const auto panel=statusAddress(site);
    return read<std::uint8_t>(panel+6,0)==1 && read<std::uint32_t>(panel+0x30,0)==statusAddress(draw);
}

// The Equip status panel: stats of the worn dressphere and the command and
// auto-ability lists the game draws beside it.
inline void captureEquipmentStatus(unsigned character,StatusPanel& out) {
    if(character>0x16 || !statusPanelReady(Ffx2Only::DressphereMenuPanel,Ffx2Only::StatusDraw)) return;
    const auto dress=equippedDress(character);
    if(dress<=0x5000) return; // 0x75d229 draws dashes.
    // 0x20c170 picks the part record for 0x5010..0x5017; 0x2113f0 only
    // redirects the three heroines and keeps the base record for part two.
    if(character<=2 && dress>=0x5010 && dress<=0x5017) {
        const auto part=(dress-0x5010)%3;
        if(part<2) character=3+2*character+part;
    }
    out.visible=copy(playerRecord(character)+0x2d,out.stats.data(),out.stats.size());
    const auto lists=statusAddress(Ffx2Only::StatusAbilityLists);
    if(statusPanelReady(Ffx2Only::GridNodePanel,Ffx2Only::StatusCommandDraw))
        captureStatusAbilities(out,read<std::uint32_t>(lists,0),read<std::uint32_t>(lists+8,0),0);
    if(statusPanelReady(Ffx2Only::GarmentGridChooserPanel,Ffx2Only::StatusAutoDraw))
        captureStatusAbilities(out,read<std::uint32_t>(lists+4,0),read<std::uint32_t>(lists+12,0),8);
}

// Preparation worker only. 0x217120 computes the displayed level from EXP.
inline unsigned statusLevel(const StatusVitals& v) {
    if(v.experience<0 || (!v.growth && !v.base)) return 0;
    for(int level=1;level<99;++level) {
        const int next=((level+1)*static_cast<int>(v.growth)+static_cast<int>(v.base))*level*level/10;
        if(next<=0 || v.experience<next) return static_cast<unsigned>(level);
    }
    return 99;
}

// Preparation worker only. "Gunner, level 12, HP 300/450, MP 20/30".
inline std::wstring vitalsDetail(const StatusVitals& v,const ffx2text::Charset& charset) {
    std::wstring line;
    if(v.dressBytes && v.dressBytes<=v.dress.size())
        line=ffx2text::menuLine(ffx2text::decode(v.dress.data(),v.dressBytes,charset));
    auto append=[&](const std::wstring& value) {
        if(!line.empty()) line+=L", ";
        line+=value;
    };
    if(const auto level=statusLevel(v)) append(L"level "+std::to_wstring(level));
    auto pair=[&](const wchar_t* label,int current,int maximum) {
        if(maximum>0 && current>=0 && current<=maximum)
            append(label+std::to_wstring(current)+L"/"+std::to_wstring(maximum));
    };
    pair(L"HP ",v.hp,v.maxHp);pair(L"MP ",v.mp,v.maxMp);
    return line;
}

// Preparation worker only. "Strength 10, ... Luck 5. Abilities. Fire, Cure".
inline std::wstring statusDetail(const StatusPanel& s,const ffx2text::Charset& charset) {
    if(!s.visible) return {};
    // Native label order at 0x9b62f8 and 0x36e4bb, values at 0x75d275 and 0x362881.
    constexpr unsigned order[]={0,1,4,6,2,3,5,7};
    constexpr const wchar_t* names[]={L"Strength",L"Defense",L"Agility",L"Evasion",L"Magic",L"Magic Defense",L"Accuracy",L"Luck"};
    std::wstring line;
    for(unsigned i=0;i<std::size(order);++i) {
        if(i) line+=L", ";
        line+=names[i];line+=L" ";line+=std::to_wstring(s.stats[order[i]]);
    }
    std::wstring abilities;
    for(const auto& ability:s.abilities) {
        if(ability.length<2 || ability.length>ability.name.size()) continue;
        const auto name=ffx2text::menuLine(ffx2text::decode(ability.name.data(),ability.length,charset));
        if(name.empty()) continue;
        abilities+=abilities.empty()?L"Abilities. ":L", ";
        abilities+=name;
    }
    if(!abilities.empty()) line+=L". "+abilities;
    return line;
}
}
#endif
