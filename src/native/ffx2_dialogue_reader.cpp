// FFX-2 field dialogue reader. Speaks each new dialogue page once as the
// game prepares it, with a colon after a leading speaker name. On a choice
// page it then speaks the focused choice, and each choice the cursor moves
// to; a blank choice row is "Empty". Numeric entry speaks the value, then
// the digit under the cursor as it changes. Character, item, auto-ability
// and location names, numbers, field time and button labels that the page
// draws through tokens are resolved on the native owner; a page with a
// token the reader cannot resolve stays silent rather than drop a word.
// T repeats the last plain dialogue page while its window stays open.
// Last Mission uses the same windows and binds shop rows from visible columns.
// Addresses and evidence: profile.hpp (ffx2OnlyAddresses).
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "ffx2_dialogue_text.hpp"
#include "ffx2_gagazet.hpp"
#include "ffx2_encoded_copy.hpp"
#include "ffx2_list_window.hpp"
#include "ffx2_table_text.hpp"
#include "ffx2_checkpoint.hpp"
#include "process_storage.hpp"
#include "ready_text.hpp"
#include "speech_domains.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include <windows.h>
#include <atomic>
#include <climits>
#include <cctype>
#include <cmath>
#include <cstring>

namespace ffx {
namespace {
uintptr_t ffx2Address(Ffx2Only name) {return address(0)+ffx2Rva(name);}
// All offsets are from X-2's own setters, page preparer and choice callback.
// FFX uses separate window/cursor objects.
constexpr unsigned SlotLimit=8,PageOffset=0xf4,CursorState=0x144,CursorEnabled=0x146,CursorRow=0x148;
// Numeric entry 0x392490: callback +0x130, value +0x150, digit cursor +0x148,
// digit count +0x14a.
constexpr unsigned InputCallback=0x130,NumberValue=0x150,NumberDigits=0x14a,NumberView=0x158;
constexpr unsigned NoMacro=ffx2copy::KeepToken,MacroBytes=256;
// Token 12: 16-byte value records per slot; button entries with offset 0xa
// show a device placeholder (VA 0xd63f68 or 0xd63f78) instead of text.
constexpr unsigned ValueRecordBytes=16,ButtonPlaceholder=0xa;
struct Packet {
    std::array<std::uint8_t,4096> text{};
    std::array<std::uint8_t,2048> columns{};
    std::array<unsigned,SlotLimit> columnLengths{};
    std::array<int,SlotLimit> columnShift{};
    std::array<std::uint8_t,1024> charset{}; // Loaded table through its NUL.
    unsigned textLength=0,charsetLength=0,slot=0,row=0,version=0,page=0,room=0;
    unsigned speaker=0; // End of a leading speaker name in text, or 0.
    unsigned valueTokens=0;
    bool focus=false,interrupt=false,jump=false,lastMission=false;
    ULONGLONG copiedAt=0,captureMs=0;
    // Numeric entry packets carry no text.
    bool number=false,openingValue=false;
    std::uint32_t value=0;unsigned digits=0,cursor=0,valueVersion=0;
    ffx2text::FieldTimes times{};
    ffx2text::FieldIconNames icons{};
};
struct Number {
    uintptr_t window=0;
    unsigned epoch=0,lifetime=0,value=0,digits=0,cursor=0,valueVersion=0;
    bool openingValue=false,submitted=false;
};
struct Seen {
    uintptr_t window=0,source=0;
    unsigned epoch=0,lifetime=0,row=~0u,page=0;
};
// Native owner only.
std::array<Seen,SlotLimit> lastQueued{};
// Last Mission can reset a visible window about once per frame. The
// December 22 probe saw an identical new message after a gap of about 300 ms.
// When the window never reports closing, require the fork's 150 ms boundary,
// counted as 9 native input updates at 60 fps.
constexpr unsigned LmRefreshGapFrames=9;
// Native owner only. Advanced once per native input update.
unsigned lmFrames=0;
struct LmPage {
    uintptr_t window=0;
    unsigned epoch=0,bytes=0;
    std::uint64_t content=0;
    unsigned seen=0;
    bool reset=false;
};
std::array<LmPage,SlotLimit> lmPages{};
std::array<Number,SlotLimit> lastNumber{};
std::array<unsigned,SlotLimit> lifetimes{};
std::array<unsigned,SlotLimit> pageSerial{};
// Page version per slot. A newer capture or window lifetime retires queued
// speech and the repeat of an older page.
std::array<std::atomic<unsigned>,SlotLimit> versions{};
// A newer value or cursor position retires numeric speech independently.
std::array<std::atomic<unsigned>,SlotLimit> numberVersions{},deliveredValues{};
// Open page serial per slot, 0 once its window lifetime ends. Prompts carry
// it as their ticket, so a choice move never retires the page's prompt.
std::array<std::atomic<unsigned>,SlotLimit> openPages{};
struct Review {unsigned slot=SlotLimit,version=0;};
bool sameReview(Review a,Review b) {return a.slot==b.slot && a.version==b.version;}
Review currentDialogue; // Native owner only.
std::atomic<Review> rememberedDialogue{Review{}};
static_assert(std::atomic<Review>::is_always_lock_free);
// Preparation worker only: the spoken text of the remembered page.
struct Remembered {Review page;std::wstring text;};
ProcessStorage<Remembered> remembered;
// Preparation worker only. A superseded first capture cannot lose the prompt.
std::array<unsigned,SlotLimit> promptPages{},choicePages{};
unsigned workerEpoch=0;

unsigned nameText(const ffx2text::FieldMacro& macro,std::uint8_t* text);
bool captureFieldTime(unsigned slot,bool global,ffx2text::FieldTime& value) {
    if(ffx2text::validFieldTime(value)) return true;
    if(global) {
        const auto mode=read<std::uint8_t>(ffx2Address(Ffx2Only::FieldTimeMode),0xff);
        std::uint8_t boosted=0;
        if(mode>1 || !copy(ffx2Address(Ffx2Only::FieldTimeSpeedFlag),&boosted,sizeof boosted)) return false;
        const auto save=ffx2Address(Ffx2Only::FieldSave);
        value.seconds=read<std::int32_t>(save+0x12c,-1);
        const auto frames=read<std::int32_t>(save+0x130,-1);
        if(value.seconds<0 || frames<0 || frames>INT32_MAX/100) return false;
        unsigned speed=1;
        if(boosted) {
            const auto choice=read<std::uint32_t>(ffx2Address(Ffx2Only::FieldTimeSpeedIndex),~0u);
            if(choice>2) return false;
            speed=1u<<choice;
            if(read<float>(ffx2Address(Ffx2Only::FieldTimeSpeeds)+choice*4)!=static_cast<float>(speed)) return false;
        }
        value.final=static_cast<std::int32_t>(static_cast<std::int64_t>(frames)*100*speed/(mode?50:90));
    } else {
        const auto records=read<uintptr_t>(ffx2Address(Ffx2Only::ValueRecords)+slot*4);
        if(!records) return false;
        value.seconds=read<std::int32_t>(records+0x64,-1);
        value.final=read<std::int32_t>(records+0x74,-1);
    }
    return ffx2text::validFieldTime(value);
}
// Token 12 value record of the window slot: text, or a number's digits.
unsigned valueText(unsigned slot,unsigned index,std::uint8_t* text) {
    const auto records=read<uintptr_t>(ffx2Address(Ffx2Only::ValueRecords)+slot*4);
    if(!records) return 0;
    const auto record=records+index*ValueRecordBytes;
    const auto type=read<std::uint8_t>(record+1,0xff);
    std::int32_t raw=0;
    if(!copy(record+4,&raw,sizeof raw)) return 0;
    if(type==0x33 || type==0x36 || (type>=0x13 && type<=0x23))
        return nameText(ffx2text::fieldValueMacro(type,static_cast<std::uint32_t>(raw)),text);
    const auto kind=ffx2text::fieldValueKind(type);
    if(kind==ffx2text::ValueKind::Text) return captureFfx2Encoded(static_cast<std::uint32_t>(raw),text,MacroBytes);
    if(kind!=ffx2text::ValueKind::Number) return 0;
    const auto digits=ffx2text::fieldValueDigits(raw,text,MacroBytes-1);
    if(digits) text[digits]=0;
    return digits?digits+1:0;
}
// Token 12 button text: word offsets every 4 bytes from the table start.
unsigned buttonText(unsigned index,std::uint8_t* text) {
    const auto table=read<uintptr_t>(ffx2Address(Ffx2Only::ButtonText));
    const auto offset=table?read<std::uint16_t>(table+index*4,ButtonPlaceholder):ButtonPlaceholder;
    return offset==ButtonPlaceholder?0:captureFfx2Encoded(table+offset,text,MacroBytes);
}
// Copies the string a table-backed token shows, as getter 0x399fd0 finds
// it. Returns the length with the terminator, or 0.
unsigned nameText(const ffx2text::FieldMacro& macro,std::uint8_t* text) {
    using ffx2text::MacroSource;
    if(macro.source==MacroSource::Character)
        return captureFfx2CharacterName(macro.index,text,MacroBytes);
    if(macro.source==MacroSource::Item)
        return captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelItemText)),macro.index,ffx2menu::TextNameField,text,MacroBytes);
    if(macro.source==MacroSource::AutoAbility)
        return captureFfx2TableText(read<uintptr_t>(ffx2Address(Ffx2Only::KernelAutoAbilityText)),macro.index,ffx2menu::TextNameField,text,MacroBytes);
    // The location getter bounds its index by the first offset; do the same.
    return macro.source==MacroSource::Bank?captureFfx2BankText(macro.bankOffset,macro.index,text,MacroBytes):0;
}
// Writes the resolved text over the token. NoMacro keeps the token, which
// the decoder then refuses.
unsigned resolveMacro(std::uint8_t code,std::uint8_t parameter,unsigned slot,std::uint8_t* out,unsigned capacity) {
    const auto macro=ffx2text::fieldMacro(code,parameter);
    if(macro.source==ffx2text::MacroSource::None) return NoMacro;
    std::uint8_t text[MacroBytes]{};
    unsigned length=0;
    if(macro.source==ffx2text::MacroSource::Value) length=valueText(slot,macro.index,text);
    else if(macro.source==ffx2text::MacroSource::Button) length=buttonText(macro.index,text);
    else length=nameText(macro,text);
    return ffx2copy::replaceWithEncoded(out,capacity,text,length);
}
// Dialogue pages open with a speaker line: a party name (13 xx) or a
// dictionary name (19 xx), then 03. Event text has 3566 and 3925 of them.
// A colon after the name keeps it apart from the line it introduces. The
// worker adds it to its own copy; page checks keep the captured layout.
unsigned markSpeaker(std::uint8_t* out,unsigned length,unsigned capacity,unsigned speaker) {
    constexpr std::uint8_t Colon=0x4a; // ':' in ffx2sjistbl_us.bin
    if(!speaker || speaker+2>=length || out[speaker]!=0x03 || length>=capacity) return length;
    std::memmove(out+speaker+1,out+speaker,length-speaker);
    out[speaker]=Colon;
    return length+1;
}
// True when [from, to) holds only two-byte layout tokens. Choice pages
// open with 09 30 before the speaker name (Lulu's rest prompt, Besaid).
bool onlyLayout(const std::uint8_t* from,const std::uint8_t* to) {
    while(from<to && *from>=6 && *from<=0x2f && to-from>=2) from+=2;
    return from==to;
}
// True when [from, to) is a short run of glyphs between two names, as in
// the joint speaker line "Paine & Rikku".
bool speakerJoiner(const std::uint8_t* from,const std::uint8_t* to) {
    if(to-from<1 || to-from>4) return false;
    while(from<to && *from>=0x30) ++from;
    return from==to;
}
unsigned copyPage(uintptr_t source,unsigned slot,Packet& packet,std::uint8_t* out,unsigned capacity) {
    if(!source || source>UINTPTR_MAX-capacity) return 0;
    packet.speaker=0;packet.valueTokens=0;
    Ffx2GuardedReader reader(source,capacity);
    return ffx2copy::copyEncoded(out,capacity,ffx2copy::End::Page,reader,
        [&](std::uint8_t code,std::uint8_t parameter,std::uint8_t* destination,unsigned available) {
            if(code==0x12 && parameter>=0xe0 && parameter<=0xef) {
                const bool global=parameter<0xe4;
                return captureFieldTime(slot,global,global?packet.times.global:packet.times.slot)
                    ? ffx2copy::KeepToken : ffx2copy::FailToken;
            }
            if(code==0x0b && !captureFfx2Icon(parameter,packet.icons)) return ffx2copy::FailToken;
            if(code==0x12 && parameter>=0x30 && parameter<0xe0) ++packet.valueTokens;
            const auto written=resolveMacro(code,parameter,slot,destination,available);
            if((code==0x13 || code==0x19) && written && written<ffx2copy::FailToken
                && (onlyLayout(out,destination) || (packet.speaker && speakerJoiner(out+packet.speaker,destination))))
                packet.speaker=static_cast<unsigned>(destination-out)+written;
            return written;
        });
}
constexpr unsigned WindowGroup=0x0a,WindowY=0x18;
constexpr float ColumnLineHeight=18.f,ColumnReach=2*ColumnLineHeight;
struct Selector {unsigned slot=SlotLimit;uintptr_t window=0;};

uintptr_t fieldWindow(unsigned slot) {
    const auto window=read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+slot*4);
    if(!window || window>UINTPTR_MAX-NumberView || read<uint8_t>(window)!=1 ||
       read<uint8_t>(window+1,255)!=slot) return 0;
    return window;
}
Selector lastMissionSelector() {
    for(unsigned slot=0;slot<SlotLimit;++slot) {
        const auto window=fieldWindow(slot);
        if(window && read<uint8_t>(window+CursorEnabled)==1 && read<uint16_t>(window+CursorState)==1)
            return {slot,window};
    }
    return {};
}
// The Last Mission battle log is group 3 in slots 1-4, newest line lowest on
// screen, and every shown line is redrawn for each entry (probe 2027-01-01).
// A log line with another shown log line below it is history.
constexpr uint16_t BattleLogGroup=3;
bool olderLogLine(unsigned slot,uintptr_t window) {
    if(read<uint16_t>(window+WindowGroup,0xffff)!=BattleLogGroup) return false;
    const float y=read<float>(window+WindowY,NAN);
    for(unsigned other=0;other<SlotLimit;++other) {
        const auto line=other==slot?0:fieldWindow(other);
        if(line && read<uint16_t>(line+WindowGroup,0xffff)==BattleLogGroup && read<float>(line+WindowY,NAN)>y) return true;
    }
    return false;
}
bool columnOffset(const Selector& selector,unsigned slot,uintptr_t window,float& offset) {
    // The shop speaker/prompt group is 4. The Buy and Sell rows and price
    // columns are separate windows drawn within two lines of the selector.
    if(!selector.window || selector.slot==slot || read<uint16_t>(window+WindowGroup,0xffff)==4) return false;
    offset=read<float>(window+WindowY,NAN)-read<float>(selector.window+WindowY,NAN);
    return offset>=-ColumnReach && offset<=ColumnReach;
}
void copyLastMissionColumns(const Selector& selector,Packet& p) {
    unsigned used=0;
    for(unsigned slot=0;slot<SlotLimit && used<p.columns.size();++slot) {
        const auto window=fieldWindow(slot);
        float offset=0;
        if(!window || !columnOffset(selector,slot,window,offset)) continue;
        const auto length=copyPage(read<uintptr_t>(window+PageOffset),slot,p,p.columns.data()+used,
            static_cast<unsigned>(p.columns.size())-used);
        p.columnLengths[slot]=length;used+=length;
        p.columnShift[slot]=static_cast<int>(std::round(offset/ColumnLineHeight));
    }
}
std::uint64_t pageContent(const Packet& p) {
    std::uint64_t hash=14695981039346656037ull;
    for(unsigned i=0;i<p.textLength;++i) hash=(hash^p.text[i])*1099511628211ull;
    return hash;
}

void beginLifetime(Event& e) {
    if(e.epoch!=generation()) return;
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<SlotLimit) {
        if(ffx2LastMission()) {
            if(!nativeGameThread()) return;
            // Last Mission reopens and re-sets a shown message every frame.
            // At these calls the window is not yet marked shown (probe
            // 2027-01-01), so compare the slot's raw window pointer.
            const auto window=read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+slot*4);
            auto& page=lmPages[slot];
            if(window && page.window==window && page.epoch==e.epoch) {
                page.reset=true;
                return;
            }
            page={};
        }
        ++lifetimes[slot];++versions[slot];++numberVersions[slot];
        openPages[slot]=0;lastQueued[slot]={};lastNumber[slot]={};
    }
}
unsigned storyRoom() {
    return !read<std::uint8_t>(ffx2Address(Ffx2Only::BattlePhase),1)?read<std::uint16_t>(ffx2Address(Ffx2Only::FieldSave)):0;
}
bool queuePage(Packet& page,unsigned epoch,bool opening) {
    if(opening && x2checkpoint::room(page.room)) {
        x2checkpoint::Snapshot actors;
        const auto length=x2checkpoint::capture(actors);
        page.captureMs=GetTickCount64()-page.copiedAt;
        return speechq::captureDomain(speechq::Ffx2DialogueDomain,&page,sizeof page,
            reinterpret_cast<const wchar_t*>(&actors),length,epoch);
    }
    page.captureMs=GetTickCount64()-page.copiedAt;
    return speechq::captureDomain(speechq::Ffx2DialogueDomain,page,epoch);
}
void capturePage(unsigned slot,uintptr_t window,unsigned epoch,bool choice) {
    if(epoch!=generation() || slot>=SlotLimit || !window || !nativeGameThread()) return;
    const bool lastMission=ffx2LastMission();
    if((!lastMission && !ffx2MainStory()) || read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+slot*4)!=window) return;
    std::array<std::uint8_t,0x14c> view;
    const auto started=GetTickCount64();
    if(!copy(window,view.data(),view.size()) || view[0]!=1 || view[1]!=slot) {
        lmPages[slot]={};
        if(lastQueued[slot].epoch) {++versions[slot];openPages[slot]=0;lastQueued[slot]={};}
        return;
    }
    std::uint32_t source=0;std::uint16_t cursor=0;
    std::memcpy(&source,view.data()+PageOffset,sizeof(source));
    std::memcpy(&cursor,view.data()+CursorState,sizeof(cursor));
    if(!lastMission && x2gagazet::ownsHud(slot,source)) {
        if(lastQueued[slot].epoch) {++versions[slot];openPages[slot]=0;lastQueued[slot]={};}
        return;
    }
    const bool focus=view[CursorEnabled]==1 && cursor==1;
    if(choice && !focus) {
        if(lastQueued[slot].epoch && lastQueued[slot].row!=~0u) {
            ++versions[slot];lastQueued[slot].row=~0u;
        }
        return;
    }
    const unsigned row=focus?view[CursorRow]:~0u;
    if(focus && row>=ffx2text::ChoiceLimit) return;
    const auto& previous=lastQueued[slot];
    const bool same=previous.epoch==epoch && previous.lifetime==lifetimes[slot] &&
        previous.window==window && previous.source==source;
    if(same && previous.row==row && (!lastMission || focus)) return;
    Packet p;p.slot=slot;p.row=row;p.focus=focus;p.lastMission=lastMission;
    p.room=lastMission?0:storyRoom();
    p.jump=!lastMission && x2gagazet::jumpPrompt(slot,source);
    const auto selector=lastMission?lastMissionSelector():Selector{};
    if(focus && selector.slot==slot) copyLastMissionColumns(selector,p);
    p.textLength=copyPage(source,slot,p,p.text.data(),static_cast<unsigned>(p.text.size()));
    std::uint64_t content=0;
    if(lastMission && !focus && p.textLength) {
        float offset=0;
        if(p.valueTokens>=3 || columnOffset(selector,slot,window,offset)) return;
        content=pageContent(p);
        auto& last=lmPages[slot];
        const bool unchanged=last.window==window && last.epoch==epoch && last.bytes==p.textLength && last.content==content;
        if(olderLogLine(slot,window) ||
           (unchanged && (!last.reset || lmFrames-last.seen<LmRefreshGapFrames || selector.window))) {
            last={window,epoch,p.textLength,content,lmFrames};
            return;
        }
    }
    const bool samePage=same && !(lastMission && !focus);
    p.version=++versions[slot];p.page=samePage?previous.page:++pageSerial[slot];
    if(!samePage) openPages[slot]=p.page;
    p.interrupt=samePage && previous.row!=~0u && focus;
    p.copiedAt=started;
    p.charsetLength=captureFfx2FieldCharset(p.charset.data(),static_cast<unsigned>(p.charset.size()));
    if(!p.textLength || !p.charsetLength) return;
    if(queuePage(p,epoch,!samePage)) {
        if(lastMission) lmPages[slot]=focus?LmPage{}:LmPage{window,epoch,p.textLength,content,lmFrames};
        lastQueued[slot]={window,source,epoch,lifetimes[slot],row,p.page};
        currentDialogue=focus?Review{}:Review{slot,p.version};
    }
}
// T is offered only while the remembered plain page is still the open page.
bool openDialogue() {
    if(!nativeGameThread() || !nativeReaderResourcesReady() || currentDialogue.slot>=SlotLimit ||
       !sameReview(currentDialogue,rememberedDialogue.load()) ||
       currentDialogue.version!=versions[currentDialogue.slot].load() ||
       (!ffx2LastMission() && (!ffx2MainStory() || read<std::uint8_t>(ffx2Address(Ffx2Only::BattlePhase),1)))) return false;
    const auto& page=lastQueued[currentDialogue.slot];
    if(page.epoch!=generation() || !page.window || !page.source ||
       read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+4*currentDialogue.slot)!=page.window) return false;
    return read<std::uint8_t>(page.window)==1 && read<std::uint8_t>(page.window+1,255)==currentDialogue.slot &&
        read<uintptr_t>(page.window+PageOffset)==page.source && !read<std::uint8_t>(page.window+CursorEnabled,1) &&
        read<uintptr_t>(page.window+InputCallback)!=ffx2Address(Ffx2Only::FieldNumberInput);
}
void repeatDialogue(bool) {
    if(!x2gagazet::reviewHud() && openDialogue()) speechq::captureDomain(speechq::Ffx2DialogueDomain,currentDialogue,generation());
}
void pageReady(Event& e) {
    const auto window=e.args[0];
    const auto slot=read<std::uint8_t>(window+1,255);
    capturePage(slot,window,e.epoch,false);
}
void choiceUpdated(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(slot<SlotLimit) capturePage(slot,read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+slot*4),e.epoch,true);
}
// Runs after the numeric entry callback every frame; queues only changes.
void numberUpdated(Event& e) {
    const auto slot=static_cast<unsigned>(e.args[0]);
    if(e.epoch!=generation() || slot>=SlotLimit || !nativeGameThread() || !(ffx2LastMission() || ffx2MainStory())) return;
    const auto window=read<uintptr_t>(ffx2Address(Ffx2Only::FieldTextWindows)+slot*4);
    std::array<std::uint8_t,NumberView> view;
    if(!window || !copy(window,view.data(),view.size()) || view[0]!=1 || view[1]!=slot) return;
    std::uint32_t callback=0,value=0;std::uint16_t state=0;
    std::memcpy(&callback,view.data()+InputCallback,4);std::memcpy(&value,view.data()+NumberValue,4);
    std::memcpy(&state,view.data()+CursorState,2);
    const unsigned digits=view[NumberDigits],cursor=view[CursorRow];
    if(callback!=ffx2Address(Ffx2Only::FieldNumberInput)) return;
    auto& last=lastNumber[slot];
    const bool same=last.window==window && last.epoch==e.epoch && last.lifetime==lifetimes[slot];
    // State 2 completes the entry: retire a digit still waiting for speech.
    if(state==2) {if(same) {++numberVersions[slot];last={};} return;}
    if(!digits || digits>ffx2text::NumberDigitLimit || cursor>=digits) return;
    const bool sameValue=same && last.value==value && last.digits==digits;
    const bool changed=!sameValue || last.cursor!=cursor;
    if(!changed && last.submitted) return;
    const auto version=changed?++numberVersions[slot]:numberVersions[slot].load();
    if(changed) last={window,e.epoch,lifetimes[slot],value,digits,cursor,
        sameValue?last.valueVersion:version,sameValue?last.openingValue:!same,false};
    Packet p;p.number=true;p.slot=slot;p.version=version;
    if((slot==3 || slot==2) && digits==4 && !ffx2LastMission()) p.room=storyRoom();
    p.value=value;p.digits=digits;p.cursor=cursor;
    p.valueVersion=last.valueVersion;p.openingValue=last.openingValue;
    last.submitted=speechq::captureDomain(speechq::Ffx2DialogueDomain,p,e.epoch);
}
// US story pages. Work only on the captured, resolved page. Asterisks
// and stars can be entirely silent at normal punctuation settings.
float storyPrompt(const Packet& p,std::wstring& prompt) {
    if(p.jump) return 1320;
    const auto* text=p.text.data();
    const unsigned length=p.textLength-1;
    // Deck page 111. Keep the device-specific action name, including
    // remapped keys. A spoken verb also works with punctuation disabled.
    if((p.room==206 || p.room==219) && p.slot==5 && length==10 &&
       text[3]==0x0b && text[4]==0x33 && text[5]==0x3a) {
        const auto action=prompt.rfind(L" Zoom");
        if(action!=std::wstring::npos && action>0 && action+5==prompt.size())
            prompt=L"Zoom. Press "+prompt.substr(0,action)+L".";
    }
    if(p.room==121 && p.slot==1 && length==26 && text[20]==0x4a && text[21]==0x3a) {
        std::wstring digits;
        for(unsigned i=22;i<26;++i) {
            if(i>22) digits+=L", ";
            if(text[i]==0x44) digits+=i==22?L"Missing":L"missing";
            else if(text[i]>=0x30 && text[i]<=0x39) digits+=wchar_t(L'0'+text[i]-0x30);
            else return 0;
        }
        prompt=L"Collected ciphers. "+digits+L".";
    }
    if((p.room==121 || p.room==190) && !p.slot && text[0]==9 && text[1]==0x30 && text[2]==3) {
        if(length==18 && text[17]==0x3b) return 1320;
        if(length==19 && text[18]==0x48) return 330;
    }
    if(((p.room>=120 && p.room<=126) || p.room==136) && !p.slot && text[0]==9 && text[1]==0x30 && text[2]==3) {
        if(length==19 && text[3]==0x52 && text[4]==0x7e && text[18]==0x3b) return 1320;
        if(length==13 && text[3]==0x63 && text[4]==0x58 && text[12]==0x3b) return 330;
    }
    if(p.room==96 || p.room==98) {
        if(p.slot<=2 && length==5 && text[3]==0x0b &&
           ((text[0]==9 && text[1]==0x30 && text[2]==3) || (text[0]==3 && text[1]==9 && text[2]==0x30))) return 1320;
        if(p.slot==1 && length==14 && text[3]==0x58 && text[4]==0x7d && text[9]==0x5f) return 1100;
    }
    if(p.room==205 && p.slot==1 && text[3]==0x0b && text[4]==0x37) {
        if(length==18) return 880;
        if(length==16) return 1320;
    }
    if(p.room==70 && p.slot==3 && length==10 && text[3]==0x0b && text[4]==0x36) return 1320;
    if((p.room==77 || p.room==309 || p.room==53) && !p.slot && text[3]==0x0b && text[4]==0x35) {
        if(length==8) return 1100;
        if(length==10) return 660;
    }
    if(p.room==245 && length>=9 && length<=45 && text[3]==0x91 && text[length-1]==0x91) {
        for(size_t i=prompt.find(L'\u2605');i!=std::wstring::npos;i=prompt.find(L'\u2605')) {
            if(i<2 || prompt[i-2]==L' ') break;
            prompt.erase(i,1);
            prompt.insert(i-2,L"high ");
        }
    }
    return 0;
}
std::wstring numberSpeech(const Packet& p,bool digitOnly) {
    const bool places=(p.slot==3 && (p.room==121 || p.room==190)) || (p.slot==2 && p.room==100);
    if(!places) return digitOnly?ffx2text::numberDigit(p.value,p.digits,p.cursor):ffx2text::numberText(p.value,p.digits);
    auto digits=ffx2text::numberText(p.value,p.digits);
    if(p.cursor>=digits.size()) return {};
    std::wstring result;
    if(!digitOnly) {
        for(auto digit:digits) {if(!result.empty()) result+=L" ";result+=digit;}
        result+=L". ";
    }
    return result+L"Digit "+std::to_wstring(p.cursor+1)+L" of 4. "+digits[p.cursor]+L".";
}
std::wstring wide(const std::string& text) {
    return decodeReadyAscii(reinterpret_cast<const std::uint8_t*>(text.data()),static_cast<unsigned>(text.size()));
}
void repeatRemembered(const speechq::Header& header,Review request) {
    if(request.slot>=SlotLimit || request.version!=versions[request.slot].load() || !remembered.ready()) return;
    const auto& page=remembered.get();
    if(!sameReview(page.page,request) || page.text.empty()) return;
    auto output=header;output.ticketSource=&versions[request.slot];output.ticket=request.version;
    speechq::emitOwned(page.text,output,"ffx2-dialogue-repeat",false,true);
}
bool hasWords(const std::string& line) {
    return std::any_of(line.begin(),line.end(),[](unsigned char c){return std::isalnum(c)!=0 || c>=0x80;});
}
// The row marker contains no words. Pair it with the text and price at the
// same drawn line, excluding columns made entirely of layout/icon glyphs.
std::string columnRow(const Packet& p,const ffx2text::Charset& charset,unsigned line) {
    std::string result;
    unsigned at=0;
    for(unsigned slot=0;slot<SlotLimit;++slot) {
        const auto length=p.columnLengths[slot];
        if(!length) continue;
        if(length>p.columns.size()-at) return {};
        const auto column=ffx2text::decodeFieldPage(p.columns.data()+at,length,charset);
        at+=length;
        const auto index=static_cast<int>(line)-p.columnShift[slot];
        if(!column.valid || index<0 || static_cast<unsigned>(index)>=column.lines.size()) continue;
        const auto& text=column.lines[index];
        if(!hasWords(text)) continue;
        if(!result.empty()) result+=", ";
        result+=text;
    }
    return result;
}
void prepareDialogue(const speechq::Header& header,const std::wstring& owned) {
    Review request;
    if(speechq::ownedSnapshot(header,owned,request)) {repeatRemembered(header,request);return;}
    Packet p;
    constexpr auto PageUnits=sizeof(p)/sizeof(wchar_t);
    if(header.generation!=generation() || owned.size()<PageUnits) return;
    std::memcpy(&p,owned.data(),sizeof p);
    if(p.slot>=SlotLimit) return;
    if(p.number) {
        if(p.version!=numberVersions[p.slot].load()) return;
        auto number=header;number.ticketSource=&numberVersions[p.slot];number.ticket=p.version;
        // A pending full value may be superseded even after preparation. Keep
        // it in the latest utterance until the sink has submitted that value.
        const bool digitOnly=deliveredValues[p.slot].load(std::memory_order_acquire)==p.valueVersion;
        number.deliveryReceipt=&deliveredValues[p.slot];number.receiptValue=p.valueVersion;
        speechq::emitOwned(numberSpeech(p,digitOnly),number,"ffx2-dialogue-number",false,digitOnly || !p.openingValue);
        return;
    }
    // Choice speech requires the current row; the prompt only needs its page.
    auto row=header;row.ticketSource=&versions[p.slot];row.ticket=p.version;
    if(p.page!=openPages[p.slot].load()) return;
    if(!p.textLength || p.textLength>p.text.size()) return;
    ffx2text::Charset charset;
    if(p.charsetLength>p.charset.size() || !ffx2text::parseLoadedCharset(p.charset.data(),p.charsetLength,charset)) return;
    auto text=p.text;
    const auto length=markSpeaker(text.data(),p.textLength,static_cast<unsigned>(text.size()),p.speaker);
    const auto page=ffx2text::decodeFieldPage(text.data(),length,charset,p.times,p.icons);
    recordLog("FFX-2 dialogue slot=%u valid=%d capture-ms=%llu preparation-age-ms=%llu",p.slot,page.valid,p.captureMs,GetTickCount64()-p.copiedAt);
    if(!page.valid || header.generation!=generation() || p.page!=openPages[p.slot].load()) return;
    if(workerEpoch!=header.generation) {promptPages={};choicePages={};workerEpoch=header.generation;}
    const bool opening=promptPages[p.slot]!=p.page;
    if(opening && !page.prompt.empty() && (!p.lastMission || hasWords(page.prompt))) {
        auto prompt=wide(page.prompt);
        const auto cue=storyPrompt(p,prompt);
        if(x2checkpoint::room(p.room) && page.selector &&
           std::count_if(page.choices.begin(),page.choices.end(),[](const auto& c){return !c.empty();})==4) {
            const auto guards=x2checkpoint::guards(std::wstring_view(owned).substr(PageUnits));
            if(guards) prompt=std::to_wstring(guards)+(guards==1?L" guard. ":L" guards. ")+prompt;
        }
        if(cue && p.version==versions[p.slot].load()) {
            if((p.room==96 || p.room==98) && cue==1320 && GetTickCount64()-p.copiedAt>100) return;
            x2gagazet::timingCue(cue,header.generation,p.copiedAt);
        }
        if(!cue && !page.selector && !p.focus && p.version==versions[p.slot].load() && remembered.ready()) {
            const Review pageId{p.slot,p.version};
            remembered.get()={pageId,prompt};
            rememberedDialogue.store(pageId);
        }
        auto opened=header;opened.ticketSource=&openPages[p.slot];opened.ticket=p.page;
        speechq::emitOwned(prompt,opened,"ffx2-dialogue-prompt");
    }
    promptPages[p.slot]=p.page;
    if(page.selector && p.focus && p.row<page.choices.size() &&
       header.generation==generation() && p.version==versions[p.slot].load()) {
        auto label=page.choices[p.row];
        if(p.lastMission && label.empty()) label=columnRow(p,charset,page.choiceLines[p.row]);
        auto choice=label.empty()?std::wstring(L"Empty"):wide(label);
        // The opening choice follows its prompt; a cursor move replaces the last one.
        if(speechq::emitOwned(choice,row,"ffx2-dialogue-choice",false,choicePages[p.slot]==p.page && p.interrupt))
            choicePages[p.slot]=p.page;
    }
}
constexpr std::uint8_t SetPrologue[]={0x55,0x8b,0xec,0x83,0x3d};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x56,0x8b,0x75,0x08};
constexpr std::uint8_t PagePrologue[]={0x55,0x8b,0xec,0x81,0xec,0x14,0x01,0x00,0x00};
constexpr std::uint8_t ChoicePrologue[]={0x55,0x8b,0xec,0x8b,0x55,0x08,0x66,0xa1};
constexpr std::uint8_t NumberPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x14};
const ffx2menu::InputHook Hooks[]={
    {Ffx2Only::FieldTextSet,SetPrologue,sizeof SetPrologue,beginLifetime,nullptr},
    {Ffx2Only::FieldTextOpen,OpenPrologue,sizeof OpenPrologue,beginLifetime,nullptr},
    {Ffx2Only::FieldTextPage,PagePrologue,sizeof PagePrologue,nullptr,pageReady},
    {Ffx2Only::FieldTextChoice,ChoicePrologue,sizeof ChoicePrologue,nullptr,choiceUpdated},
    {Ffx2Only::FieldNumberInput,NumberPrologue,sizeof NumberPrologue,nullptr,numberUpdated},
};
}

void ffx2DialogueFrame() {
    if(nativeGameThread()) ++lmFrames;
}
bool installFfx2Dialogue() {
    remembered.prepare();
    if(!ffx2menu::installInputHooks(Hooks,speechq::Ffx2DialogueDomain,prepareDialogue,
                                    "FFX-2 dialogue hooks refused: prologue mismatch at rva=%x")) return false;
    hotkeyChordWhen('T',false,repeatDialogue,[]{return x2gagazet::reviewAvailable() || openDialogue();});
    return true;
}
}
#endif
