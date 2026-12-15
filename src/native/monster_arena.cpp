// EDI identifies the SPS2 entry at each text or number submission.
#include "events.hpp"
#include "copied_text.hpp"
namespace ffx {
bool monsterArenaContext() {
    const auto kind=read<int>(address(0x8416b0));
    return scene==11 && (kind==8 || kind==11) && read<uint16_t>(address(0xd2ca90)+0xba)==307;
}
namespace {
bool watching=false,pending=false,opening=false,pageCue=false,firstRowAfterTitle=false;
unsigned armedEpoch=0;
int page=-1;
struct Frame {
    CopiedTextPacket packet;
    uintptr_t focus=0;
    int badgeId=-1;
    bool active=false;
};
thread_local Frame frame;
thread_local unsigned drawDepth=0;
bool capturedList(int number) {return number==18 || number==19;}
bool footerEntry(int id) {
    if(page==18) return id==11;
    if(page==19) return id==10;
    return id>=39 && id<=42;
}
void initialized(Event&) {
    if(!monsterArenaContext()) return;
    retireArenaSpeech();
    watching=pending=opening=true;pageCue=firstRowAfterTitle=false;page=-1;armedEpoch=generation();
    resetSelectionDetail();
}
void inputAfter(Event& e) {
    if(!monsterArenaContext()) {if(watching) retireArenaSpeech();watching=pending=firstRowAfterTitle=false;return;}
    const auto result=read<int>(e.args[0]);
    if(result==1) {
        if(!watching || armedEpoch!=generation()) {initialized(e);return;}
        pending=true;resetSelectionDetail();
    } else if(result==2) {retireArenaSpeech();watching=pending=firstRowAfterTitle=false;resetSelectionDetail();}
}
void drawing(Event& e) {
    e.before[0]=++drawDepth;
    if(drawDepth!=1) return;
    frame.active=false;
    if(!nativeGameThread()) return;
    if(!watching || armedEpoch!=e.epoch || !monsterArenaContext()) {firstRowAfterTitle=false;return;}
    const int next=read<int>(address(0xd2a088),-1);
    if(next<0) return;
    if(next!=page) {
        if(page>=0) resetSelectionDetail();
        pageCue=capturedList(next);page=next;pending=true;
    }
    if(!pending) return;
    frame={};frame.active=true;
    frame.focus=read<uintptr_t>(address(0xd2a084));
    if(capturedList(page) && frame.focus && read<uint8_t>(frame.focus,255)==0) {
        // Each name on these two layouts has a separate numeric text program
        // immediately following its string ID, even when the badge draws first.
        const int id=read<int16_t>(frame.focus+0x16,-1);
        if(id>=0) frame.badgeId=id+1;
    }
    prepareCopiedText(frame.packet);
}
void rendered(Event& e) {
    if(drawDepth!=1 || !frame.active || e.parentRva!=0x36f960 || e.epoch!=armedEpoch ||
       !e.edi || read<uint8_t>(e.edi,255)!=0) return;
    const bool number=e.rva==0x4f3300 || e.rva==0x4f3280;
    const unsigned position=number?2:3;
    if(e.args[position]>=512 || e.args[position+1]>=416) return;
    const int id=read<int16_t>(e.edi+0x16,-1);
    auto& packet=frame.packet;
    if(number) {
        // Mode 1 passes the resolved integer by value, even for a zero badge.
        if(frame.badgeId>=0 && id==frame.badgeId) packet.captureCount=static_cast<int>(e.args[1]);
        return;
    }
    unsigned part;
    if(e.edi==frame.focus) part=1;
    else if(opening && id==12) part=0;
    else if(footerEntry(id)) part=2;
    else return;
    if(!packet.length[part] && read<uint8_t>(e.args[2]) && copy(e.args[2],packet.text[part].data(),packet.text[part].size()))
        packet.length[part]=static_cast<unsigned>(packet.text[part].size());
}
void drawn(Event& e) {
    if(drawDepth) --drawDepth;
    if(e.before[0]!=1 || !frame.active || !pending || !monsterArenaContext() ||
       read<int>(address(0xd2a088),-1)!=page) return;
    auto& packet=frame.packet;
    // Do not retire a capture-list focus until its drawn numeric badge is
    // available as well. The separate title is safe to send immediately.
    if(capturedList(page) && packet.captureCount<0) packet.length[1]=0;
    if(!packet.length[0] && !packet.length[1]) return;
    // The provisional title can be drawn before the script selects the list.
    if(!packet.length[1]) {packet.kind=CopiedTextKind::ArenaTitle;packet.length[2]=0;}
    else if(pageCue) packet.automatic=true;
    if(packet.length[1] && firstRowAfterTitle) packet.interrupt=false;
    if(commitCopiedText(packet)) {
        if(packet.length[1]) firstRowAfterTitle=false;
        else if(packet.length[0]) firstRowAfterTitle=true;
        opening=false;
        pending=!packet.length[1];
        if(!pending) pageCue=false;
    }
}
}
void installMonsterArena() {
    hook(0x375df0,nullptr,initialized);hook(0x375ef0,nullptr,initialized);
    hook(0x376220,nullptr,inputAfter);
    hook(0x4e52b0,nullptr,rendered);hook(0x4e52e0,nullptr,rendered);
    hook(0x4f3300,nullptr,rendered);hook(0x4f3280,nullptr,rendered);
    hook(0x36f960,drawing,drawn);
}
}
