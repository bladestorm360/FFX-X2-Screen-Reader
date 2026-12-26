// Bevelle rail auto turn, game thread. The guide publishes the worker the
// current step heads for (bevelle_rail_plan.cpp). Each field input frame this
// file finds the enabled junction region the player stands in, reads its live
// arrow phase and start flag, and lets bevelleRailDecide choose the Confirm
// input. Every decision follows an observed native value; nothing is timed.
#include "bevelle_rail.hpp"
#include "bevelle_boarding.hpp"
#include "navigation_intents.hpp"
#include "text_plan.hpp"
#include "menu_list_text.hpp"
#include "pedestal.hpp"
#include "pedestal_rvas.hpp"
#include "utility_memory.hpp"
#include "navigation.hpp"
#include "field_controls.hpp"
#include "auto_walk.hpp"
#include "atel_resources.hpp"
#include "settings.hpp"
#include "mod_menu.hpp"
#include "utilities.hpp"
#include "events.hpp"
#include "runtime.hpp"
#include "log_capture.hpp"
#include <cstring>
namespace ffx {
namespace {
constexpr unsigned AtelShowMessage=0x4589f0,MessageWindows=0x14676b0;
// Native owner only. Window and text addresses are opaque identity witnesses.
struct PromptSource {unsigned worker=0,serial=0,epoch=0;};
struct PromptText {PromptSource source;uintptr_t window=0,text=0;};
PromptSource promptSource;
PromptText promptText;
BevelleRailObjective objective;
BevelleRailVisit visit;
BevelleRailReceipt receipt;
unsigned boardingMask=0;
bool reachedJunction=false,hooksReady=false;
// The field aggregator (0x471d10) rebuilds these words from device input each
// frame before this runs, as pedestal_input.cpp relies on, so an added bit
// lasts one frame and stopping needs no cleanup.
void addInput(unsigned rva,unsigned mask) {
    const auto bits=read<uint16_t>(address(rva));
    write<uint16_t>(address(rva),static_cast<uint16_t>(bits|mask));
}
void leave() {
    objective={};visit={};boardingMask=0;reachedJunction=false;
    setBevelleRailAutoActive(false);
}
// AtelShowMessage from the rail script interpreter: entry 6 of W40 and the
// three hub workers sets text 13 and shows window 0 at these code offsets.
void promptShow(Event& e) {
    if(!nativeGameThread()) return;
    e.before[0]=promptSource.worker;e.before[1]=promptSource.serial;e.before[2]=promptSource.epoch;
    promptSource={};
    if(e.epoch!=generation() || e.parentRva!=pedestal_rva::Interpreter || !e.args[0]) return;
    const auto worker=e.args[0];const auto local=read<uint16_t>(worker+0x2e,0xffff);
    if(local<40 || local>47 || read<uint16_t>(address(0xd2ca90),0xffff)!=306) return;
    unsigned showPc=0;
    switch(local) {
    case 40:showPc=0x1c786;break;
    case 45:showPc=0x1c9b9;break;
    case 46:showPc=0x1ca54;break;
    case 47:showPc=0x1caef;break;
    default:return;
    }
    const auto rejected=[&](const char* reason) {recordLog("bevelle rail prompt W%u unverified: %s",static_cast<unsigned>(local),reason);};
    const auto controller=read<uintptr_t>(address(0xf26ae8));const auto chunk=read<uintptr_t>(worker+4);
    if(!controller || !chunk || read<uintptr_t>(controller+0x48)!=chunk) return rejected("chunk");
    AtelIdentity identity;
    if(!readyAtelIdentity(chunk,identity) || std::strcmp(identity.name,"bvyt1100") || identity.length!=118582 ||
        identity.checksum!=0x751a06ec || identity.workers!=58) return rejected("identity");
    unsigned header=0;
    if(!readyAtelWorkerHeader(chunk,local,header) || read<uintptr_t>(worker)!=chunk+header) return rejected("header");
    const auto signal=read<uintptr_t>(worker+0x90);const auto level=read<uint8_t>(worker+0x32,0xff);
    if(!signal || level>8 || read<uint16_t>(signal+8,0xffff)!=6 || (read<uint8_t>(signal+0xe)&15)!=level) return rejected("signal");
    const auto pc=read<uintptr_t>(worker+0x12c+level*0x4c+0x18);
    if(pc!=chunk+identity.codeOffset+showPc) return rejected("code offset");
    promptSource={local,identity.span.serial,e.epoch};
}
void promptShown(Event& e) {
    if(nativeGameThread()) promptSource={static_cast<unsigned>(e.before[0]),static_cast<unsigned>(e.before[1]),static_cast<unsigned>(e.before[2])};
}
void promptInstalled(Event& e) {
    if(!nativeGameThread() || e.args[0]!=0) return;
    promptText={};
    if(e.epoch!=generation() || e.parentRva!=AtelShowMessage || promptSource.epoch!=e.epoch || !promptSource.worker) return;
    const auto window=read<uintptr_t>(address(MessageWindows));
    if(window) promptText={promptSource,window,read<uintptr_t>(window+0x94)};
}
void promptClosed(Event& e) {
    if(!nativeGameThread() || e.args[0]!=0) return;
    // AtelShowMessage closes window 0 right after installing the prompt
    // (live 2026-11-18). Only a close from outside the show call retires it.
    if(e.parentRva!=AtelShowMessage) promptText={};
}
// The verified prompt still owns window 0 with the same text.
unsigned visiblePrompt(const UtilityScript& script) {
    if(!promptText.text || promptText.source.epoch!=generation() || promptText.source.serial!=script.allocationSerial) return 0;
    const auto window=read<uintptr_t>(address(MessageWindows));
    if(window!=promptText.window || read<uintptr_t>(window+0x94)!=promptText.text) return 0;
    return promptText.source.worker;
}
// The enabled junction region (type 3, channel 8, entry 5) that holds the player.
unsigned junctionRegion(const UtilityScript& script,Point player) {
    for(unsigned local=40;local<=50;++local) {
        if(bevelleRailWanted(local,objective.objective)<0) continue;
        uintptr_t worker=0;
        if(!captureUtilityWorker(script,local,worker) || read<uint8_t>(read<uintptr_t>(worker))!=3) continue;
        const auto zone=interactionZone(worker,8);
        if(!zone.valid || !inInteractionZone(zone,player)) continue;
        const auto facts=captureNativeInteractionFacts(worker,EntryMask{});
        if((facts.channels&8) && facts.entries[3]==5) return local;
    }
    return 0;
}
// The player may still perform the ordinary W38 boarding direction. It
// authorizes no other movement, action or later junction in this request.
unsigned ownedBoardInput(const UtilityScript& script,int node,int pedestal,Point player,unsigned logical) {
    if(reachedJunction || !logical || (logical&0x0fff)) return 0;
    if(boardingMask) return logical==boardingMask?boardingMask:0;
    const auto* stop=bevelleStop(node,pedestal);
    if(!stop) return 0;
    const unsigned direction=stop->input[0]==L'L'?0x8000u:stop->input[0]==L'U'?0x1000u:0x4000u;
    if(logical!=direction) return 0;
    uintptr_t worker=0;
    if(!captureUtilityWorker(script,38,worker) || read<uint8_t>(read<uintptr_t>(worker))!=3) return 0;
    const auto facts=captureNativeInteractionFacts(worker,EntryMask{});
    if(!(facts.channels&8) || facts.entries[3]!=stop->entry) return 0;
    const auto zone=interactionZone(worker,8);
    return zone.valid && distanceXZ(zone.center,stop->center)<=.1 && inInteractionZone(zone,player)?direction:0;
}
}
void retireBevelleRail() {if(nativeGameThread()) leave();}
void updateBevelleRail() {
    if(!hooksReady || !nativeGameThread()) return;
    BevelleRailObjective latest;
    if(readBevelleRailObjective(latest) && receipt.claim(latest,generation(),bevelleRailInputRevision())) {
        leave();objective=latest;
    }
    if(!objective.objective) return;
    if(objective.epoch!=generation() || objective.intent!=nav::navigationIntentRevision() ||
        objective.setting!=settingRevision(Setting::AutoWalk) || !setting(Setting::AutoWalk) ||
        !nativeReaderResourcesReady() || !gameFocused() || scene || modMenuActive() ||
        utilityConsoleActive() || inBattle() || read<uint16_t>(address(0xd2ca90),0xffff)!=306) {leave();return;}
    UtilityScript script;
    if(!pedestalScript(7,script) || script.chunk!=objective.chunk || script.allocationSerial!=objective.serial) {leave();return;}
    int node=0,pedestal=0;
    if(!captureUtilityValue(script,0x0c000008,1,0,node) || !captureUtilityValue(script,0x0c000009,1,0,pedestal) ||
        bevelleRailDestination(objective.objective,node,pedestal)) {leave();return;}
    const auto player=playerPosition();
    const auto raw=read<uint16_t>(address(pedestal_rva::Held));
    const auto pressed=read<uint16_t>(address(pedestal_rva::Pressed));
    if(pedestalLogicalInput(raw|pressed)&0x0fff) {leave();return;}
    const auto inputRevision=bevelleRailInputRevision();
    if(inputRevision!=objective.input) {
        const auto board=ownedBoardInput(script,node,pedestal,player,pedestalLogicalInput(raw));
        if(!board) {leave();return;}
        boardingMask=board;objective.input=inputRevision;
    }
    if(boardingMask && !(pedestalLogicalInput(raw)&boardingMask)) boardingMask=0;
    setBevelleRailAutoActive(true);
    const auto local=junctionRegion(script,player);
    const bool message=nativeVisibleMessageText();
    const auto prompt=message?visiblePrompt(script):0;
    if(message && (!local || prompt!=local)) {leave();return;}
    if(!local) {visit={};return;}
    reachedJunction=true;
    if(boardingMask) {leave();return;}
    BevelleRailFrame frame;frame.worker=local;frame.objective=objective.objective;frame.inputRevision=inputRevision;
    int phase=-1,accepted=1;
    const auto binding=bevelleRailPhaseBinding(local);
    if((binding && !captureUtilityValue(script,binding,1,0,phase)) ||
        !captureUtilityValue(script,local==40?0x0c000014:0x0c00002c,1,0,accepted)) {visit={};return;}
    frame.phase=phase;frame.accepted=accepted!=0;
    // At a hub, the lower-rail junction this objective turns at sets the departure.
    unsigned lower=0;
    if(local>=45 && local<=47) for(unsigned j=48;j<=50 && !lower;++j) if(bevelleRailWanted(j,objective.objective)>=0) lower=j;
    if(lower && !captureUtilityValue(script,bevelleRailPhaseBinding(lower),1,0,frame.lowerPhase)) {visit={};return;}
    frame.message=message;
    frame.promptOwned=message && prompt==local;
    const bool announced=visit.announced;
    const auto input=bevelleRailDecide(visit,frame);
    if(input==BevelleRailInput::None) return;
    const auto mask=pedestalConfirmMask();
    if(!mask || (mask&raw) || pedestalLogicalInput(mask)!=0x20 || !nativeReaderResourcesReady() ||
        inputRevision!=bevelleRailInputRevision() || objective.intent!=nav::navigationIntentRevision()) {leave();return;}
    if(!announced && visit.worker==local) {
        visit.announced=true;
        if(const auto cue=bevelleRailCue(local,objective.objective,menuLanguageIndex(nativeMenuLanguage()))) {
            TextPlan plan;prepareTextPlan(plan,"bevelle-rail",false);
            plan.headline=planLiteral(plan,cue);commitTextPlan(plan);
        }
        recordLog("bevelle rail auto confirm W%u phase %d objective W%u",local,phase,objective.objective);
    }
    if(input==BevelleRailInput::Press && lower)
        recordLog("bevelle rail hub W%u departs: W%u value %d changed %u frames ago, hub phase %u frames in",
            local,lower,frame.lowerPhase,visit.lowerAge,visit.wantedAge);
    addInput(pedestal_rva::Held,mask);
    if(input==BevelleRailInput::Press) addInput(pedestal_rva::Pressed,mask);
}
void installBevelleRail() {
    const bool source=hook(AtelShowMessage,promptShow,promptShown);
    const bool installed=hook(0x4b8980,nullptr,promptInstalled);
    const bool closed=hook(0x4b8510,nullptr,promptClosed);
    hooksReady=source && installed && closed;
}
}
