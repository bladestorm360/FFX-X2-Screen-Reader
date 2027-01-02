#if FFX2_SUPPORT
#include "ffx2_battle.hpp"
#include "events.hpp"
#include "vitals_text.hpp"

namespace ffx::ffx2battle {
unsigned targetIndices(std::uint32_t mask,std::array<unsigned,MaxTargets>& indices) {
    unsigned count=0;
    for(unsigned i=0;i<CharacterSlots && count<indices.size();++i)
        if(mask&(1u<<i)) indices[count++]=i;
    return count;
}

int ItemStock::available() const {
    if(!item) return -1;
    for(size_t i=0;i<ids.size();++i)
        if(ids[i]==item && counts[i]) return counts[i]-(reserved==item?1:0);
    return 0;
}

// The list draw at 0x356d2b and affordability check at 0x21a8bb
// both use 0x21acd0. One MP replaces half MP before the category test.
unsigned SkillCost::amount() const {
    if(!base || (status&0x2000)) return 0;
    const bool one=(passives&8)!=0,half=!one && (passives&4);
    const bool twice=(abilities&0x20) && (category==1 || category==2);
    const unsigned value=one?1:base;
    if(twice) return half?value:2*value;
    return half?(value+1)/2:value;
}

ffx2text::MenuSpeech commandSpeech(const std::string& actor,const std::string& name,const std::string& help,int quantity,unsigned mp) {
    const auto count=mp?mp:quantity>=0?static_cast<unsigned>(quantity):0;
    auto label=ffx2text::menuLine(name);
    if(!label.empty() && (mp || quantity>=0)) {
        label+=L", "+std::to_wstring(count);
        if(mp) label+=L" MP";
    }
    auto headline=join({ffx2text::menuLine(actor),label},L". ");
    return {headline,headline.empty()?std::wstring{}:ffx2text::menuLine(help)};
}

std::wstring targetSpeech(const std::vector<TargetText>& targets) {
    std::vector<std::wstring> parts;
    for(const auto& t:targets) {
        auto one=ffx2text::menuLine(t.name);
        if(one.empty()) continue;
        parts.push_back(battleTargetText(one,t.hp,t.maxHp,t.ally?1:0));
    }
    return ffx::join(parts,L", ");
}
}
#endif
