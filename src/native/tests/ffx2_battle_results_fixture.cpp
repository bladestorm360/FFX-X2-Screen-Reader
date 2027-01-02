// Run the production results worker, selection detail, and registered hotkeys
// against an owned synthetic reward. Never call an FFX native getter in X-2.
#include "../battle_reward_snapshot.hpp"
#include "../status_review.hpp"
#include "../profile.hpp"
#include "../ffx2_battle_events.hpp"
#include "../settings.hpp"
#include "../log_capture.hpp"
#include "test_copied_controls.hpp"
#include "test_speech_domains.hpp"
#include <chrono>
#include <cstdio>
#include <cstdlib>

namespace {
struct Key {void(*handler)(bool);bool(*available)();};
Key keys[256]{};
std::vector<std::wstring> spoken;
bool native=true,automatic=false;
unsigned checks=0;
using Clock=std::chrono::steady_clock;
Clock::time_point firstPrepared;
void require(bool ok,const char* message) {
    ++checks;
    if(!ok) {std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
void drain() {
    spoken.clear();native=false;ffx::drainSpeechDomainsForTest();native=true;
}
void press(unsigned vk,const wchar_t* expected) {
    const auto key=keys[vk];
    require(key.handler && key.available && key.available(),"results key is bound and available");
    key.handler(false);drain();
    require(spoken.size()==1 && spoken[0]==expected,"review speech matches selected row");
}
}
namespace ffx {
void hotkeyWhen(unsigned,void(*)(bool),bool(*)()) {std::abort();}
std::atomic<int> scene{0};
unsigned generation() {return 1;}
int setting(Setting s) {return s==Setting::Speech || (s==Setting::AutoDetail && automatic);}
uintptr_t address(unsigned) {std::abort();}
bool copy(uintptr_t,void*,size_t) {std::abort();}
bool hook(unsigned,Handler,Handler) {std::abort();}
bool outputDialogue(const std::wstring& text,bool,const char*,bool) {
    if(spoken.empty()) firstPrepared=Clock::now();
    require(!native,"results speech stays on worker");spoken.push_back(text);return true;
}
std::wstring menuIndex(unsigned,unsigned) {std::abort();}
bool battleResultsReviewActive() {std::abort();}
void refreshBattleResultReview() {}
void installGridStatus() {std::abort();}
TextRef planPlayerName(TextPlan&,int) {std::abort();}
TextRef planRecordName(TextPlan&,unsigned,unsigned) {std::abort();}
TextRef planMenuText(TextPlan&,int,unsigned) {std::abort();}
TextRef planEquippedItemName(TextPlan&,unsigned,bool) {std::abort();}
bool helpMenuContext() {std::abort();}
bool escMenuActive() {require(false,"X-2 results never read the FFX Escape menu");return false;}
bool sphereGridOpen() {std::abort();}
bool readCopiedTextDetail() {return false;}
void resetCopiedTextDetail() {}
void hotkeyChordWhen(unsigned vk,bool shift,void(*handler)(bool),bool(*available)(),bool) {
    require(!shift,"result keys use unmodified input");
    require(vk<256 && !keys[vk].handler,"review key registered once");keys[vk]={handler,available};
}
void formatLogCapture(LogCapture&,char*,size_t) {}
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* separator) {
    require(!native,"review text joins on preparation");
    std::wstring line;
    for(const auto& part:parts) if(!part.empty()) {
        if(!line.empty()) line+=separator;
        line+=part;
    }
    return line;
}
}
namespace {
bool presentBattleRewards(ffx::BattleRewardSnapshot reward) {
    using namespace ffx;
    reward.ticket=beginOwnedBattleReview();
    reward.episode=ffx2battle::episode.load();
    reward.automatic=automatic;
    return speechq::captureDomain(speechq::Ffx2BattleResultsDomain,reward,generation());
}
}
int main() {
    using namespace ffx;
    nativeProfile=NativeProfile::Ffx2;
    installTextPlans();
    installOwnedBattleReview([]{return true;});
    speechq::registerDomain(speechq::Ffx2BattleResultsDomain,ffx2battle::prepareRewards,nullptr);
    BattleRewardSnapshot reward;
    reward.exp=123;reward.gil=45;
    reward.gridCount=reward.dressCount=1;
    unsigned pos=0;
    for(unsigned i=0;i<74;++i) reward.charset[pos++]=i==1?'B':'A';
    for(unsigned i=0;i<118;++i) {reward.charset[pos++]=0xc3;reward.charset[pos++]=0xa9;}
    reward.gridName[0]=0x30;reward.gridBytes=2;
    reward.dressName[0]=0x31;reward.dressBytes=2;
    const auto opening=reward;
    const std::wstring heading=L"EXP, gil, and items earned.";
    const std::wstring totals=L"EXP earned: 123. Gil earned: 45";
    const auto full=totals+L". Garment Grid: A. Dressphere: B";
    require(presentBattleRewards(reward),"page accepted");
    reward={};drain();
    require(spoken==std::vector<std::wstring>{heading,totals},"Autodetail Off speaks only heading and original totals");
    press('I',(heading+L" "+full).c_str());
    require(speechq::fixture::lastDeliverable(),"explicit details are delivered while their results page is open");
    closeBattleReview();
    require(!speechq::fixture::lastDeliverable(),"explicit details prepared before Confirm retire with their page");
    require(presentBattleRewards(opening),"review page reopened");drain();
    keys['I'].handler(false);closeBattleReview();drain();
    require(spoken.empty(),"Confirm drops explicit details queued before preparation");
    require(presentBattleRewards(opening),"arrow review page reopened");drain();
    press(VK_DOWN,L"EXP earned: 123");press(VK_RIGHT,L"Gil earned: 45");
    press(VK_OEM_PERIOD,L"Garment Grid: A");press(VK_OEM_COMMA,L"Gil earned: 45");
    press(VK_UP,L"EXP earned: 123");press(VK_LEFT,heading.c_str());
    press(VK_UP,L"Dressphere: B");
    require(ffx::speechq::fixture::lastDeliverable(),"a row move is delivered while its page is open");
    closeBattleReview();
    require(!ffx::speechq::fixture::lastDeliverable(),"a row move prepared before the page closed is dropped at delivery");
    require(presentBattleRewards(opening),"page reopened");drain();
    keys[VK_UP].handler(false);
    closeBattleReview();drain();
    require(spoken.empty(),"closing the page drops a queued review move");
    require(!keys['I'].available() && !keys[VK_UP].available() && !readSelectionDetail(),"close releases movement and details");
    automatic=true;
    require(presentBattleRewards(opening),"automatic page accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,full},"Autodetail On includes both award names");
    closeBattleReview();drain();
    require(presentBattleRewards(opening),"late page accepted");
    closeBattleReview();drain();
    require(spoken==std::vector<std::wstring>{heading,full},"fast Confirm preserves accepted totals like FFX");
    require(ffx::speechq::fixture::lastDeliverable(),"the fast Confirm summary survives the page close at delivery");
    require(presentBattleRewards(opening),"old encounter page accepted");
    ++ffx2battle::episode;closeBattleReview();drain();
    require(spoken.empty(),"next encounter cannot replay a queued page");
    reward=opening;
    reward.ap[1].size=2;reward.ap[1].name[0]=0x31;reward.ap[1].count=7;
    reward.items[0].size=2;reward.items[0].name[0]=0x30;reward.items[0].count=2;
    reward.items[1].size=2;reward.items[1].name[0]=0x31;reward.items[1].count=1;
    reward.items[2].count=3;reward.items[2].id=0x2fff;
    const auto withAp=totals+L". B. AP earned: 7";
    const auto withItems=withAp+L". A x2. B x1. Garment Grid: A. Dressphere: B";
    require(presentBattleRewards(reward),"AP and loot accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,withItems},"AP and item quantities use shared results wording without an orphan quantity");
    automatic=false;
    require(presentBattleRewards(reward),"summary accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,withAp},"AP is a total with Autodetail off");
    press('I',(heading+L" "+withItems).c_str());
    press(VK_DOWN,L"EXP earned: 123");press(VK_RIGHT,L"Gil earned: 45");
    press(VK_DOWN,L"B. AP earned: 7");press(VK_DOWN,L"A x2");press(VK_DOWN,L"B x1");
    reward={};automatic=true;
    reward.gridCount=1; // Missing name data must not create a guessed row.
    require(presentBattleRewards(reward),"empty award page accepted");drain();
    require(spoken==std::vector<std::wstring>{heading,L"EXP earned: 0. Gil earned: 0"},"zero totals have no invented items");
    reward=opening;
    auto expected=totals;
    for(auto& row:reward.ap) {
        row.size=2;row.name[0]=0x31;row.count=5;expected+=L". B. AP earned: 5";
    }
    for(auto& row:reward.items) {
        row.size=2;row.name[0]=0x30;row.count=99;expected+=L". A x99";
    }
    expected+=L". Garment Grid: A. Dressphere: B";
    const auto start=Clock::now();
    require(presentBattleRewards(reward),"maximum page accepted");
    const auto copied=Clock::now();
    reward={};drain();
    const auto done=Clock::now();
    require(spoken==std::vector<std::wstring>{heading,expected},"maximum page preserves all 38 rows");
    auto ms=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
    std::printf("Battle 38 result rows (ms): capture %.3f, first prepared %.3f, all prepared %.3f\n",
        ms(start,copied),ms(start,firstPrepared),ms(start,done));
    press(VK_UP,L"Dressphere: B");press(VK_UP,L"Garment Grid: A");press(VK_UP,L"A x99");
    std::printf("FFX-2 battle results fixture: %u checks, 0 failures.\n",checks);
}
