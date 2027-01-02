#if FFX2_SUPPORT
#include "ffx2_nav_names.hpp"
#include "ffx2_celsius_lift.hpp"
#include "ffx2_table_text.hpp"
#include <algorithm>
#include <cstring>

namespace ffx::x2nav {
namespace {
struct LucaExits { const char* script; unsigned length,workers,locals[6]; };
constexpr LucaExits exits[]={
#include "ffx2_luca_exits.inc"
};
unsigned exitNumber(const Target& target) {
    for(const auto& row:exits)
        if(scriptIs(target,row.script,row.length,row.workers)) {
            for(unsigned j=0;j<6 && row.locals[j];++j)
                if(row.locals[j]==target.local) return j+1;
        }
    return 0;
}
const wchar_t* chaseLine(const Target& t) {
    if(const auto* lift=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
       lift && lift->elevator==t.local) return L"Elevator";
    if(t.local==14 && scriptIs(t,"open0100",6549,19)) return L"Continue chase";
    if(scriptIs(t,"open0200",14241,26)) {
        if(t.local==22) return L"Return to previous dock";
        if(t.local==23) return L"Continue chase";
    }
    if(t.local==28 && scriptIs(t,"open0300",34372,30)) return L"Boss approach";
    return nullptr;
}
bool personModel(const Target& t) {return t.modelKey[0]=='c' || t.modelKey[0]=='n';}

// These Talk entries open the prop and award the corresponding takara record.
// Match the script local, never the display slot. Contents remain unrevealed.
bool treasureChest(const Target& t) {
    if(t.kind!=1 || t.entry!=2) return false;
    if(std::strcmp(t.modelKey,"f002")==0) {
        struct Chests {const char* script;unsigned length,workers,first,last;};
        static constexpr Chests chests[]={
#include "ffx2_chapter1_chests.inc"
#include "ffx2_chapter2_chests.inc"
#include "ffx2_chapter3_chests.inc"
#include "ffx2_chapter4_chests.inc"
#include "ffx2_chapter5_chests.inc"
        };
        for(const auto& row:chests)
            if(t.local>=row.first && t.local<=row.last && scriptIs(t,row.script,row.length,row.workers)) return true;
    }
    if(t.local>=18 && t.local<=23 && std::strcmp(t.modelKey,"f002")==0)
        return scriptIs(t,"mtgz1200",96297,107);
    if(t.local<15 || t.local>18 || std::strcmp(t.modelKey,"f006")!=0) return false;
    const auto* script=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
    return script && script->area==213;
}
// In both Cabin scripts the merchant opens a debt panel before speaking.
// The later counter dialogue has a joint heading, "Barkeep & Darling".
// Bridge crew Talk entries change with the story (hiku2900 Brother 22,
// Shinra 20), so the Bridge rule keys on each crew member's own model.
// Brother's hiku2900 Talk page starts with an empty speaker line.
const wchar_t* celsiusSpeaker(const Target& t) {
    if(t.kind!=1 || t.modelKey[0]!='n' || t.party>=0 || t.labelBytes>1 || t.shop) return nullptr;
    const auto* script=celsius::findScript(t.script,t.scriptLength,t.scriptWorkers);
    if(script && script->area==211) {
        if(std::strcmp(t.modelKey,"n191")==0) return L"Brother";
        if(std::strcmp(t.modelKey,"n063")==0) return L"Shinra";
        if(std::strcmp(t.modelKey,"n316")==0) return L"Buddy";
        return nullptr;
    }
    if(!script || script->area!=212) return nullptr;
    if(t.local==8 && t.entry==2 && std::strcmp(t.modelKey,"n149")==0) return L"O\u2019aka";
    if(t.local==6 && t.entry==21 && std::strcmp(t.modelKey,"n166")==0) return L"Barkeep";
    return nullptr;
}

// 0x326610 selects a primary field message using an eight-byte table entry.
// This build's language selector (0x20c660) returns zero. Copy only the title
// before the first line break. Never turn the contents of a conversation into a name.
void captureHeading(Target& t,unsigned id) {
    const auto table=read<uintptr_t>(fieldAddress(Ffx2Only::FieldController)+0x34);
    if(!table || table>UINTPTR_MAX-0x40000) return;
    const auto offset=[](uint32_t v){return (v&0xffffu)|((v>>4)&0x30000u);};
    const auto first=offset(read<uint32_t>(table));
    if(first%8 || id>=first/8) return;
    const auto at=offset(read<uint32_t>(table+id*8));
    if(at<first) return;
    auto source=table+at;
    if(source>UINTPTR_MAX-t.label.size()) return;
    uint8_t head[3]{};
    if(!copy(source,head,sizeof head)) return;
    // Celsius also uses 09 30 before a single dictionary heading. Do not
    // skip an empty speaker line or look for a name in the message body.
    // Macalania also formats literal speaker names this way.
    if(head[0]==9 && head[1]==0x30 && (head[2]==0x19 || head[2]>=0x30) && personModel(t)) {
        source+=2;
        if(source>UINTPTR_MAX-t.label.size() || !copy(source,head,sizeof head)) return;
    }
    // A dictionary token occupying the entire speaker line. The three
    // playable leads can answer an NPC and need an independent party ID.
    if(head[0]==0x13 && head[1]>=0x33 && head[1]<=0x46 && head[2]==3 && personModel(t)) {
        t.labelBytes=captureFfx2CharacterName(head[1]-0x30u,t.label.data(),static_cast<unsigned>(t.label.size()));
        t.speaker=true;
        return;
    }
    if((head[0]==0x19 || head[0]==0x24) && head[1]>=0x30 && head[2]==3) {
        const unsigned index=head[1]-0x30u+(head[0]==0x24?0xcfu:0u);
        t.labelBytes=captureFfx2BankText(0x18,index,t.label.data(),static_cast<unsigned>(t.label.size()));
        t.speaker=true;
        return;
    }
    // 0x39ba32 measures the prefix ending at 03 for the Subtitle Names
    // display. A page without that separator supplies no literal identity.
    for(unsigned i=0;i<t.label.size();++i) {
        uint8_t c=0;
        if(!copy(source+i,&c,1)) return;
        if(c==3) {t.label[i]=0;t.labelBytes=i+1;t.speaker=true;return;}
        if(c<0x30) return;
        t.label[i]=c;
    }
}

unsigned word(const uint8_t* p) {return p[0]|(unsigned{p[1]}<<8);}
// ATEL opcodes from 0x80 carry a two-byte operand.
unsigned step(uint8_t op) {return op>=0x80?3:1;}
bool literalCall(const uint8_t* p,unsigned function) {
    return (p[0]==0xae || p[0]==0xad) && (p[3]==0xae || p[3]==0xad) && p[6]==0xd8 && word(p+7)==function;
}
bool literal(const Target& t,const uint8_t* p,unsigned& value) {
    value=word(p+1);
    if(p[0]==0xae) return true;
    if(p[0]!=0xad) return false;
    const auto pool=read<unsigned>(t.header+0x18);
    if(value>=read<uint16_t>(t.header+4) || !pool || pool>0x800000-4*(value+1) ||
       t.chunk>UINTPTR_MAX-pool-4*(value+1)) return false;
    return copy(t.chunk+pool+4*value,&value,4);
}
// Resolve only the observed literal priority/local/entry request prefix.
// Offsets are relative to the same script allocation, never another live worker.
bool delegatedTalk(Target& context,const uint8_t* bytes,unsigned size,uintptr_t& code,unsigned& length) {
    unsigned priority=0,local=0,entry=0;
    if(size<10 || bytes[9]!=0x36 || !literal(context,bytes,priority) || priority!=1 ||
       !literal(context,bytes+3,local) || !literal(context,bytes+6,entry) ||
       local>=context.scriptWorkers || local>=500 || context.chunk>UINTPTR_MAX-0x800000) return false;
    const auto offset=read<unsigned>(context.chunk+0x38+4*local,0x800000);
    if(offset<0x38 || offset>0x800000-0x24) return false;
    const auto header=context.chunk+offset;
    if(entry>=read<uint16_t>(header+8)) return false;
    const auto entries=read<unsigned>(header+0x20),base=read<unsigned>(context.chunk+0x30);
    const auto total=read<unsigned>(context.chunk);
    if(!entries || entries>0x800000-4*(entry+1) || !base || base>=0x800000 ||
       !total || total>0x800000-base) return false;
    const auto pc=read<unsigned>(context.chunk+entries+4*entry,total);
    if(pc>=total) return false;
    context.header=header;context.local=local;context.entry=entry;
    code=context.chunk+base+pc;length=total-pc;return true;
}
// The first window set in the entry's own instruction order names the
// speaker of the first line the player sees. It counts only when the same
// window is opened afterwards, before the entry's first return.
bool captureFirstHeading(Target& t,const Target& context,const uint8_t* bytes,unsigned size,
                         std::pair<unsigned,unsigned>* visited,unsigned depth,unsigned& budget) {
    // Prefer the entry's own first opened window, even when a helper call precedes it.
    for(unsigned i=0;i+9<=size && bytes[i]!=0x3c;i+=step(bytes[i])) {
        if(!literalCall(bytes+i,0x64)) continue;
        unsigned slot=0,message=0;
        if(!literal(context,bytes+i,slot) || slot>=8 || !literal(context,bytes+i+3,message)) return false;
        for(unsigned j=i+9;j+9<=size && bytes[j]!=0x3c;j+=step(bytes[j])) {
            unsigned opened=0,argument=0;
            if(literalCall(bytes+j,0x6a) && literal(context,bytes+j,opened) && opened==slot &&
               literal(context,bytes+j+3,argument)) {captureHeading(t,message);return true;}
        }
        return false;
    }
    if(depth==4) return false;
    // Opcode 0x36 is a subroutine call, so its literal pushes may follow a prologue.
    // A shared work budget also bounds sibling calls, not just recursion depth.
    for(unsigned i=0;i+10<=size && bytes[i]!=0x3c && budget;i+=step(bytes[i])) {
        if(bytes[i+9]!=0x36) continue;
        Target next=context;uintptr_t code=0;unsigned remaining=0;
        if(!delegatedTalk(next,bytes+i,size-i,code,remaining)) continue;
        const auto key=std::make_pair(next.local,next.entry);
        if(std::find(visited,visited+depth+1,key)!=visited+depth+1) continue;
        visited[depth+1]=key;--budget;
        uint8_t delegated[512];
        const auto length=std::min(remaining,static_cast<unsigned>(sizeof delegated));
        if(copy(code,delegated,length) && captureFirstHeading(t,next,delegated,length,visited,depth+1,budget)) return true;
    }
    return false;
}
void captureDirectTalk(Target& t,uintptr_t code,unsigned length) {
    // Inspect a fixed prefix of the selected entry. Heading capture follows only
    // bounded literal handoffs. A shop request counts only before any jump,
    // computed operand or unrelated call.
    uint8_t bytes[512];
    const auto size=std::min(length,static_cast<unsigned>(sizeof bytes));
    if(!copy(code,bytes,size)) return;
    std::pair<unsigned,unsigned> visited[5]{{t.local,t.entry}};
    unsigned budget=16;
    captureFirstHeading(t,t,bytes,size,visited,0,budget);
    unsigned args[6]{},argc=0,slot=8;
    for(unsigned i=0;i+3<=size;i+=3) {
        const auto op=bytes[i];
        const unsigned value=word(bytes+i+1);
        if(op==0xae || op==0xad) {
            if(argc==_countof(args)) return;
            unsigned argument=0;
            if(!literal(t,bytes+i,argument)) return;
            args[argc++]=argument;
            continue;
        }
        if((op==0xd8 || op==0xb5) && value==0x401d && argc==1 && slot==8) {
            // 0x365b11 strips the two high flags. 0x3645ea splits the low
            // argument from the module selector; 0x36563d selects the shop.
            t.shop=(args[0]&0x3fff0000)==0x20000;
            return;
        }
        if(op!=0xd8) return;
        if(value==0x64 && argc==2 && args[0]<8 && slot==8) slot=args[0];
        else if(!((value==0x65 && argc==4) || ((value==0x66 || value==0x9d) && argc==2)) || args[0]>=8) return;
        argc=0;
    }
}
std::wstring decoded(const Target& t,const ffx2text::Charset& charset) {
    if(t.labelBytes<2 || t.labelBytes>t.label.size() || t.label[t.labelBytes-1]) return {};
    for(unsigned i=0;i+1<t.labelBytes;++i)
        if(t.label[i]<0x30 || t.label[i]-0x30u>=charset.glyphs.size()) return {};
    return ffx2text::menuLine(ffx2text::decode(t.label.data(),t.labelBytes,charset));
}
}

void captureTalkName(Target& t,uintptr_t code,unsigned length) {
    captureDirectTalk(t,code,length);
    if(!personModel(t)) return;
    // 0x319b18 sets the worker's party ID. 0x32d290 mirrors it on its
    // bound actor at +0x198. The SET display at 0x3386c0 identifies 0..2.
    const int party=read<int>(t.record+0x40,-1);
    if(party<0 || party>2 || read<int>(t.actor+0x198,-1)!=party) return;
    t.party=party;
    t.labelBytes=captureFfx2CharacterName(party,t.label.data(),static_cast<unsigned>(t.label.size()));
}

// Each entry 2 opens a page or enables the people behind the counter.
// A and B distinguish the two beach locations without giving the code order.
static const wchar_t* boxPrompt(const Target& t) {
    if(t.kind!=3) return nullptr;
    if(t.local==40 && scriptIs(t,"bsil0600",402468,49)) return L"Cipher clue";
    if(t.local==25 && scriptIs(t,"bsil0400",296909,30)) return L"Cipher clue";
    if((t.local==31 || t.local==32) && scriptIs(t,"bsil0000",123402,55))
        return t.local==31?L"Beach cipher clue A":L"Beach cipher clue B";
    if(t.local==9 && scriptIs(t,"djyt0200",4604,12)) return L"Registration counter";
    if(t.local==48 && scriptIs(t,"luca0100",71624,61)) return L"Broadcast window";
    return nullptr;
}
// Entry 6 displays the direction. Entry 5 tests the action while inside.
static const wchar_t* liftPrompt(const Target& t) {
    if(t.kind!=3) return nullptr;
    if(t.local>=53 && t.local<=54 && scriptIs(t,"kino0000",103193,76))
        return t.local==53?L"Lift up":L"Lift down";
    if(t.local>=45 && t.local<=47 && scriptIs(t,"kino0100",81968,87))
        return t.local==46?L"Lift down":L"Lift up";
    if(t.local>=26 && t.local<=32 && scriptIs(t,"kino0500",32074,44))
        return t.local==28 || t.local==29 || t.local==31?L"Lift up":L"Lift down";
    return nullptr;
}
// The native owner selects a channel using only fixed signatures. Resolve
// the label again from owned data on the preparation worker.
static const wchar_t* boxAction(const Target& t,unsigned& entry) {
    entry=2;
    if(const auto* prompt=boxPrompt(t)) return prompt;
    entry=5;
    if(const auto* lift=liftPrompt(t)) return lift;
    struct Control {const char* script;unsigned length,workers,local,entry;const wchar_t* name;};
    static constexpr Control controls[]={
#include "ffx2_chapter2_controls.inc"
#include "ffx2_chapter3_controls.inc"
#include "ffx2_chapter4_controls.inc"
#include "ffx2_chapter5_controls.inc"
    };
    for(const auto& row:controls) {
        if(row.local!=t.local || !scriptIs(t,row.script,row.length,row.workers)) continue;
        entry=row.entry;
        return row.name;
    }
    entry=4;
    return nullptr;
}
unsigned boxEntry(const Target& t) {
    unsigned entry;
    boxAction(t,entry);
    return entry;
}
static bool chapterTrigger(const Target& t,Entity& e) {
    if(t.kind==3) {
        unsigned entry;
        const auto* prompt=boxAction(t,entry);
        if(t.entry!=entry) return false;
        if(prompt) {
            e.name=prompt;e.category=L"Event";
            return true;
        }
    }
    const bool monitored=t.kind==5 || t.kind==6;
    if(t.entry!=(monitored?2u:4u)) return false;
    struct Trigger {const char* script;unsigned length,workers,kind,local;const wchar_t* name;bool transfer=false;};
    static constexpr Trigger triggers[]={
#include "ffx2_chapter1_triggers.inc"
#include "ffx2_chapter2_triggers.inc"
#include "ffx2_chapter3_triggers.inc"
#include "ffx2_chapter4_triggers.inc"
#include "ffx2_chapter5_triggers.inc"
#include "ffx2_last_mission_triggers.inc"
    };
    for(const auto& row:triggers) {
        if(t.kind!=row.kind || t.local!=row.local || !scriptIs(t,row.script,row.length,row.workers)) continue;
        e.name=row.name;e.category=monitored && !row.transfer?L"Event":L"Exit";
        return true;
    }
    return false;
}

bool nameFieldTrigger(const Target& t,Entity& e) {
    if(chapterTrigger(t,e)) return true;
    if(t.kind==5) {
        const auto* label=chaseLine(t);
        if(!label) return false;
        e.name=label;
        e.category=t.local==28 && scriptIs(t,"open0300",34372,30)?L"Event":L"Exit";
        return true;
    }
    if(t.kind!=2) return false;
    const auto exit=exitNumber(t);
    if(!exit) return false;
    e.name=L"Exit "+std::to_wstring(exit);e.category=L"Exit";
    return true;
}

void nameTalkEntity(const Target& t,const ffx2text::Charset& charset,Entity& e) {
    // The bound f001 actor opens the game's Save Sphere Tutorial. As in FFX,
    // the verified sphere model supplies the service name and category even
    // when its first message line contains controls rather than a speaker.
    if(t.kind==1 && std::strcmp(t.modelKey,"f001")==0) {
        e.category=L"Save Sphere";e.name=L"Save Sphere";return;
    }
    if(treasureChest(t)) {
        e.category=L"Treasure Chest";e.name=L"Treasure Chest";
        if(std::strcmp(t.modelKey,"f006")==0) {
            // Facing into the Engine Room from its elevator, +X is right.
            constexpr const wchar_t* positions[]={L"far left",L"far right",L"near left",L"near right"};
            e.name+=std::wstring(L", ")+positions[t.local-15]+L" from elevator";
        }
        return;
    }
    if(const auto* name=celsiusSpeaker(t)) {
        e.category=L"NPC";e.name=name;return;
    }
    if(t.kind==1 && t.party<0 && !t.shop && t.labelBytes<=1) {
        // Props speak through a party member or an empty heading. Clasko starts
        // with an empty page. Do not replace a visible speaker or party identity.
        // The Chapter 4 bridge installs different Talk entries as the story advances.
        struct Actor {const char* script;unsigned length,workers,local;const char* model;const wchar_t* name;unsigned entry=2;};
        static constexpr Actor actors[]={
            {"bsil0200",142559,31,10,"f087",L"Cipher door"},
            {"bsil0800",24160,32,6,"f095",L"Sphere"},
            {"bsil0800",24160,32,8,"f094",L"Cave cipher switch"},
            {"dome0300",21731,27,5,"n115",L"Tour guide"},
            {"dome0700",23302,43,17,"n115",L"Lift guide"},
            {"kino0000",103193,76,3,"n160",L"Clasko"},
            {"genk0000",69900,58,3,"n166",L"Hypello assistant"},
            {"genk0100",139197,62,3,"n148",L"Tobli"},
            {"genk0500",22406,22,3,"n166",L"Shoopuf attendant"},
            {"genk1200",21298,22,1,"n166",L"Shoopuf attendant"},
            {"bika0800",848809,103,11,"n104",L"Pilot"},
            {"bika0800",848809,103,38,"m267",L"Picket"},
            {"luca0100",71624,61,33,"n114",L"Broadcast staff 1"},
            {"luca0100",71624,61,36,"n129",L"Broadcast staff 2"},
            {"lmev0300",31412,77,4,"n067",L"Tutorial guide"},
#include "ffx2_chapter2_actors.inc"
#include "ffx2_chapter3_actors.inc"
#include "ffx2_chapter4_actors.inc"
#include "ffx2_chapter5_actors.inc"
// Remaining field residents, named from their Talk dialogue and location.
#include "ffx2_field_actors.inc"
        };
        for(const auto& actor:actors)
            if(t.local==actor.local && t.entry==actor.entry && scriptIs(t,actor.script,actor.length,actor.workers) &&
               std::strcmp(t.modelKey,actor.model)==0) {
                e.category=personModel(t)?L"NPC":L"Event";e.name=actor.name;return;
            }
    }
    const bool person=personModel(t);
    auto label=decoded(t,charset);
    const wchar_t* kind=person?L"Person":L"Object";
    e.category=person?L"NPC":kind;
    if(t.shop || (!person && label==L"Shop")) kind=L"Shop";
    else if(!person && (label==L"Save Sphere" || label==L"Save sphere")) kind=L"Save Sphere";
    else if(!person && (label==L"Treasure Chest" || label==L"Treasure chest")) kind=L"Treasure Chest";
    if(!person || t.shop) e.category=kind;
    const bool modelKey=std::equal(label.begin(),label.end(),t.modelKey,t.modelKey+std::strlen(t.modelKey));
    if(person && !modelKey && (t.party>=0 || t.speaker) && label.find_first_not_of(L" ?")!=label.npos)
        e.name=std::move(label);
    else e.name=std::wstring(kind)+L" "+std::to_wstring(t.worker+1);
}
}
#endif
