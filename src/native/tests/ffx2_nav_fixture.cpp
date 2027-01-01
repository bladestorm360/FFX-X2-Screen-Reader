#include "../ffx2_nav.hpp"
#include "../ffx2_nav_names.hpp"
#include "../ffx2_lm.hpp"
#include "../ffx2_lm_grid.hpp"
#include "../ffx2_atel.hpp"
#include "../ffx2_table_text.hpp"
#include "../ffx2_nav_walk.hpp"
#include "../ffx2_gagazet_route.hpp"
#include "../nav_audio.hpp"
#include "../nav_field.hpp"
#include "../wall_cues.hpp"
#include "../navigation_capture.hpp"
#include "../camera_direction.hpp"
#include "../log_capture.hpp"
#include "../settings.hpp"
#include "../text_plan.hpp"
#include "../speech_domains.hpp"
#include <algorithm>
#include <cstdio>
#include <chrono>
#include <cstring>
#include <fstream>
#include <map>

#if FFX2_SUPPORT
#include "ffx2_focus_output.hpp"
void runCrowdRouteFixture(void (*check)(bool,const char*));
namespace {
using namespace ffx;
std::vector<uint8_t> memory(0x1960000);
unsigned epoch=1,arrivals=0,checks=0;
bool owner=true,automatic=false,focused=true,menuOpen=false,nativeMenuOpen=false;
bool beacon=false,walls=false,arrivalSound=true,hideUnreachable=false;
NavAudioState lastAudio;
unsigned chimes=0;
bool navigationCaptureAllowed=true,autodetail=true;
std::map<uintptr_t,std::vector<uint8_t>> lmMenuMemory;
unsigned failedHook=0;
Handler withdrawDuringFilter=nullptr;
struct Site {Handler before,after;};
std::map<unsigned,Site> sites;
std::map<unsigned,void(*)(bool)> keys;
std::map<unsigned,bool(*)()> guards;
std::map<unsigned,void(*)(bool)> shifted;
void prepare(const speechq::Header&,const std::wstring&);
std::map<unsigned,speechq::DomainHandler> receivers;
unsigned packetDomain=0;
speechq::Header header;
std::wstring packet,spoken;
struct SpeechCall { std::wstring text; bool interrupt; };
std::vector<SpeechCall> speechCalls;
std::string logged;
uintptr_t ptr(unsigned index) {return reinterpret_cast<uintptr_t>(memory.data()+index);}
uintptr_t target(Ffx2Only key) {return ptr(ffx2Rva(key));}
template<class T> void put(uintptr_t p,T v) {std::memcpy(reinterpret_cast<void*>(p),&v,sizeof v);}
void check(bool ok,const char* name) {
    ++checks;if(!ok) {std::fprintf(stderr,"FAIL: %s\n",name);std::exit(1);}
}
void oneSpeech(const wchar_t* text,const char* name) {
    check(speechCalls.size()==1 && speechCalls[0].text==text && speechCalls[0].interrupt,name);
}
void headingAndRow(const std::wstring& heading,const wchar_t* rowPrefix,const char* name) {
    check(speechCalls.size()==2 && speechCalls[0].text==heading && speechCalls[0].interrupt &&
        speechCalls[1].text.find(rowPrefix)==0 && !speechCalls[1].interrupt,name);
}
constexpr unsigned Actors=0x10000,Workers=0x16000,Chunk=0x20000,Camera=0x26000,Root=0x28000;
void sceneData() {
    using Key=Ffx2Only;
    const auto ctrl=target(Key::FieldController),w=ptr(Workers),chunk=ptr(Chunk);
    put(ctrl,uint8_t{3});put(ctrl+0xc,uint16_t{2});put(ctrl+0x14,uint16_t{1});put(ctrl+0x1c,w);
    put(target(Key::FieldSave),uint16_t{185});put(target(Key::ControlledActor),ptr(Actors));
    put(target(Key::FieldActors),ptr(Actors));put(target(Key::FieldActorCount),2u);
    put(ptr(Actors)+2,uint8_t{1});put(ptr(Actors)+0x910+2,uint8_t{1});put(ptr(Actors)+0x910+0xc,30.f);
    put(ptr(Actors)+0x910+4,ptr(0x2a000));std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"n303",5);
    put(target(Key::FieldCamera),ptr(Camera));put(ptr(Camera)+0x68,1.f);
    put(chunk,5931u);put(chunk+0x34,uint16_t{13});put(chunk+0xc,0x200u);
    std::memcpy(reinterpret_cast<void*>(chunk+0x200),"lchb0200",9);
    put(chunk+0x38,0x90u);put(chunk+0x90,uint8_t{1});
    put(chunk+0x98,uint16_t{8});
    put(chunk+0xb0,0x300u);put(chunk+0x30,0x400u);put(chunk+0x400,uint8_t{0xd8});
    put(w,chunk+0x90);put(w+4,chunk);put(w+0x34,uint16_t{0x80});put(w+0xaa,uint8_t{1});
    put(w+0xab,uint8_t{1});put(w+0x9c,ptr(Actors)+0x910);
    put(w+0x40,-1);put(ptr(Actors)+0x910+0x198,255);
    put(w+0x558,30.f);put(w+0x558+0x40,20.f);put(w+0x558+0x2c,-1.f);put(w+0x558+0x3c,3.14f);
    const auto line=w+0xb98;
    put(chunk+0x38+10*4,0xc0u);put(chunk+0xc0,uint8_t{2});put(line,chunk+0xc0);put(line+4,chunk);
    put(chunk+0xc8,uint16_t{8});
    put(line+0x2e,uint16_t{10});put(line+0x34,uint16_t{0x80});put(line+0xab,uint8_t{0x10});
    put(line+0x558,-4.f);put(line+0x560,12.f);put(line+0x588,4.f);put(line+0x590,12.f);
    const auto root=ptr(Root),data=root+0x30,tri=root+0x80,vtx=root+0xc0;
    put(target(Key::FloorRoot),root);put(root+0x1c,data);put(root+0x18,vtx);put(root+0xa,int16_t{3});
    put(data+8,int16_t{1});put(data+0xc,tri);put(target(Key::FloorCount),1);
    put(target(Key::FloorTriangles),tri);put(target(Key::FloorVertices),vtx);put(target(Key::FloorScale),1.f);
    put(tri,RawNavigationTriangle{{0,1,2},{-1,-1,-1},0});
    put(vtx,RawNavigationVertex{{-100,0,-100,0}});put(vtx+8,RawNavigationVertex{{100,0,-100,0}});
    put(vtx+16,RawNavigationVertex{{0,0,100,0}});
    const uint8_t move[]={0x55,0x8b,0xec,0x83,0xec,0x20},pad[]={0x6a,0,0x6a,0,0x6a,0},disable[]={0x55,0x8b,0xec,0x83,0xec,0x10};
    std::memcpy(reinterpret_cast<void*>(target(Key::FieldMovement)),move,sizeof move);
    std::memcpy(reinterpret_cast<void*>(target(Key::FieldPadSample)),pad,sizeof pad);
    std::memcpy(reinterpret_cast<void*>(target(Key::DisableFieldControl)),disable,sizeof disable);
    std::memcpy(reinterpret_cast<void*>(target(Key::FieldShowSprite)),ffx2atel::ShowSpriteCode,sizeof ffx2atel::ShowSpriteCode);
}
void command(unsigned vk,bool shift=false) {
    packet.clear();spoken.clear();speechCalls.clear();(shift?shifted:keys).at(vk)(shift);
    if(!packet.empty()) {owner=false;prepare(header,packet);owner=true;}
}
void chaseLine(const char* script,unsigned length,uint16_t workers,uint16_t local) {
    const auto ctrl=target(Ffx2Only::FieldController),w=ptr(0x430000),chunk=ptr(0x400000);
    put(ctrl+0xc,uint16_t{1});put(ctrl+0x14,uint16_t{0});put(ctrl+0x18,uint16_t{1});put(ctrl+0x1c,w);
    put(chunk,length);put(chunk+0x34,workers);put(chunk+0xc,0x240u);
    std::memcpy(reinterpret_cast<void*>(chunk+0x240),script,std::strlen(script)+1);
    put(chunk+0x38+4*local,0x130u);put(chunk+0x130,uint8_t{5});put(chunk+0x138,uint16_t{5});
    put(w,chunk+0x130);put(w+4,chunk);put(w+0x2e,local);put(w+0x34,uint16_t{0x80});put(w+0xab,uint8_t{0x10});
    put(w+0x284,-4.f);put(w+0x284+8,12.f);put(w+0x284+0x30,4.f);put(w+0x284+0x38,12.f);
    put(w+0x284+0x28,uint16_t{0xffff});
}
double timedRoute() {
    const auto start=std::chrono::steady_clock::now();
    command(VK_OEM_5);
    check(spoken.find(L"north")!=spoken.npos,"timed request produced connected route speech");
    return std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count();
}
// Synthetic strings use a different character order from the retail font.
const std::string fieldAlphabet=" ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!?,/:.()-@_";
constexpr uint8_t talkMessage[]={0xae,0,0,0xae,0,0,0xd8,0x64,0,0xae,0,0,0xae,0,0,0xd8,0x6a,0,0x3c};
void writeText(uintptr_t p,const char* value,uint8_t end) {
    while(*value) put(p++,static_cast<uint8_t>(0x30+fieldAlphabet.find(*value++)));
    put(p,end);
}
void namedTalkActor(const char* name) {
    std::string font=fieldAlphabet;
    for(unsigned i=0;i<118;++i) font+="\xc3\xa9";
    check(font.size()==ffx2menu::EnglishCharsetBytes,"synthetic field charset size");
    std::memcpy(reinterpret_cast<void*>(ptr(0x30000)),font.data(),font.size());
    put(target(Ffx2Only::Charset),ptr(0x30000));
    const auto ctrl=target(Ffx2Only::FieldController),messages=ptr(0x31000),bank=ptr(0x32000);
    put(ctrl+0x34,messages);put(messages,8u);put(messages+4,8u);
    put(target(Ffx2Only::TextBanks),bank);put(bank+0x18,bank+0x100);
    put(bank+0x100,uint16_t{4});
    writeText(bank+0x104,name,0);
    put(ptr(Workers)+0xb98+0xab,uint8_t{0}); // Only the talk actor.
    std::memcpy(reinterpret_cast<void*>(ptr(Chunk)+0x400),talkMessage,sizeof talkMessage);
    put(messages+8,uint8_t{0x19});put(messages+9,uint8_t{0x30});put(messages+10,uint8_t{3});
}
#include "ffx2_nav_destination_fixture.inc"

// Original-floor replay prepared by ffx2_luca_replay.py or ffx2_gagazet_replay.py.
void replayCrossing(const char* filename) {
    std::ifstream file(filename,std::ios::binary);
    const auto take=[&](void* destination,size_t length) {
        file.read(static_cast<char*>(destination),length);check(file.good(),"complete dock replay input");
    };
    uint32_t dock,faces,vertices;float scale,coordinates[9];
    take(&dock,4);take(&faces,4);take(&vertices,4);take(&scale,4);take(coordinates,sizeof coordinates);
    const bool ruins=dock==56 || dock==58 || dock==60;
    check((ruins || (dock>=1 && dock<=3)) && faces && faces<=32767 && vertices && vertices<=32767,"crossing replay bounds");
    const char* scripts[]={"open0100","open0200","open0300"};
    constexpr unsigned lengths[]={6549,14241,34372};constexpr uint16_t totals[]={19,26,30},locals[]={14,23,28};
    if(ruins) chaseLine("mtgz1200",96297,107,static_cast<uint16_t>(dock));
    else chaseLine(scripts[dock-1],lengths[dock-1],totals[dock-1],locals[dock-1]);
    const auto data=ptr(Root)+0x30,tri=ptr(0x500000),vtx=ptr(0x600000),g=ptr(0x430000)+0x284;
    put(data+8,static_cast<int16_t>(faces));put(data+0xc,tri);put(ptr(Root)+0xa,static_cast<int16_t>(vertices));
    put(ptr(Root)+0x18,vtx);put(target(Ffx2Only::FloorCount),faces);put(target(Ffx2Only::FloorTriangles),tri);
    put(target(Ffx2Only::FloorVertices),vtx);put(target(Ffx2Only::FloorScale),scale);
    take(reinterpret_cast<void*>(tri),16*faces);take(reinterpret_cast<void*>(vtx),8*vertices);
    std::memcpy(reinterpret_cast<void*>(ptr(Actors)+0xc),coordinates,12);
    put(ptr(Actors)+0x838,int16_t{-1}); // Location seeds the shared floor search.
    std::memcpy(reinterpret_cast<void*>(g),coordinates+3,12);std::memcpy(reinterpret_cast<void*>(g+0x30),coordinates+6,12);
    Event event;event.epoch=epoch;sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after(event);
    command(VK_OEM_3);command(VK_OEM_5);
    std::printf("Crossing %u, %u faces, %u vertices: %ls\n",dock,faces,vertices,spoken.c_str());
    if(ruins) {
        const auto name=dock==56?L"Jump point. ":dock==58?L"Climb point. ":L"Drop point. ";
        check(spoken.find(name)==0,"route reaches the tutorial from the same side of the gap");
        return;
    }
    check(spoken.find(dock==3?L"Boss approach. ":L"Continue chase. ")==0,"entrance to authored progression line has a route");
    automatic=true;command(VK_OEM_5);
    check(spoken.find(L"Auto walk. ")==0,"original dock path accepted for assisted movement");
    const auto axis=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    const auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    unsigned steps=0;
    for(;steps<2000 && spoken!=L"Arrived.";++steps) {
        put(target(Ffx2Only::FieldAxes),uint16_t{0x8080});tick(event);axis(event);
        const auto stick=read<uint16_t>(target(Ffx2Only::FieldAxes));
        // Fixed camera looks down +Z. The fixture advances only its own player record.
        coordinates[0]+=(static_cast<int>(stick>>8)-128)*.01f;
        coordinates[2]+=(128-static_cast<int>(stick&255))*.01f;
        std::memcpy(reinterpret_cast<void*>(ptr(Actors)+0xc),coordinates,12);
    }
    check(spoken==L"Arrived.","assisted field samples cross the authored line");
    std::printf("Dock %u crossed after %u simulated pad samples.\n",dock,steps);
}
// The moving-target cases share the same synthetic native scene and worker boundary.
#include "ffx2_nav_moving_fixture.inc"
#include "ffx2_nav_control_log.inc"
#include "ffx2_nav_homing_fixture.inc"
#include "ffx2_nav_parity.inc"
#include "ffx2_nav_field_names.inc"
#include "ffx2_chapter1_fixture.inc"
#include "ffx2_chapter2_fixture.inc"
#include "ffx2_chapter3_fixture.inc"
#include "ffx2_chapter4_fixture.inc"
#include "ffx2_chapter5_fixture.inc"
#include "ffx2_lm_checks.inc"
}
namespace ffx {
// Link the production cue owners, but fail on any FFX memory or hook path.
std::atomic<int> scene{0};
bool hookSnapshot(unsigned,Handler,Handler){check(false,"no FFX wall hook");return false;}
bool inBattle(){check(false,"no FFX battle read");return false;}
bool readyAtelIdentity(uintptr_t,AtelIdentity&){check(false,"no FFX script");return false;}
bool readyAtelWorkerHeader(uintptr_t,unsigned,unsigned&){check(false,"no FFX worker");return false;}
NativeInteractionFacts captureNativeInteractionFacts(uintptr_t,EntryMask,const AtelSpan&){check(false,"no FFX interaction");return {};}
Point playerPosition(){check(false,"no FFX position");return {};}
uintptr_t playerActor(){check(false,"no FFX actor");return 0;}
void stopNavPreview(){}
void startNavAudio(){}
void toggleNavigationBeacon(bool){beacon=!beacon;}
bool autoWalkActive(){return false;}
void stopAutoWalk(){check(false,"no FFX walk stop");}
std::wstring describePedestalSide(Point,Point){check(false,"no FFX pedestal");return {};}
void publishPositionalCue(float,float,bool,unsigned){}
void releaseAutoWalk(){check(false,"no FFX walk");}
bool autoWalkResumePending(){check(false,"no FFX resume");return false;}
bool utilityConsoleActive(){return false;}
namespace nav {void requestNavigationScene(){check(false,"no FFX scene");}}
void refreshButterflyStarter(Entity&){check(false,"no FFX butterfly");}
std::vector<Entity> butterflyTargets(){check(false,"no FFX butterfly");return {};}
void refreshButterflyTarget(Entity&){check(false,"no FFX butterfly");}
std::vector<Point> swimmingRoute(const Mesh&,Point,const Entity&){check(false,"no FFX swimming");return {};}
unsigned generation(){return epoch;}
void prepareCopiedControlSnapshot(CopiedControls&) {}
OwnedTextContext copiedControlContext(const CopiedControls&){return {};}
void appendSelectionDetailOwned(std::wstring,SelectionDetailToken){check(false,"unexpected selection detail");}
void emitSelectionDetailOwned(std::wstring,SelectionDetailToken,bool,const speechq::Header&){check(false,"unexpected detail");}
uintptr_t address(unsigned rva){return ptr(rva);}
bool copy(uintptr_t p,void* out,size_t bytes) {
    check(owner,"worker does not access game memory");
    for(const auto& [from,data]:lmMenuMemory)
        if(p>=from && p-from<=data.size() && bytes<=data.size()-(p-from)) {
            std::memcpy(out,data.data()+(p-from),bytes);return true;
        }
    if(p<ptr(0) || p-ptr(0)>memory.size() || bytes>memory.size()-(p-ptr(0))) return false;
    std::memcpy(out,reinterpret_cast<const void*>(p),bytes);return true;
}
bool nativeGameThread(){return owner;}
bool nativeReaderResourcesReady() noexcept{return true;}
bool gameFocused(){return focused;}
bool modMenuActive(){return menuOpen;}
bool ffx2TitleAcceptsInput(){return false;}
bool ffx2NativeMenuAcceptsInput(){return nativeMenuOpen;}
int setting(Setting s){
    if(s==Setting::AutoDetail) return autodetail?1:0;
    if(s==Setting::HideUnreachable) return hideUnreachable;
    if(s==Setting::Beacon) return beacon;
    if(s==Setting::Walls) return walls;
    if(s==Setting::WallRange) return 2;
    if(s==Setting::Arrival) return arrivalSound;
    return (s==Setting::AutoWalk && automatic) || s==Setting::AutoWalkPath || s==Setting::CameraCuts;
}
void adjustSetting(Setting s,int delta) {
    check(!owner && s==Setting::HideUnreachable && delta==1,"U updates the shared setting on preparation");
    hideUnreachable=!hideUnreachable;
    if(withdrawDuringFilter) {
        owner=true;
        Event event;event.epoch=epoch;
        withdrawDuringFilter(event);
        owner=false;
    }
}
std::wstring settingValue(Setting s){return setting(s)?L"On":L"Off";}
void publishNavAudio(const NavAudioState& state) {
    check(!owner,"only preparation sends audio");
    if(state.contextSerial==navAudioContextSerial()) lastAudio=state;
}
void navAudioArrival(){check(!owner,"only preparation sends arrivals");++chimes;}
void pauseNavRouteAudio(){if(owner) ++navAudioContextRevision;lastAudio={};}
void pauseNavAudio(){pauseNavRouteAudio();cancelWallCues();}
bool relativeBearing(Point d,double& pan,double& front) {
    Point f,r;check(!owner && cameraBasis(f,r),"beacon uses the owned camera");
    const auto length=std::hypot(d.x,d.z);
    pan=length?(d.x*r.x+d.z*r.z)/length:0;front=length?(d.x*f.x+d.z*f.z)/length:1;
    return true;
}
std::wstring menuIndex(unsigned selected,unsigned count){return L", "+std::to_wstring(selected+1)+L" of "+std::to_wstring(count);}
std::wstring direction(Point d){check(nav::ownedCamera!=nullptr,"route uses owned camera");return cameraDirectionLabel(d,nav::ownedCamera->forward,nav::ownedCamera->valid);}
bool cameraBasis(Point& forward,Point& right) {
    if(!nav::ownedCamera || !nav::ownedCamera->valid) return false;
    forward=nav::ownedCamera->forward;right=nav::ownedCamera->right;return true;
}
std::wstring join(const std::vector<std::wstring>& parts,const wchar_t* sep){std::wstring result;for(const auto& p:parts){if(!result.empty())result+=sep;result+=p;}return result;}
bool output(const wchar_t* s,bool interrupt,const char*){spoken=s;speechCalls.push_back({s,interrupt});return true;}
void hotkeyWhen(unsigned k,void(*h)(bool),bool(*available)()){keys[k]=h;guards[k]=available;}
void hotkeyChordWhen(unsigned k,bool shift,void(*h)(bool),bool(*)(),bool){check(shift,"shift chord");shifted[k]=h;}
bool hookAddress(uintptr_t,unsigned id,Handler b,Handler a){
    if(id==failedHook) return false;
    sites[id]={b,a};return true;
}
bool attachHook(const HookRequest& request,HookListener& added){
    if(!hookAddress(request.target,request.id,request.enter,request.leave)) return false;
    added={request.target,0};return true;
}
bool withdrawHook(HookListener listener) {
    const auto id=ffx2HookId(static_cast<unsigned>(listener.target-ptr(0)));
    return sites.erase(id)!=0;
}
void installFfx2Location(){}
void suspendFfx2Location(){}
void observeFfx2Location(unsigned,unsigned,bool,bool){++arrivals;}
namespace speechq {
void registerDomain(unsigned domain,DomainHandler h,DomainReset){receivers[domain]=h;}
void registerDomainMaintenance(unsigned,DomainMaintenance){}
bool captureDomain(unsigned domain,const void* data,unsigned bytes,const wchar_t*,unsigned,unsigned e){
    packetDomain=domain;
    if(!navigationCaptureAllowed) return false;
    header.generation=e;packet.assign(static_cast<const wchar_t*>(data),bytes/sizeof(wchar_t));return true;
}
bool emitOwned(std::wstring s,const Header&,const char*,bool,bool interrupt){
    check(!owner,"worker emits");spoken=s;speechCalls.push_back({std::move(s),interrupt});return true;
}
}
}
namespace {
void prepare(const ffx::speechq::Header& h,const std::wstring& bytes){receivers.at(packetDomain)(h,bytes);}
}
int main(int argc,char** argv) {
    using namespace ffx;
    nativeProfile=NativeProfile::Ffx2;sceneData();
    for(const auto site:{Ffx2Only::FieldMovement,Ffx2Only::FieldPadSample,Ffx2Only::DisableFieldControl,Ffx2Only::FieldShowSprite}) {
        const auto saved=read<uint8_t>(target(site));
        put(target(site),uint8_t{0xcc});
        check(!installFfx2Navigation() && sites.empty() && receivers.empty(),"any changed prologue refuses every hook");
        put(target(site),saved);
    }
    for(const auto site:{Ffx2Only::FieldMovement,Ffx2Only::FieldPadSample,Ffx2Only::DisableFieldControl,Ffx2Only::FieldShowSprite}) {
        failedHook=ffx2HookId(ffx2Rva(site));
        check(!installFfx2Navigation() && !ffx2NavigationReady && keys.empty() && shifted.empty() &&
              receivers.empty(),"refused navigation group publishes no readers or keys");
        check(sites.empty(),"refused navigation group withdraws every queued hook");
    }
    failedHook=0;check(installFfx2Navigation() && sites.size()==4,"install the complete navigation group");
    if(argc==2 && !std::strcmp(argv[1],"--last-mission-optional-hook")) {
        const auto earlier=checks;
        lmFixture::install(true);
        std::printf("Last Mission optional hook fixture: %u checks, 0 failures.\n",checks-earlier);
        return 0;
    }
    if(argc==2 && !std::strcmp(argv[1],"--last-mission")) {
        const auto earlier=checks;
        lmFixture::run();
        std::printf("Last Mission navigation and runtime fixture: %u checks, 0 failures.\n",checks-earlier);
        return 0;
    }
    if(argc==3 && !std::strcmp(argv[1],"--ruins")) {replayRuins(argv[2]);return 0;}
    if(argc==2) {replayCrossing(argv[1]);return 0;}
    gagazetLines();
    climbHints();
    climbRoutes();
    ruinsLandings();
    dockDoorways();
    celsiusElevator();
    unnamedPeople();
    fieldObjectNames();
    celsiusPeople();
    residentNames();
    runCrowdRouteFixture(check);
    Event event;event.epoch=epoch;
    auto tick=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldMovement))).after;
    auto axis=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::FieldPadSample))).after;
    tick(event);check(arrivals==1,"controllable field arrival");
    check(guards.at(VK_F6)(),"field owns the shared beacon shortcut");
    cloisterLift();
    event.epoch=epoch;
    crowdedField();
    nativeMenuOpen=true;
    check(!guards.at(VK_OEM_3)() && !guards.at(VK_OEM_5)() && !guards.at(VK_F6)(),"native menu releases all field shortcuts");
    nativeMenuOpen=false;
    formattedSpeakers();
    chapterOneTargets();
    chapterTwoRectangles();
    chapterTwoNames();
    chapterThreeRectangles();
    chapterThreeNames();
    chapterFourRectangles();
    chapterFourNames();
    chapterFiveRectangles();
    chapterFiveNames();
    destinationNames();
    command('M',true);check(spoken.find(L"Field heading 0 degrees")!=spoken.npos,"field position and facing");
    const auto line=ptr(Workers)+0xb98;
    put(line+0x44,ptr(Chunk)+0x350);put(ptr(Chunk)+0x358,uint16_t{1});
    command(VK_OEM_3);check(spoken.find(L"Exit 1")==spoken.npos,"alternate crossing callback suppressed");
    put(line+0x44,uintptr_t{0});
    command(VK_OEM_3);check(spoken.find(L"Exit 1")!=spoken.npos,"nearest confirmed exit");
    command(VK_OEM_5);check(spoken.find(L"north")!=spoken.npos,"connected crossing has spoken directions");
    command(VK_OEM_6);check(spoken.find(L"Person 1,")!=spoken.npos,"unnamed actor has a spoken kind and number");
    automatic=true;tick(event);command(VK_OEM_5);check(spoken.find(L"Auto walk")!=spoken.npos,"offer owned route");
    const auto axes=target(Ffx2Only::FieldAxes);put(axes,uint16_t{0x8080});
    put(ptr(Actors)+0x1a4,0x80u);
    axis(event);check(read<uint8_t>(axes+1)>128 && read<uint8_t>(axes)==128,"walk steers east with field-only axes");
    put(axes,uint16_t{0x8080});put(ptr(Actors)+0x1a4,0x84u);
    logCaptureHandler=[](const LogCapture& p) noexcept {char text[512];p.formatter(p,text,sizeof text);logged=text;};
    axis(event);check(read<uint16_t>(axes)==0x8080 && spoken.find(L"floor changed")!=spoken.npos,
        "changed group 13 collision rule cancels before steering");
    check(logged.find("field=actor flags old=0 new=132")!=logged.npos,
        "walk stop logs old and new values of the failed comparison");
    put(ptr(Actors)+0x1a4,0x80u);
    command(VK_OEM_5);put(axes,uint16_t{0x8080});axis(event);
    put(axes,uint16_t{0x8080});put(ptr(Actors)+0x910,uint16_t{304});
    axis(event);
    check(logged.find("field=target model old=0 new=304")!=logged.npos &&
        read<uint16_t>(axes)==0x8080,"destination identity change logs values before steering");
    put(ptr(Actors)+0x910,uint16_t{0});
    command(VK_OEM_5);put(axes,uint16_t{0x8080});axis(event);
    put(ptr(Actors)+0x838,int16_t{1});put(axes,uint16_t{0x8080});axis(event);
    check(read<uint16_t>(axes)!=0x8080,"moving to another floor triangle alone keeps existing steering behavior");
    put(axes,uint16_t{0x8080});put(target(Ffx2Only::FloorScale),2.f);
    axis(event);
    check(logged.find("field=floor scale old=1 new=2")!=logged.npos &&
        logged.find("destination-worker=0")!=logged.npos && logged.find("floor-id=0->1")!=logged.npos &&
        read<uint16_t>(axes)==0x8080,"floor change identifies destination and floor with old/new values");
    put(target(Ffx2Only::FloorScale),1.f);
    put(ptr(Actors)+0x838,int16_t{0});
    logCaptureHandler=nullptr;
    // The player worker (controller +0xa) faces along +0x558+0x34; the talk angle is 3.14.
    const auto field=target(Ffx2Only::FieldController),facing=ptr(Workers)+0xb98+0x558+0x34;
    put(ptr(Actors)+0x1a4,0x80u);put(field+0xa,uint16_t{1});put(facing,3.1416f);
    command(VK_OEM_5);put(axes,uint16_t{0x8080});axis(event);
    put(ptr(Actors)+0xc,12.f);put(field+0x218,12.f);put(axes,uint16_t{0x8080});axis(event);
    put(ptr(Actors)+0xc,27.f);put(field+0x218,27.f);put(axes,uint16_t{0x8080});axis(event);
    check(spoken.find(L"Arrived")==spoken.npos && read<uint8_t>(axes+1)>128,
        "in reach but facing away keeps turning toward the talk center");
    put(facing,0.f);put(axes,uint16_t{0x8080});axis(event);
    check(spoken.find(L"Arrived")==spoken.npos && read<uint16_t>(axes)==0x8080,
        "current facing begins a neutral arrival settle");
    waitForArrival([&] {put(axes,uint16_t{0x8080});tick(event);axis(event);});
    const auto locationSamples=arrivals;
    check(spoken==L"Arrived.","facing the talk center ends the walk");
    put(ptr(Actors)+0xc,0.f);put(field+0x218,0.f);put(field+0xa,uint16_t{0});
    command(VK_OEM_5);
    put(axes,uint16_t{0x8028});axis(event);check(read<uint16_t>(axes)==0x8028,"manual movement wins");
    put(axes,uint16_t{0x8080});axis(event);check(read<uint16_t>(axes)==0x8080,"manual cancellation persists");
    command(VK_OEM_5);put(target(Ffx2Only::ControlledActor),uintptr_t{0});
    axis(event);check(read<uint16_t>(axes)==0x8080,"loss of control suspends steering");
    tick(event);check(arrivals==locationSamples,"no battle or scripted-control location");
    put(target(Ffx2Only::ControlledActor),ptr(Actors));++epoch;event.epoch=epoch;tick(event);
    put(ptr(Workers)+0xb98+0xab,uint8_t{0});command(VK_OEM_3);
    check(spoken.find(L"Exit 1")==spoken.npos,"disabled crossing removed");
    put(target(Ffx2Only::LastMissionFlag),uint8_t{1});
    tick(event);check(arrivals==locationSamples+1,"Last Mission movement stays silent");
    x2nav::Pose lmPose{};check(!x2nav::fieldPose(lmPose) && !guards.at(VK_OEM_3)(),"Last Mission releases field navigation keys");
    put(target(Ffx2Only::LastMissionFlag),uint8_t{0});automatic=false;tick(event);
    const auto chunk=ptr(Chunk),worker=ptr(Workers);
    put(chunk,14241u);put(chunk+0x34,uint16_t{26});put(chunk+0x38+2*4,0x90u);put(worker+0x2e,uint16_t{2});
    std::memcpy(reinterpret_cast<void*>(chunk+0x200),"open0200",9);
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"c008",5);command(VK_OEM_3);
    check(spoken.find(L"Moogle")!=spoken.npos,"Dock 2 NPC uses observed script, talk entry and costume");
    put(chunk+0x400,uint8_t{0x3c});command(VK_OEM_3);
    oneSpeech(L"0 All","empty NPC talk callback excluded");
    put(chunk+0x400,uint8_t{0xd8});put(chunk,5931u);put(chunk+0x34,uint16_t{13});
    std::memcpy(reinterpret_cast<void*>(chunk+0x200),"lchb0200",9);
    std::memcpy(reinterpret_cast<void*>(ptr(0x2a000)),"o123",5);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"active field object has a numbered fallback");
    auto disable=sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before;
    put(chunk+0xc,0u);command(VK_OEM_3);
    check(spoken.find(L"Object 1,")!=spoken.npos,"unnamed script still exposes its current talk target");
    disable(event);tick(event);command(VK_OEM_5);
    check(spoken==L"Select a destination first.","reused pointers cannot identify an unauthored target across a battle");
    chaseLine("open0100",6549,19,14);command(VK_OEM_3);
    check(spoken.find(L"Continue chase")!=spoken.npos,"first chase progression trigger");
    const double cold=timedRoute(),warm=timedRoute();
    disable(event);
    const auto chaseChunk=ptr(0x400000),chaseWorker=ptr(0x430000);
    put(chaseChunk+0x38+14*4,0x160u);put(chaseChunk+0x160,uint8_t{5});
    put(chaseChunk+0x168,uint16_t{5});put(chaseWorker,chaseChunk+0x160);
    tick(event);command(VK_OEM_5);
    check(spoken.find(L"Continue chase. ")==0,"same-room battle return binds the selected authored target again");
    disable(event);chaseLine("open0200",14241,26,22);tick(event);command(VK_OEM_5);
    check(spoken==L"Select a destination first.","a replacement in the old worker slot is not selected");
    command(VK_OEM_3);
    put(target(Ffx2Only::FieldSave),uint16_t{186});tick(event);
    put(target(Ffx2Only::FieldSave),uint16_t{185});tick(event);command(VK_OEM_5);
    check(spoken==L"Select a destination first.","visiting another room clears selection even without a hotkey");
    chaseLine("open0200",14241,26,22);command(VK_OEM_3);
    check(spoken.find(L"Return to previous dock")!=spoken.npos,"second dock return trigger");
    chaseLine("open0200",14241,26,23);command(VK_OEM_3);
    check(spoken.find(L"Continue chase")!=spoken.npos,"second chase progression trigger");
    chaseLine("open0300",34372,30,28);command(VK_OEM_3);
    check(spoken.find(L"Boss approach")!=spoken.npos,"last chase scripted contact");
    command(VK_OEM_6,true);oneSpeech(L"category: Exit, 0","boss contact is not a door");
    command(VK_OEM_6,true);headingAndRow(L"category: Event, 1",L"Boss approach, ","boss contact in Event category");
    command(VK_OEM_4,true);command(VK_OEM_4,true);
    put(ptr(0x430000)+0x284+0x28,uint16_t{3});command(VK_OEM_3);
    oneSpeech(L"0 All","other-actor-only trigger hidden");
    put(ptr(0x430000)+0x284+0x28,uint16_t{0xffff});
    // 500 allocated workers and a larger floor. Only the first trigger is active.
    const auto ctrl=target(Ffx2Only::FieldController),tri=ptr(0x500000),data=ptr(Root)+0x30;
    put(ctrl+0xc,uint16_t{500});put(ctrl+0x18,uint16_t{500});
    put(data+8,int16_t{2048});put(data+0xc,tri);
    put(target(Ffx2Only::FloorCount),2048);put(target(Ffx2Only::FloorTriangles),tri);
    for(unsigned i=0;i<2048;++i) put(tri+16*i,RawNavigationTriangle{{0,1,2},{-1,-1,-1},0});
    command(VK_OEM_3);const double busy=timedRoute();
    std::printf("Field route request to prepared speech (ms): cold %.3f, warm %.3f, 500 workers and 2048 faces %.3f\n",cold,warm,busy);
    // Withdraw field control after publication and before preparation.
    keys.at(VK_OEM_3)(false);
    const auto pending=packet;const auto oldHeader=header;
    sites.at(ffx2HookId(ffx2Rva(Ffx2Only::DisableFieldControl))).before(event);
    speechCalls.clear();spoken.clear();owner=false;prepare(oldHeader,pending);owner=true;
    oneSpeech(L"Field changed. Scan again.","an invalidated scan answers once without the stale destination");
    tick(event);
    std::array<std::wstring,4> burst;
    for(auto& request:burst) {shifted.at('M')(true);request=packet;}
    shifted.at('M')(true);check(spoken.find(L"busy")!=spoken.npos,"fifth pending action returns immediately");
    owner=false;for(const auto& request:burst) prepare(header,request);owner=true;
    command('M',true);check(spoken.find(L"Field heading")!=spoken.npos,"slots reusable after a burst");
    timeNamedRows(event);
    timeNamedRows(event,true);
    movingTargets();
    boundedTalkHoming();
    controlStopLogs();
    bridgeReturnChecks();
    parityChecks();
    pilotPadChecks();
    jumpScanChecks();
    switchChecks();
    std::printf("FFX-2 navigation: %u checks passed\n",checks);return 0;
}
#else
int main(){return ffx::installFfx2Navigation()?1:0;}
#endif
