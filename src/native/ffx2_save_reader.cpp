// FFX-2 Save/Load list and popup reader. Hooks the save frontend's row
// population, focus, result and question callbacks in the verified FFX-2.exe.
// Last Mission shares focus and popups but fills its rows and slot counter
// through its own callbacks. The native owner copies the row and popup strings
// into owned snapshots; the preparation worker builds the speech.
#if FFX2_SUPPORT
#include "x2_boot.hpp"
#include "events.hpp"
#include "log_capture.hpp"
#include "profile.hpp"
#include "runtime.hpp"
#include "speech_domains.hpp"
#include <array>
#include <atomic>
#include <climits>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>
#include <windows.h>

namespace ffx {
namespace {
constexpr unsigned Rows=200,LastMissionRows=100;
constexpr unsigned ListPopulate=0x12b070,NewSaveRow=0x12adb0,ListOpen=0x12b380;
constexpr unsigned ListRefresh=0x12ac40,ListFocus=0x12afa0,SaveResult=0x12b290;
constexpr unsigned SaveQuestion=0x12b2f0,QuestionButton=0x12ac20,PopupClose=0x12ac80;
constexpr unsigned HideResult=0x12ac60,ListDestroy=0x12b440;
constexpr unsigned LmListPopulate=0x12b190,LmNewSaveRow=0x12aeb0,LmSlotCounter=0x12aff0;
constexpr unsigned NewSaveLabel=0x9ef748,LmNewSaveLabel=0x9ef888,PopupResultText=0x9eee68,PopupQuestionText=0x9ef2a8;
constexpr unsigned PopupYesText=0x9ef4a8,PopupNoText=0x9ef528,QuestionChoice=0x9eb3b8;
// The overwrite prompt (0x4d9) is raised from these two return addresses with No preselected.
constexpr unsigned OverwritePrompt=0x4d9,OverwriteCallerA=0x11d806,OverwriteCallerB=0x11d829;
// Slot and location use the native buffers at 0x9ec5a0 and 0x9ec5a8. Last
// Mission locations are longer and its rows add a 0x48-byte level line.
constexpr unsigned MaxSlotBytes=4,MainLocationBytes=64,MaxLocationBytes=256,MaxPlayTimeBytes=128;
constexpr unsigned MaxLevelBytes=0x48;
constexpr unsigned MaxLabelBytes=128,MaxPopupBytes=512,MaxButtonBytes=128;

enum class SnapshotKind : std::uint32_t {Row=1,NewSave,Result,Question,Button,Counter};
struct SaveSnapshot {
    std::uint32_t kind=0,slotBytes=0,locationBytes=0,playTimeBytes=0,counter=0,queued=0;
    std::uint32_t labelBytes=0,popupBytes=0,yesBytes=0,noBytes=0,choice=0xffffffffu;
    unsigned long long listSerial=0;
    unsigned long long dialogSerial=0;
    std::array<char,MaxSlotBytes> slot{};
    std::array<char,MaxLocationBytes> location{};
    std::array<char,MaxPlayTimeBytes> playTime{};
    std::array<char,MaxLabelBytes> label{};
    std::array<char,MaxPopupBytes> popup{};
    std::array<char,MaxButtonBytes> yes{};
    std::array<char,MaxButtonBytes> no{};
};
static_assert(std::is_trivially_copyable_v<SaveSnapshot> && sizeof(SaveSnapshot)%sizeof(wchar_t)==0);

struct RowRecord {
    unsigned generation=0;
    unsigned long long listSerial=0;
    bool isNewSave=false;
    std::uint32_t slotBytes=0,locationBytes=0,playTimeBytes=0,labelBytes=0;
    std::array<char,MaxSlotBytes> slot{};
    std::array<char,MaxLocationBytes> location{};
    std::array<char,MaxPlayTimeBytes> playTime{};
    std::array<char,MaxLabelBytes> label{};
};
// Native owner only.
struct SaveListCache {
    unsigned generation=0,capacity=0;
    unsigned long long listSerial=1;
    bool focused=false;
    bool hasCounter=false,rowSpoken=false;
    unsigned counter=0;
    unsigned focusIndex=0;
    unsigned long long focusSerial=0;
    bool questionOpen=false;
    bool hasChoice=false;
    unsigned long long dialogSerial=0;
    unsigned choice=0xffffffffu;
    std::array<RowRecord,Rows> rows{};
};
SaveListCache cache{};
std::atomic<unsigned long long> publishedListSerial{0};
std::atomic<unsigned long long> publishedDialogSerial{0};
std::atomic<unsigned long long> standardPopupSerial{0};
bool lmInstalled=false;

uintptr_t at(unsigned rva) {return address(0)+rva;}

// Native owner only. Copy a terminated byte string without reading past it.
bool copyTerminated(uintptr_t source,char* bytes,unsigned capacity,std::uint32_t& length,bool allowEmpty=false) {
    if(!source || !bytes || source>UINTPTR_MAX-capacity) return false;
    for(unsigned i=0;i<capacity;++i) {
        if(!copy(source+i,bytes+i,1)) return false;
        if(!bytes[i]) {length=i;return allowEmpty || i!=0;}
    }
    return false;
}
// Preparation worker only. Invalid UTF-8 yields an empty string, never a partial one.
std::wstring wide(const char* bytes,std::uint32_t length) {
    if(!length || length>INT_MAX) return {};
    const int size=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,static_cast<int>(length),nullptr,0);
    if(size<=0) return {};
    std::wstring out(static_cast<size_t>(size),L'\0');
    return MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,bytes,static_cast<int>(length),&out[0],size)==size?out:std::wstring{};
}
// Join as sentences. A part that already ends in . ? or ! gets no second
// period, and runs of spaces inside the game's strings collapse to one.
std::wstring sentences(const std::vector<std::wstring>& parts) {
    std::wstring out;
    for(const auto& part:parts) {
        if(part.empty()) continue;
        if(!out.empty()) out+=(out.back()==L'.' || out.back()==L'?' || out.back()==L'!')?L" ":L". ";
        for(wchar_t c:part) if(c!=L' ' || out.empty() || out.back()!=L' ') out+=c;
    }
    return out;
}

void alignGeneration(unsigned capacity) {
    const auto current=generation();
    if(cache.generation==current && cache.capacity==capacity) return;
    cache.generation=current;cache.capacity=capacity;
    if(++cache.listSerial==0) cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.hasCounter=false;cache.rowSpoken=false;cache.questionOpen=false;cache.hasChoice=false;
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
// Last Mission events count only after its whole optional hook set installed.
bool active(const Event& event,unsigned* rowCapacity=nullptr,bool lastMissionOnly=false) {
    if(!nativeGameThread() || event.epoch!=generation()) return false;
    const bool lm=lmInstalled && ffx2LastMission();
    if(!lm && (lastMissionOnly || !ffx2MainStory())) return false;
    const unsigned capacity=lm?LastMissionRows:Rows;
    alignGeneration(capacity);
    if(rowCapacity) *rowCapacity=capacity;
    return true;
}
void expireQuestion() {
    cache.dialogSerial=publishedDialogSerial.fetch_add(1,std::memory_order_acq_rel)+1;
}
void clearList() {
    if(++cache.listSerial==0) cache.listSerial=1;
    publishedListSerial.store(cache.listSerial,std::memory_order_release);
    cache.focused=false;cache.hasCounter=false;cache.rowSpoken=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    standardPopupSerial.fetch_add(1,std::memory_order_acq_rel);
}

void prepareSave(const speechq::Header& header,const std::wstring& owned) {
    SaveSnapshot s{};
    if(!speechq::ownedSnapshot(header,owned,s)) return;
    if(s.slotBytes>s.slot.size() || s.locationBytes>s.location.size() || s.playTimeBytes>s.playTime.size() ||
       s.labelBytes>s.label.size() || s.popupBytes>s.popup.size() || s.yesBytes>s.yes.size() || s.noBytes>s.no.size()) return;
    const auto kind=static_cast<SnapshotKind>(s.kind);
    if((kind==SnapshotKind::Row || kind==SnapshotKind::NewSave || kind==SnapshotKind::Counter) &&
       s.listSerial!=publishedListSerial.load(std::memory_order_acquire)) return;
    if((kind==SnapshotKind::Question || kind==SnapshotKind::Button) &&
       s.dialogSerial!=publishedDialogSerial.load(std::memory_order_acquire)) return;
    if(kind==SnapshotKind::Result && s.dialogSerial!=standardPopupSerial.load(std::memory_order_acquire)) return;
    std::wstring speech;
    switch(kind) {
    case SnapshotKind::Row: {
        const auto slot=wide(s.slot.data(),s.slotBytes);
        const auto location=wide(s.location.data(),s.locationBytes);
        const auto playTime=wide(s.playTime.data(),s.playTimeBytes);
        const auto level=wide(s.label.data(),s.labelBytes);
        if(slot.empty() || playTime.empty() || (s.locationBytes && location.empty()) ||
           (s.labelBytes && level.empty())) return;
        // Both Load lists show file zero as the Autosave row. Last Mission rows
        // carry their level line in the label field.
        speech=sentences({slot==L"0"?std::wstring(L"Autosave"):L"Slot "+slot,location,level,playTime});
        break;
    }
    case SnapshotKind::NewSave: speech=wide(s.label.data(),s.labelBytes); break;
    case SnapshotKind::Result: speech=wide(s.popup.data(),s.popupBytes); break;
    case SnapshotKind::Question: {
        const auto prompt=wide(s.popup.data(),s.popupBytes);
        const auto yes=wide(s.yes.data(),s.yesBytes),no=wide(s.no.data(),s.noBytes);
        if(prompt.empty() || yes.empty() || no.empty()) return;
        std::vector<std::wstring> parts{prompt,yes,no};
        if(s.choice==0) parts.push_back(L"Selected: "+no);
        else if(s.choice==1) parts.push_back(L"Selected: "+yes);
        speech=sentences(parts);
        break;
    }
    case SnapshotKind::Button:
        if(s.choice==1) speech=wide(s.yes.data(),s.yesBytes);
        else if(s.choice==0) speech=wide(s.no.data(),s.noBytes);
        break;
    case SnapshotKind::Counter:
        if(s.counter>LastMissionRows) return;
        speech=std::to_wstring(s.counter)+L"/"+std::to_wstring(LastMissionRows);
        break;
    default: return;
    }
    // A list speaks its opening text and slot counter before its first row,
    // so neither the counter nor that row cuts off what came before.
    if(header.generation==generation() && !speech.empty())
        speechq::emitOwned(std::move(speech),header,"ffx2-save-load",false,kind!=SnapshotKind::Counter && !s.queued);
}

void populateAfter(Event& event,bool lm) {
    unsigned capacity=0;
    if(!active(event,&capacity) || lm!=(capacity==LastMissionRows)) return;
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=capacity) return;
    auto& row=cache.rows[index];row.generation=0;row.listSerial=0;
    if(cache.focused && cache.focusIndex==index) cache.focused=false;
    std::uint32_t slotBytes=0,locationBytes=0,playTimeBytes=0,levelBytes=0;
    if(!copyTerminated(event.args[1],row.slot.data(),MaxSlotBytes,slotBytes) ||
       !copyTerminated(event.args[2],row.location.data(),lm?MaxLocationBytes:MainLocationBytes,locationBytes,true) ||
       (lm && !copyTerminated(event.args[5],row.label.data(),MaxLevelBytes,levelBytes)) ||
       !copyTerminated(event.args[7],row.playTime.data(),MaxPlayTimeBytes,playTimeBytes)) return;
    row.slotBytes=slotBytes;row.locationBytes=locationBytes;row.playTimeBytes=playTimeBytes;row.labelBytes=levelBytes;
    row.isNewSave=false;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void newSaveAfter(Event& event,bool lm) {
    unsigned capacity=0;
    if(!active(event,&capacity) || lm!=(capacity==LastMissionRows)) return;
    auto& row=cache.rows[0];row.generation=0;row.listSerial=0;
    if(cache.focused && cache.focusIndex==0) cache.focused=false;
    std::uint32_t labelBytes=0;
    if(!copyTerminated(at(lm?LmNewSaveLabel:NewSaveLabel),row.label.data(),MaxLabelBytes,labelBytes)) return;
    row.slotBytes=row.locationBytes=row.playTimeBytes=0;row.labelBytes=labelBytes;
    row.isNewSave=true;row.generation=event.epoch;row.listSerial=cache.listSerial;
}
void listClearBefore(Event& event) {if(active(event)) clearList();}
void focusAfter(Event& event) {
    unsigned capacity=0;
    if(!active(event,&capacity)) return;
    const auto index=static_cast<unsigned>(event.args[0]);
    if(index>=capacity) return;
    const auto& row=cache.rows[index];
    if(row.generation!=event.epoch || row.listSerial!=cache.listSerial) return;
    if(cache.focused && cache.focusIndex==index && cache.focusSerial==cache.listSerial) return;
    SaveSnapshot s{};s.kind=static_cast<std::uint32_t>(row.isNewSave?SnapshotKind::NewSave:SnapshotKind::Row);
    s.listSerial=row.listSerial;s.slotBytes=row.slotBytes;s.locationBytes=row.locationBytes;
    s.playTimeBytes=row.playTimeBytes;s.labelBytes=row.labelBytes;
    s.slot=row.slot;s.location=row.location;s.playTime=row.playTime;s.label=row.label;
    s.queued=cache.rowSpoken?0:1;
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,s,event.epoch)) return;
    cache.focused=true;cache.focusIndex=index;cache.focusSerial=cache.listSerial;cache.rowSpoken=true;
}
void counterAfter(Event& event) {
    if(!active(event,nullptr,true) || event.args[0]>LastMissionRows) return;
    const auto value=static_cast<unsigned>(event.args[0]);
    if(cache.hasCounter && cache.counter==value) return;
    SaveSnapshot s{};s.kind=static_cast<std::uint32_t>(SnapshotKind::Counter);
    s.counter=value;s.listSerial=cache.listSerial;
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,s,event.epoch)) return;
    cache.hasCounter=true;cache.counter=value;
}
void resultAfter(Event& event) {
    if(!active(event)) return;
    cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    SaveSnapshot s{};s.kind=static_cast<std::uint32_t>(SnapshotKind::Result);
    s.dialogSerial=standardPopupSerial.fetch_add(1,std::memory_order_acq_rel)+1;
    if(!copyTerminated(at(PopupResultText),s.popup.data(),MaxPopupBytes,s.popupBytes)) return;
    speechq::captureDomain(speechq::Ffx2SaveDomain,s,event.epoch);
}
void hideResultBefore(Event& event) {
    if(active(event)) standardPopupSerial.fetch_add(1,std::memory_order_acq_rel);
}
void questionAfter(Event& event) {
    if(!active(event)) return;
    cache.focused=false;cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
    SaveSnapshot s{};s.kind=static_cast<std::uint32_t>(SnapshotKind::Question);
    if(!copyTerminated(at(PopupQuestionText),s.popup.data(),MaxPopupBytes,s.popupBytes) ||
       !copyTerminated(at(PopupYesText),s.yes.data(),MaxButtonBytes,s.yesBytes) ||
       !copyTerminated(at(PopupNoText),s.no.data(),MaxButtonBytes,s.noBytes)) return;
    const bool overwrite=event.args[0]==OverwritePrompt &&
        (event.caller==at(OverwriteCallerA) || event.caller==at(OverwriteCallerB));
    const auto knownDefault=overwrite?0u:0xffffffffu;
    cache.hasChoice=overwrite;cache.choice=knownDefault;cache.questionOpen=true;
    s.choice=knownDefault;s.dialogSerial=cache.dialogSerial;
    speechq::captureDomain(speechq::Ffx2SaveDomain,s,event.epoch);
}
void buttonAfter(Event& event) {
    if(!active(event) || !cache.questionOpen) return;
    const auto selected=read<std::uint32_t>(at(QuestionChoice),0xffffffffu);
    if(selected>1 || (cache.hasChoice && cache.choice==selected)) return;
    SaveSnapshot s{};s.kind=static_cast<std::uint32_t>(SnapshotKind::Button);s.choice=selected;s.dialogSerial=cache.dialogSerial;
    if(!copyTerminated(at(PopupYesText),s.yes.data(),MaxButtonBytes,s.yesBytes) ||
       !copyTerminated(at(PopupNoText),s.no.data(),MaxButtonBytes,s.noBytes)) return;
    if(!speechq::captureDomain(speechq::Ffx2SaveDomain,s,event.epoch)) return;
    cache.hasChoice=true;cache.choice=selected;
}
void popupCloseAfter(Event& event) {
    if(!active(event)) return;
    cache.questionOpen=false;cache.hasChoice=false;expireQuestion();
}

// Code fingerprints. Bytes inside a relocated operand are skipped and the
// operand must equal the relocated address of its expected target instead.
constexpr unsigned NoRelocation=0xffffffffu;
struct Site {unsigned rva;const std::uint8_t* bytes;unsigned count;unsigned relocationOffset;unsigned relocationRva;Handler before;Handler after;};
constexpr std::uint8_t PopulatePrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t NewSavePrologue[]={0x6a,0x00,0x68,0x68,0xf6,0xde,0x00};
constexpr std::uint8_t OpenPrologue[]={0x55,0x8b,0xec,0x83,0xec,0x20,0x56};
constexpr std::uint8_t RefreshPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00};
constexpr std::uint8_t FocusPrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68};
constexpr std::uint8_t ResultPrologue[]={0x55,0x8b,0xec,0x68,0x68,0xf0,0xde,0x00};
constexpr std::uint8_t QuestionPrologue[]={0x55,0x8b,0xec,0x68,0xa8,0xf2,0xde,0x00};
constexpr std::uint8_t ButtonPrologue[]={0x8b,0x0d,0x50,0xee,0xde,0x00,0x6a,0x01};
constexpr std::uint8_t DestroyPrologue[]={0x56,0x8b,0x35,0x50,0xee,0xde,0x00};
constexpr std::uint8_t LmPopulatePrologue[]={0x55,0x8b,0xec,0xff,0x75,0x08,0x68,0,0,0,0};
constexpr std::uint8_t CounterPrologue[]={0x55,0x8b,0xec,0x68,0xe0,0xf5,0xde,0x00};
const Site sites[]={
    {ListPopulate,PopulatePrologue,sizeof PopulatePrologue,NoRelocation,0,nullptr,[](Event& e){populateAfter(e,false);}},
    {NewSaveRow,NewSavePrologue,sizeof NewSavePrologue,3,0x9ef668,nullptr,[](Event& e){newSaveAfter(e,false);}},
    {ListOpen,OpenPrologue,sizeof OpenPrologue,NoRelocation,0,listClearBefore,nullptr},
    {ListRefresh,RefreshPrologue,sizeof RefreshPrologue,2,0x9eee50,listClearBefore,nullptr},
    {ListFocus,FocusPrologue,sizeof FocusPrologue,NoRelocation,0,nullptr,focusAfter},
    {SaveResult,ResultPrologue,sizeof ResultPrologue,4,0x9ef068,nullptr,resultAfter},
    {SaveQuestion,QuestionPrologue,sizeof QuestionPrologue,4,0x9ef2a8,nullptr,questionAfter},
    {QuestionButton,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,nullptr,buttonAfter},
    {PopupClose,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,nullptr,popupCloseAfter},
    {HideResult,ButtonPrologue,sizeof ButtonPrologue,2,0x9eee50,hideResultBefore,nullptr},
    {ListDestroy,DestroyPrologue,sizeof DestroyPrologue,3,0x9eee50,listClearBefore,nullptr},
};
// Last Mission row population, its New Save row and the N/100 slot counter.
const Site lmSites[]={
    {LmListPopulate,LmPopulatePrologue,sizeof LmPopulatePrologue,7,0x9efa68,nullptr,[](Event& e){populateAfter(e,true);}},
    {LmNewSaveRow,NewSavePrologue,sizeof NewSavePrologue,3,0x9ef7c8,nullptr,[](Event& e){newSaveAfter(e,true);}},
    {LmSlotCounter,CounterPrologue,sizeof CounterPrologue,4,0x9ef5e0,nullptr,counterAfter},
};
template<size_t N> bool verifySites(const Site (&group)[N]) {
    for(const auto& site:group) {
        std::array<std::uint8_t,16> actual{};
        if(site.count>actual.size() || !copy(at(site.rva),actual.data(),site.count)) return false;
        for(unsigned i=0;i<site.count;++i) {
            if(site.relocationOffset!=NoRelocation && i>=site.relocationOffset && i<site.relocationOffset+4) continue;
            if(actual[i]!=site.bytes[i]) return false;
        }
        if(site.relocationOffset!=NoRelocation) {
            if(site.relocationOffset+4>site.count) return false;
            std::uint32_t operand=0;std::memcpy(&operand,actual.data()+site.relocationOffset,sizeof operand);
            if(operand!=static_cast<std::uint32_t>(at(site.relocationRva))) return false;
        }
    }
    return true;
}
}

bool installFfx2SaveReader() {
    if(nativeProfile!=NativeProfile::Ffx2) return false;
    if(!verifySites(sites)) {recordLog("FFX-2 save reader refused: code fingerprint mismatch");return false;}
    speechq::registerDomain(speechq::Ffx2SaveDomain,prepareSave,nullptr);
    for(const auto& site:sites)
        if(!hookAddress(at(site.rva),ffx2HookId(site.rva),site.before,site.after)) return false;
    // Optional: the main-story reader stays installed if the Last Mission set fails.
    lmInstalled=verifySites(lmSites);
    for(const auto& site:lmSites) {
        if(!lmInstalled) break;
        lmInstalled=hookAddress(at(site.rva),ffx2HookId(site.rva),site.before,site.after);
    }
    if(!lmInstalled) recordLog("FFX-2 Last Mission save hooks unavailable");
    return true;
}
}
#endif
