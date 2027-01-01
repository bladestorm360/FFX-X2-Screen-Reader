#include "ffx2_lm_menu.hpp"
#if FFX2_SUPPORT
// This reader uses the shared ListVisit and focus speech helpers. It keeps a
// dungeon-specific ticket because floor transitions retire its rows and opening
// a dungeon panel also retires pending dungeon browser speech.
#include "ffx2_lm.hpp"
#include "ffx2_lm_nodes.hpp"
#include "ffx2_menu_speech.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_panel.hpp"
#include "ffx2_table_text.hpp"

namespace ffx::lm {
namespace {
uintptr_t site(Ffx2Only key) {return address(0)+ffx2Rva(key);}
struct Status {
    bool visible=false;
    std::int32_t level=0,hp=0,maxHp=0,mp=0,maxMp=0,experience=0,toNext=-1;
    std::array<std::int16_t,6> stats{};
    std::array<std::uint8_t,40> dress{};
    unsigned dressBytes=0;
    std::int32_t dressLevel=0,dressHp=0,dressMaxHp=0;
};

struct NativeRow {
    unsigned panel=0,cursor=0,id=0,epoch=0;
};
inline NativeRow observed; // Native owner only. No pointer escapes a callback.
inline uintptr_t panelAt(unsigned n) {return address(0)+0x16c9a00+n*0x60;}

struct Panel {unsigned number,callback,limit;};
inline constexpr unsigned Confirm=25,ConfirmPrompt=0x9058;
// PanelUpdate shares Event::before. The grid node listener uses slots 0 through 2.
constexpr unsigned EntryRowSlot=3;
inline constexpr Panel Panels[]={
    {3,0x179890,7}, {4,0x178a40,20}, {5,0x178700,20}, {8,0x178bc0,20},
    // Panel 9 page 3 holds Remove alone as row 20.
    {9,0x176ec0,21}, {10,0x177de0,20}, {11,0x178d40,6}, {15,0x177f60,4},
    {16,0x176550,16}, {17,0x1782d0,2}, {18,0x1768e0,8},
    {19,0x179770,2}, {20,0x176cd0,4},
    // Config value list. 0x576df0 reads the parent row at signed word +0x10.
    {21,0x176df0,2}, {22,0x1791b0,8},
    // 0x5a8636 binds this only for the 0x9058 Confirm changes? Yes/No. Its
    // count byte stays 1 while both rows are selectable, so use the limit.
    {Confirm,0x1799b0,2}
};

// Layout 8 (word +0x18) pages the list: word +0x1c rows per page, and
// 0x5ee5fb derives the page from cursor / rows. Other layouts report 0.
inline const Panel* active(uintptr_t panel,unsigned& row,unsigned& pageRows,unsigned& rows) {
    pageRows=rows=0;
    if(panel<panelAt(3) || panel>panelAt(Confirm)) return nullptr;
    for(const auto& p:Panels) {
        if(panel!=panelAt(p.number)) continue;
        uint8_t data[ffx2menu::PanelBytes];
        if(!copy(panel,data,sizeof data) || !ffx2menu::activePanel(data[4],data[5],data[6]) ||
           read<uintptr_t>(panel+0x3c)!=address(0)+p.callback) return nullptr;
        row=ffx2menu::panelWord(data,8);
        const auto count=p.number==Confirm?p.limit:ffx2menu::panelWord(data,0x1e);
        if(row>=count || row>=p.limit) return nullptr;
        if(ffx2menu::panelWord(data,0x18)==8) {pageRows=ffx2menu::panelWord(data,0x1c);rows=count;}
        return &p;
    }
    return nullptr;
}
inline const Panel* active(uintptr_t panel,unsigned& row) {
    unsigned pageRows=0,rows=0;
    return active(panel,row,pageRows,rows);
}

// The dungeon's current owner (+0x10478) lists item UIDs at +0xb4.
inline uintptr_t ownerNode(uintptr_t dungeon,uint32_t& type) {
    uint32_t id=0;
    const auto node=findNode(read<uint32_t>(dungeon+0x10478,~0u),id);
    type=(id>>12)&0xf;
    return node;
}
inline bool listed(unsigned id) {return (id>>12)==2 || (id>>12)==5 || (id>>12)==6;}
// 0x563470 accepts owner types 0 and 10 and reads slot +0xb4[row] directly;
// +0xb0 is not a bound, so holes stay in place as UID -1.
inline constexpr unsigned OwnerSlots=20;
inline unsigned inventory(uintptr_t dungeon,unsigned index) {
    uint32_t type=0,id=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || (type!=0 && type!=10) || index>=OwnerSlots) return 0;
    return findNode(read<uint32_t>(owner+0xb4+index*4,~0u),id) && listed(id)?id:0;
}
// An item box slot with UID -1 is drawn blank.
inline constexpr unsigned EmptyRow=0x10000;
// Table 0 record 0 has ID 0, so the Status player row carries a flag.
inline constexpr unsigned PlayerRow=0x20000;
inline bool emptySlot(uintptr_t dungeon,unsigned index) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || (type!=0 && type!=10) || index>=OwnerSlots) return false;
    return read<uint32_t>(owner+0xb4+index*4,0)==~0u;
}
// 0x576f00 reads the picker mode at LmDungeon +0x258 and cursor +8 before
// the panel commits it, so resolve the committed row the same way.
inline unsigned picker(unsigned row,uintptr_t dungeon,bool& known) {
    const auto mode=read<uint32_t>(site(Ffx2Only::LmDungeon)+0x258,~0u);
    known=mode>=1 && mode<=4;
    if(mode==1) return inventory(dungeon,row);
    const auto count=read<uint16_t>(panelAt(9)+0x1e,0);
    // Mode 2 ends with Remove (0x5772ea); modes 3 and 4 end with an
    // entry from 0x603960 that has no verified owner yet.
    if(row+1==count) return mode==2?0x902c:0;
    if(!known) return 0;
    // Blank picker rows are holes in the same slots as the item box.
    if(const auto id=inventory(dungeon,row)) return id;
    return emptySlot(dungeon,row)?EmptyRow:0;
}
// 0x578d40: row 5 is Complete!, other rows read the owner's worn
// dress UIDs at +0x154. An empty slot shows (None).
inline unsigned dressSlot(unsigned row,uintptr_t dungeon) {
    if(row==5) return 0x9027;
    uint32_t type=0,id=0;
    const auto owner=ownerNode(dungeon,type);
    if(!owner || type!=0 || row>5) return 0;
    const auto uid=read<uint32_t>(owner+0x154+row*4,0);
    if(uid==~0u) return 0x902a;
    return findNode(uid,id) && (id>>12)==5?id:0;
}
// 0x600f60 totals: effective word +0x34+2i plus each worn slot at +0x154,
// dress (slot 0) word +0x30+2i, slots 1-4 word +0x3c+2i, capped at 999.
inline bool effectiveStats(uintptr_t owner,std::array<std::int16_t,6>& out) {
    std::uint16_t total[6]{};uint32_t worn[5]{};
    if(!copy(owner+0x34,total,sizeof total) || !copy(owner+0x154,worn,sizeof worn)) return false;
    unsigned sum[6]{};
    for(unsigned i=0;i<6;++i) sum[i]=total[i];
    for(unsigned slot=0;slot<5;++slot) {
        uint32_t id=0;std::uint16_t bonus[6]{};
        const auto node=worn[slot]==~0u?0:findNode(worn[slot],id);
        if(!node || !copy(node+(slot?0x3c:0x30),bonus,sizeof bonus)) continue;
        for(unsigned i=0;i<6;++i) sum[i]+=bonus[i];
    }
    for(unsigned i=0;i<6;++i) out[i]=static_cast<std::int16_t>(std::min(sum[i],999u));
    return true;
}
// Worn dress (slot 0): level +0x24, HP +0x28, maximum +0x2c.
inline void wornDress(uintptr_t owner,Status& out) {
    uint32_t id=0;
    const auto node=findNode(read<uint32_t>(owner+0x154,~0u),id);
    std::int32_t values[3]{};
    if(!node || (id>>12)!=5 || !copy(node+0x24,values,sizeof values) || values[0]<=0 || values[2]<=0) return;
    out.dressLevel=values[0];out.dressHp=values[1];out.dressMaxHp=values[2];
    if(out.visible) out.dressBytes=captureFfx2LmText(static_cast<std::uint16_t>(id),0,out.dress.data(),static_cast<unsigned>(out.dress.size()));
}
// Overall Status draws the type 0 owner's node; 0x585840 shows EXP to next
// level as table 0x13 record (level) word +2 minus EXP total +0x8c below 99.
inline bool playerStatus(uintptr_t dungeon,Status& out) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    std::int32_t values[6]{};
    if(!owner || type!=0 || !copy(owner+0x10,values,sizeof values) || !effectiveStats(owner,out.stats)) return false;
    out.level=values[0];out.hp=values[1];out.maxHp=values[2];out.mp=values[3];out.maxMp=values[4];out.experience=values[5];
    std::uint16_t next=0;
    if(out.level<99 && ffx2LmRecordWord(0x13,static_cast<unsigned>(out.level),2,next))
        out.toNext=std::max<std::int32_t>(0,next-read<std::int32_t>(owner+0x8c,next));
    out.visible=out.level>0 && out.maxHp>0;
    wornDress(owner,out);
    return out.visible;
}
// The Status dress row adds its level and HP to the dress name.
inline void dressRow(uintptr_t dungeon,Status& out) {
    uint32_t type=0;
    const auto owner=ownerNode(dungeon,type);
    if(owner && type==0) wornDress(owner,out);
}
inline unsigned message(uintptr_t table,unsigned row) {
    const auto id=read<unsigned>(address(0)+table+row*4);
    return (id>>12)==9?id:0;
}
// Config rows 0-3 keep one dword each from RVA 0xa0e718 (getter 0x5aa470).
// Option labels pair from 0x946f10: rows 0 and 1 start at 0 (Display,
// Hide), row 2 at 2 (Mono, Stereo). Row 3 Vibration labels 0x901e and 0x901f
// draw as "?" in English, so that row speaks the option number.
inline constexpr unsigned ConfigRows=4,ConfigOption=0x40000;
inline unsigned configValue(unsigned row) {
    const auto value=row<ConfigRows?read<unsigned>(address(0)+0xa0e718+row*4,~0u):~0u;
    return value<=1?value:~0u;
}
inline unsigned configLabel(unsigned row,unsigned value) {
    return row<3 && value<=1?message(0x946f10,(row==2?2:0)+value):0;
}
inline unsigned selection(unsigned n,unsigned row,const Event& update,uintptr_t dungeon) {
    switch(n) {
    case 3:return message(0x946a18,row);
    case 19:return message(0x946ee0,row);
    case 20:return message(0x946ef0,row);
    case 21: {
        const auto parent=read<std::int16_t>(panelAt(21)+0x10,-1);
        return parent>=0 && parent<static_cast<int>(ConfigRows) && row<=1?ConfigOption|parent<<4|row:0;
    }
    case 16: {
        // 0x576620 and 0x579f85 share the ready list, independent of
        // the panel's maximum row count.
        const auto list=site(Ffx2Only::LmDungeon)+0x318;
        const auto count=read<unsigned>(list+0x20);
        if(count>16 || row>=count) return 0;
        const auto id=read<uint16_t>(list+row*2);
        return (id>>12)==3 || (id>>12)==5 || (id>>12)==6?id:0;
    }
    case 9: {
        bool known=false;
        const auto id=picker(row,dungeon,known);
        if(known) return id;
        break;
    }
    case 11:return dressSlot(row,dungeon);
    case 4:
        // 0x578a40 passes the raw cursor to 0x563470.
        if(const auto id=inventory(dungeon,row)) return id;
        if(emptySlot(dungeon,row)) return EmptyRow;
        break;
    case Confirm:return ConfirmPrompt; // Rows are menu text 0x1092 Yes and 0x1093 No.
    case 22:
        if(row==0) return 0x903f;
        if(row==7) return 0x9040;
        if(row==1) {
            // 0x579310 splits D+10470 into table (bits 12-15) and record,
            // then draws record +4. The screen shows the player there.
            const auto who=read<unsigned>(dungeon+0x10470,~0u);
            return who<=0xafff?PlayerRow|who:0;
        }
        // Rows 2 through 6 read the worn UIDs at node +0x154 (0x579484).
        if(row>=2 && row<=6) return dressSlot(row-2,dungeon);
        break;
    }
    // A qualified selector can resolve the new ID before committing +8.
    // Accept either endpoint of this update, never an intermediate cursor.
    if(observed.panel!=n || observed.epoch!=update.epoch) return 0;
    const auto entryRow=static_cast<unsigned>(update.before[EntryRowSlot]);
    return observed.cursor==row || (entryRow!=0xffff && observed.cursor==entryRow)?observed.id:0;
}

struct MenuSnapshot {
    bool automatic=false;
    unsigned ticket=0,id=0,charsetBytes=0,nameBytes=0,helpBytes=0,page=0,pages=0,mpCost=0;
    unsigned valueBytes=0,option=0; // option is a 1-based number for unlabeled Config values.
    int bullets=-1;
    std::array<std::uint8_t,ffx2menu::EnglishCharsetBytes> charset{};
    std::array<std::uint8_t,96> name{};
    std::array<std::uint8_t,48> value{};
    std::array<std::uint8_t,512> help{};
    Status status{};
};
ffx2menu::ListVisit focus;
std::atomic<unsigned> revision{1};
unsigned submittedRevision=0; // Native owner only.
uintptr_t currentPanel=0;
void leave(uintptr_t panel) {
    if(focus.window==panel && panel) {focus={};++revision;}
    if(currentPanel==panel) currentPanel=0;
}

void appendStatus(std::wstring& detail,const Status& v,const ffx2text::Charset& charset) {
    const auto append=[&](const std::wstring& line) {
        if(line.empty()) return;
        if(!detail.empty()) detail+=detail.back()==L'.'?L" ":L". ";
        detail+=line;
    };
    if(v.visible)
        append(L"Level "+std::to_wstring(v.level)+L", HP "+std::to_wstring(v.hp)+L"/"+std::to_wstring(v.maxHp)+
            L", MP "+std::to_wstring(v.mp)+L"/"+std::to_wstring(v.maxMp));
    if(v.dressLevel>0) {
        std::wstring dress;
        if(v.dressBytes && v.dressBytes<=v.dress.size())
            dress=ffx2text::menuLine(ffx2text::decode(v.dress.data(),v.dressBytes,charset))+L" ";
        dress+=L"Lv. "+std::to_wstring(v.dressLevel)+L", HP "+std::to_wstring(v.dressHp)+L"/"+std::to_wstring(v.dressMaxHp);
        append(dress);
    }
    if(!v.visible) return;
    constexpr const wchar_t* names[]={L"Physical Att.",L"Magic",L"Physical Def.",L"Magic Def.",L"Accuracy",L"Evasion"};
    std::wstring stats;
    for(unsigned i=0;i<std::size(names);++i) {
        if(i) stats+=L", ";
        stats+=names[i];stats+=L" ";stats+=std::to_wstring(v.stats[i]);
    }
    append(stats);
    append(L"EXP "+std::to_wstring(v.experience));
    if(v.toNext>=0) append(L"EXP to next level "+std::to_wstring(v.toNext));
}

bool copyRow(MenuSnapshot& s,unsigned pane,unsigned row,uintptr_t root,bool opening) {
    if(s.id==EmptyRow || s.id==0x9047) return true;
    if(s.id&ConfigOption) {
        const unsigned parent=(s.id>>4)&0xf,choice=s.id&0xf;
        if(const auto label=configLabel(parent,choice))
            s.nameBytes=captureFfx2LmText(static_cast<uint16_t>(label),0,s.name.data(),static_cast<unsigned>(s.name.size()));
        else s.option=choice+1;
        return (s.nameBytes>=2 || s.option) && (s.charsetBytes=captureFfx2Charset(s.charset))!=0;
    }
    const auto id=static_cast<uint16_t>(s.id);
    if(pane==Confirm) {
        s.nameBytes=captureFfx2TableText(ffx2MenuTextTable(1),0x1092+row,ffx2menu::TextNameField,
            s.name.data(),static_cast<unsigned>(s.name.size()));
        if(opening)
            s.helpBytes=captureFfx2LmText(id,0,s.help.data(),static_cast<unsigned>(s.help.size()));
    } else {
        s.nameBytes=captureFfx2LmText(id,0,s.name.data(),static_cast<unsigned>(s.name.size()));
        const bool status=pane==22;
        const unsigned field=(id>>12)==3?LmCommandSecondLabel:
            (id>>12)==9 || (status && row>=1 && row<=6)?4u:8u;
        s.helpBytes=captureFfx2LmText(id,field,s.help.data(),static_cast<unsigned>(s.help.size()));
        // The Abilities list draws the MP cost from ability record +0x2a.
        std::uint16_t mp=0;
        if((id>>12)==3 && ffx2LmRecordWord(3,id,0x2a,mp)) s.mpCost=mp;
        // 0x57b444 draws the player's bullet count (rules node UID 0 +0x184)
        // after Staccato only.
        if(id==0x3013) {
            uint32_t kind=~0u;
            const auto player=findNode(0,kind);
            std::uint16_t bullets=0;
            if(player && (kind>>12)==0 && copy(player+0x184,&bullets,sizeof bullets)) s.bullets=bullets;
        }
        if(pane==20) {
            const auto value=configValue(row);
            if(const auto label=configLabel(row,value))
                s.valueBytes=captureFfx2LmText(static_cast<uint16_t>(label),0,s.value.data(),static_cast<unsigned>(s.value.size()));
            else if(value<=1) s.option=value+1;
        }
        if(status && row==0) playerStatus(root,s.status);
        if(status && row==2 && (id>>12)==5) dressRow(root,s.status);
    }
    return s.nameBytes>=2 && (s.charsetBytes=captureFfx2Charset(s.charset))!=0;
}

bool panelInRange(uintptr_t panel) {return panel>=panelAt(3) && panel<=panelAt(Confirm);}
bool eligible(const Event& e) {
    return e.epoch==generation() && nativeGameThread() && ffx2LastMission() && panelInRange(e.args[0]);
}
}

void messageSignature(uint8_t* bytes) {
    bytes[0]=0x8b;bytes[1]=0x0d;
    const auto stack=static_cast<uint32_t>(address(0)+0xa498d0);
    std::memcpy(bytes+2,&stack,sizeof stack);
}
void observe(Event& e) {
    if(e.parentRva!=ffx2HookId(ffx2Rva(Ffx2Only::PanelUpdate)) || !nativeGameThread() ||
       e.epoch!=generation() || !ffx2LastMission()) return;
    unsigned n=0,id=0;
    const auto caller=e.caller-address(0);
    if(caller==0x17891c || caller==0x176b1c) {
        n=caller==0x17891c?5:18;
        if(e.args[0]!=(n==5?9u:3u) || e.args[1]>0xfff) return;
        id=(e.args[0]<<12)|e.args[1];
    } else if(caller==0x178250 || caller==0x1782cc || caller==0x178683) {
        // Listen after save availability and row indirection, including
        // the disabled placeholder chosen at 0x57819e or 0x578223.
        n=caller==0x178683?17:15;
        id=read<unsigned>(site(Ffx2Only::LmArgument));
        if(n==17 ? (id<0x900a || id>0x900c) :
           ((id<0x900e || id>0x9011) && id!=0x9047 && id!=0x905c)) return;
    } else {
        switch(caller) {
        case 0x178b49:n=4;break;
        case 0x178cc9:n=8;break;
        case 0x177ce8:n=9;break; // Mode 0 lists 0x5683a0 rows.
        case 0x177ee9:n=10;break;
        case 0x17848d:n=17;break;
        case 0x179501:n=22;break;
        default:return;
        }
        id=read<unsigned>(site(Ffx2Only::LmArgument),~0u);
        if((id>>12)!=2 && (id>>12)!=5 && (id>>12)!=6) return;
    }
    observed={n,read<uint16_t>(panelAt(n)+8,0xffff),id,e.epoch};
}


void beforePanel(Event& e) {
    e.before[EntryRowSlot]=0xffff;
    if(!eligible(e) || !lmDungeon()) return;
    observed={};
    e.before[EntryRowSlot]=read<uint16_t>(e.args[0]+8,0xffff);
}

void afterPanel(Event& e) {
    const auto panel=e.args[0];
    if(!panelInRange(panel)) return;
    if(!eligible(e)) {leave(panel);return;}
    const auto root=lmDungeon();
    unsigned row=0,pageRows=0,rows=0;
    const auto* binding=active(panel,row,pageRows,rows);
    if(!root || !binding) {leave(panel);return;}
    if(currentPanel!=panel) {
        retireLmBrowser();
        if(focus.window && focus.window!=panel) {focus={};++revision;}
    }
    currentPanel=panel;
    const unsigned id=selection(binding->number,row,e,root);
    if(!id) {
        // A stationary dynamic list need not issue a new native lookup.
        if(focus.row!=row || focus.state!=root || binding->number==16) {
            if(focus.window==panel) {focus={};++revision;}
        }
        return;
    }
    // A changed Config value speaks its row again.
    const std::uint64_t state=binding->number==20?root|std::uint64_t{configValue(row)&0xff}<<32:root;
    if(submittedRevision==revision.load() && focus.same(panel,e.epoch,e.arrival,row,id,state)) return;
    const bool opening=e.arrival || focus.window!=panel || focus.epoch!=e.epoch || focus.state!=state;
    MenuSnapshot snapshot{};
    snapshot.id=id;snapshot.ticket=++revision;
    if(pageRows && !opening && focus.row/pageRows!=row/pageRows) {
        snapshot.page=row/pageRows+1;snapshot.pages=(rows+pageRows-1)/pageRows;
    }
    if(copyRow(snapshot,binding->number,row,root,opening) &&
       ffx2menu::captureFocus(speechq::Ffx2LmDomain,snapshot,e.epoch)) {
        focus={panel,e.epoch,row,id,state};
        submittedRevision=snapshot.ticket;
    }
}

bool prepareMenu(const speechq::Header& header,const std::wstring& bytes) {
    MenuSnapshot s;
    if(!speechq::ownedSnapshot(header,bytes,s)) return false;
    if(s.ticket!=revision.load() || s.nameBytes>s.name.size() || s.helpBytes>s.help.size() ||
       s.valueBytes>s.value.size()) return true;
    ffx2text::MenuSpeech speech;
    if(s.id==EmptyRow) speech.headline=L"Empty";
    else if(s.id==0x9047) speech.headline=L"Unavailable";
    else {
        ffx2text::Charset charset;
        if(!parseFfx2Charset(s.charset,s.charsetBytes,charset)) return true;
        auto name=ffx2text::decode(s.name.data(),s.nameBytes,charset);
        if((s.id>>12)==3) ffx2text::dropAbilityMarks(name);
        speech.headline=(s.id&ConfigOption) && s.option?L"Option "+std::to_wstring(s.option):ffx2text::menuLine(name);
        if(s.bullets>=0) speech.headline+=L", "+std::to_wstring(s.bullets)+L" bullets";
        if(s.valueBytes) speech.headline+=L", "+ffx2text::menuLine(ffx2text::decode(s.value.data(),s.valueBytes,charset));
        else if(s.option && !(s.id&ConfigOption)) speech.headline+=L", option "+std::to_wstring(s.option);
        if(s.mpCost) speech.headline+=L", "+std::to_wstring(s.mpCost)+L" MP";
        speech.description=ffx2text::menuLine(ffx2text::decode(s.help.data(),s.helpBytes,charset));
        if(s.id==ConfirmPrompt && !speech.description.empty()) {
            speech.headline=speech.description+L" "+speech.headline;
            speech.description.clear();
        }
        appendStatus(speech.description,s.status,charset);
    }
    if(speech.headline.empty()) return true;
    if(s.pages) speech.headline=L"Page "+std::to_wstring(s.page)+L" of "+std::to_wstring(s.pages)+L". "+speech.headline;
    auto anchor=header;anchor.ticketSource=&revision;anchor.ticket=s.ticket;
    ffx2menu::emitFocus(speech,s.automatic,anchor,"ffx2-last-mission-menu");
    return true;
}
void retireMenu() {
    currentPanel=0;focus={};observed={};++revision;
}
}
namespace ffx {
bool lmMenuAcceptsInput() {
    unsigned row=0;
    return lmBrowserAvailable() && lm::currentPanel && lm::active(lm::currentPanel,row);
}
}
#endif
