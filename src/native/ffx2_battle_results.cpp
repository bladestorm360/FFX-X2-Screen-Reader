#if FFX2_SUPPORT
#include "ffx2_battle.hpp"
#include "ffx2_battle_events.hpp"
#include "ffx2_scan.hpp"
#include "ffx2_table_text.hpp"
#include "battle_reward_snapshot.hpp"
#include "settings.hpp"
#include "profile.hpp"

namespace ffx::ffx2battle {
namespace {
uintptr_t at(Ffx2Only site) {return address(0)+ffx2Rva(site);}
unsigned resultsEpoch=0;
bool resultsPending=false;
std::array<uint8_t,3> levelMarkers{};
unsigned promptPhase=0;
BattleRewardSnapshot rewards;
struct ApCapture {
    BattleRewardRow row;
    unsigned last=0;
    bool failed=false;
};
std::array<ApCapture,9> earned{};
unsigned apEpoch=0;

void endResults() {
    if(resultsEpoch) closeBattleReview();
    resultsEpoch=0;resultsPending=false;promptPhase=0;
}
bool submitRewards() {
    return speechq::captureDomain(speechq::Ffx2BattleResultsDomain,rewards,resultsEpoch);
}
bool reviewAvailable() {
    return rewardsActive() && !resultsPending && read<unsigned>(at(Ffx2Only::BattleResultsState),~0u)<0x18;
}

}
bool rewardsActive() {return resultsEpoch && resultsEpoch==generation() && ffx2MainStory();}
void resetResults() {
    endResults();earned={};apEpoch=0;
}
void installResultsReader() {
    installOwnedBattleReview(reviewAvailable);
    speechq::registerDomain(speechq::Ffx2BattleResultsDomain,prepareRewards,nullptr);
}

void apBefore(Event& e) {
    if(e.args[0]>=earned.size()) return;
    const auto actor=beginAlly(e,Observation::Ap);
    if(!actor) return;
    if(apEpoch!=e.epoch) {earned={};apEpoch=e.epoch;}
    auto& sample=earned[e.args[0]];
    if(sample.failed) {e.before[0]=0;return;}
    if(!copy(actor+0x670,e.copied.data(),4)) {
        e.before[0]=0;sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);
    }
}
void apAfter(Event& e) {
    if(!e.before[0] || static_cast<unsigned>(e.before[1])!=episode.load() || apEpoch!=e.epoch) return;
    const auto actor=character(e.args[0]);
    auto& sample=earned[e.args[0]];
    auto& row=sample.row;
    unsigned current=0;
    if(!actor || actor!=static_cast<uintptr_t>(e.before[0]) || read<uint16_t>(actor+IdOffset,0xffff)!=e.before[2] ||
       !copy(actor+0x670,&current,4) || current<e.copied[0] ||
       (row.size && (row.id!=static_cast<unsigned>(e.before[2]) || sample.last!=e.copied[0]))) {
        sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);return;
    }
    if(current==e.copied[0]) return;
    if(!row.size) {
        row.id=static_cast<unsigned>(e.before[2]);
        row.size=captureFfx2Encoded(actor+NameOffset,row.name.data(),NameBytes);
        if(!row.size) {sample.failed=true;unresolved(e,Observation::Ap,e.args[0]);return;}
    }
    sample.last=current;row.count+=current-e.copied[0];
}
namespace {
struct RewardList {
    uint16_t count,ids[8],amounts[8];
};
static_assert(sizeof(RewardList)==0x22);
void captureItems(const Event& e,uintptr_t base) {
    // 2249ac dispatches by high nibble. The three result lists retain
    // full item, accessory and key item IDs, in that order.
    constexpr unsigned categories[]={2,9,7};
    for(unsigned i=0;i<_countof(categories);++i) {
        RewardList list{};
        if(!copy(base+0x11c+i*sizeof list,&list,sizeof list) || list.count>8) {
            unresolved(e,Observation::Reward,i,list.count);continue;
        }
        if(!list.count) continue;
        const auto table=ffx2KernelTextTable(categories[i]<<12);
        for(unsigned j=0;j<list.count;++j) {
            auto& row=rewards.items[i*8+j];
            row.id=list.ids[j];row.count=list.amounts[j];
            if(!row.count || row.count>99 || (row.id>>12)!=categories[i]) {
                unresolved(e,Observation::Reward,i,row.id);row={};continue;
            }
            row.size=captureFfx2TableText(table,row.id,ffx2menu::TextNameField,row.name.data(),
                static_cast<unsigned>(row.name.size()));
        }
    }
}
}
void resultsOpen(Event& e) {
    if(!ffx2MainStory()) return;
    closeScan();
    endResults();
    if(e.args[1]!=2) return;
    ++combatReview;
    // Observe the native reset at 0x371560. A banner already at 15 on
    // entry belongs to the previous results, even after a queue retry.
    for(unsigned i=0;i<levelMarkers.size();++i)
        levelMarkers[i]=read<uint8_t>(at(Ffx2Only::ResultLevelMarkers)+i,0xff);
    const auto base=at(Ffx2Only::BattleRewards);
    rewards={};
    uint16_t grid[2]{},dress[2]{};
    if(!copy(base,&rewards.exp,4) || !copy(base+4,&rewards.gil,4)) {
        unresolved(e,Observation::Reward,0);return;
    }
    if(!copy(base+0x182,dress,sizeof dress)) unresolved(e,Observation::Reward,3);
    if(!copy(base+0x1a4,grid,sizeof grid)) unresolved(e,Observation::Reward,4);
    rewards.gridCount=grid[0];rewards.dressCount=dress[0];
    rewards.gridId=grid[1];rewards.dressId=dress[1];
    if(apEpoch==e.epoch) for(unsigned i=0;i<earned.size();++i)
        if(!earned[i].failed) rewards.ap[i]=earned[i].row;
    captureItems(e,base);
    if(captureFfx2Charset(rewards.charset)) {
        if(grid[0]==1 && (grid[1]>>12)==6) rewards.gridBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelGridText)),
            grid[1]&0xfff,ffx2menu::TextNameField,rewards.gridName.data(),static_cast<unsigned>(rewards.gridName.size()));
        // The results getter passes character -1, bypassing the party remap.
        if(dress[0]==1 && (dress[1]>>12)==5 && (dress[1]&0xfff)<=0x21)
            rewards.dressBytes=captureFfx2TableText(read<uintptr_t>(at(Ffx2Only::KernelDressphereText)),
            dress[1]&0xfff,ffx2menu::TextNameField,rewards.dressName.data(),static_cast<unsigned>(rewards.dressName.size()));
    }
    disarmBattleOutcome();
    rewards.ticket=beginOwnedBattleReview();
    rewards.automatic=setting(Setting::AutoDetail)!=0;
    rewards.episode=episode.load();
    resultsEpoch=e.epoch;resultsPending=!submitRewards();
}
// The result renderer indexes the first three roster entries. A marker
// starts at FF, resets to zero on level gain and saturates at 15 on skip.
static void resultLevels(unsigned epoch) {
    const unsigned count=read<unsigned>(at(Ffx2Only::ResultMemberCount));
    if(!count || count>levelMarkers.size() || count>read<unsigned>(at(Ffx2Only::CharacterRosterCount))) return;
    for(unsigned i=0;i<count;++i) {
        const auto frame=read<uint8_t>(at(Ffx2Only::ResultLevelMarkers)+i,0xff);
        if(frame>15) continue;
        if(levelMarkers[i]==0xff || (!frame && levelMarkers[i])) {
            const auto id=read<std::uint8_t>(read<uintptr_t>(at(Ffx2Only::CharacterRoster)+4*i),0xff);
            Packet p;p.kind=Observation::LevelUp;
            p.length=captureFfx2CharacterName(id,p.text.data(),NameBytes);
            if(!p.length || !post(p,epoch)) continue;
        }
        levelMarkers[i]=frame;
    }
}
void resultsUpdate(Event& e) {
    if(!resultsEpoch) return;
    // State 0x18 dispatches the terminal close callback. It can remain in the
    // state word after the update function stops running.
    const auto phase=read<unsigned>(at(Ffx2Only::BattleResultsState),~0u);
    if(resultsEpoch!=e.epoch || !ffx2MainStory() || phase>=0x18) {
        endResults();return;
    }
    if(resultsPending) resultsPending=!submitRewards();
    if(resultsPending) return;
    if(phase==9 || phase==13 || phase==14) resultLevels(e.epoch);
    // The first prompt may be Next or Exit. Read the same text as the draw
    // routine only while the corresponding Confirm state owns it.
    if((phase!=14 && phase!=19) || !read<uint16_t>(at(Ffx2Only::ResultPromptVisible))) {
        promptPhase=0;return;
    }
    if(promptPhase!=phase) {
        Packet p;
        p.length=captureFfx2Encoded(read<uintptr_t>(at(Ffx2Only::ResultPrompt)),p.text.data(),static_cast<unsigned>(p.text.size()));
        if(p.length && post(p,e.epoch)) promptPhase=phase;
    }
}
}
#endif
