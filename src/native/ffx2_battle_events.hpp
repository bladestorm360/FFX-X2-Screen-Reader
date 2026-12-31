#pragma once
#include "events.hpp"
#include "ffx2_menu_snapshot.hpp"
namespace ffx::ffx2battle {
enum class Observation : unsigned {Message,Popup,Death,Ready,Action,Status,Spherechange,Ap,Reward,GameOver,LevelUp};
struct EffectiveStatus {
    uint32_t flags;
    std::array<uint8_t,24> timed;
};
static_assert(sizeof(EffectiveStatus)==28);
struct Variable {
    int32_t number=0;
    unsigned type=~0u,length=0;
    std::array<uint8_t,128> text{};
};
struct Popup {
    uint8_t target,label,hits,extra;
    uint16_t command,flags;
    int32_t hp,mp,third;
};
static_assert(sizeof(Popup)==0x14 && offsetof(Popup,hp)==8);
struct Packet {
    Observation kind=Observation::Message;
    unsigned episode=0,length=0;
    std::array<uint8_t,256> text{};
    std::array<uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    Variable variables[2]{};
    Popup popup{};
    unsigned beforeHp=~0u,afterHp=0;
    EffectiveStatus oldStatus{},newStatus{};
    unsigned actor=0,target=0,id=0;
};
extern std::atomic<unsigned> episode;
// T, H and O review speech. Changes at encounter start and when results
// open, so combat review queued near the end never speaks over results.
extern std::atomic<unsigned> combatReview;
void installBattleEventSpeech();
bool post(Packet&,unsigned epoch);
void unresolved(const Event&,Observation,unsigned actor,unsigned id=0);
uintptr_t beginAlly(Event&,Observation);
void disarmBattleOutcome();
uintptr_t character(unsigned index);
uintptr_t commandTable(unsigned id);
void readyBefore(Event&);
void readyAfter(Event&);
void actionBefore(Event&);
void actionAfter(Event&);
void statusBefore(Event&);
void statusAfter(Event&);
void dressBefore(Event&);
void dressAfter(Event&);
void apBefore(Event&);
void apAfter(Event&);
void messageTick(Event&);
void popup(Event&);
void deathBefore(Event&);
void deathAfter(Event&);
void battleStart(Event&);
void resultsOpen(Event&);
void resultsUpdate(Event&);
void resetResults();
bool rewardsActive();
void installResultsReader();
void resetMenuFocus();
void hudBefore(Event&);
void hudAfter(Event&);
void hudRow(Event&);
void hudGauge(Event&);
void installPartyReader();
void installBattleFocus();
void commandOpen(Event&);
void commandHelp(Event&);
void commandCheck(Event&);
void targetInit(Event&);
void targetInput(Event&);
void gridTitle(Event&);
void gridUpdate(Event&);
void observeBattleOutcome(unsigned epoch);
}
