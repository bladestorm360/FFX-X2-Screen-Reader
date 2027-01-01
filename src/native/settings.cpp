#include "settings.hpp"
#if FFX2_SUPPORT
#include "profile.hpp"
#endif
#include "menu_list_text.hpp"
#include <atomic>
#include <algorithm>
#include <array>
#include "process_storage.hpp"
namespace ffx {
namespace {
constexpr SettingInfo options[] = {
    {L"Speech",L"Read game events with speech and braille. Menu controls remain available when disabled.",L"speech",1,0,1,1},
    {L"Combat detail",L"Normal reads actions, damage and status changes. Detailed adds command descriptions on selection.",L"combat_detail",0,0,1,1},
    {L"Autodetail",L"Read native descriptions on highlight. F7 toggles this setting; I reads the current description manually.",L"auto_detail",0,0,1,1},
    {L"Audio beacon",L"Follow the selected collision route. Stereo indicates left and right; lower pitch indicates behind; faster pings mean nearer.",L"beacon",0,0,1,1},
    {L"Beacon volume",L"Set beacon loudness from 20 to 100 percent.",L"beacon_volume",60,20,100,10},
    {L"Wall tones",L"Hear nearby collision boundaries relative to the camera. Left and right use stereo; ahead and behind use distinct pitches.",L"wall_tones",0,0,1,1},
    {L"Wall volume",L"Set wall tone loudness from 20 to 100 percent.",L"wall_volume",40,20,100,10},
    {L"Wall range",L"Distance in walking steps at which collision boundaries begin sounding.",L"wall_range",2,1,5,1},
    {L"Arrival sound",L"Play a short sound when the final route destination is reached while the audio beacon is on.",L"arrival",1,0,1,1},
    {L"Arrival volume",L"Set arrival sound loudness from 20 to 100 percent.",L"arrival_volume",60,20,100,10},
    {L"Overdrive auto-success",L"Automatic success for Tidus, Auron and Lulu. Wakka's Attack Reels selects all double-hit attack icons; other reels pause for a matching result choice.",L"overdrive_assist",0,0,1,1},
    {L"Voiced dialogue output",L"Suppress, Braille only, or Speak anyway during native voice playback. Unvoiced, paused, muted or failed voice uses normal speech. Braille only stays silent if no braille display is available. T repeats the current dialogue line while dialogue is active.",L"voiced_dialogue",0,0,2,1},
    {L"Hide unreachable destinations",L"Check destinations in the background and omit those proved unreachable. Pending or unresolved collision data keeps destinations listed. U or field right stick click toggles this filter.",L"hide_unreachable",0,0,1,1},
    {L"Race pickup cue",L"Continuous stereo centers the next available Catcher Chocobo balloon. Equal left and right means centered; louder means nearer. F6 toggles this during the race.",L"race_pickup_cue",1,0,1,1},
    {L"Partial steps",L"Read path distances to one decimal place, such as 0.6 south. Off rounds distances to whole numbers, with a minimum of one. Route geometry and audio precision are unchanged.",L"partial_steps",0,0,1,1},
    {L"Auto walk",L"Backslash walks the selected collision route. Your movement cancels immediately. Menus, dialogue, combat, map changes, lost focus and stalled routes stop walking. Interact manually on arrival.",L"auto_walk",0,0,1,1},
    {L"Speak auto walk path",L"Read route directions before walking. Off announces only Auto walking to the selected destination.",L"auto_walk_path",0,0,1,1},
    {L"Menu indexing",L"Announce the selected entry number and total in mod menus and destination lists.",L"menu_index",0,0,1,1},
    {L"Lightning warning",L"Play a short beep as the Thunder Plains warning flash begins, giving the full dodge window. Press dodge once when it sounds. Turn off Auto dodge to practise manually.",L"lightning_warning",1,0,1,1},
    {L"Lightning auto-dodge",L"Automatically dodge ordinary Thunder Plains lightning. Disabled during dialogue, menus and battle.",L"lightning_auto_dodge",0,0,1,1},
    {L"Butterfly cues",L"In the Makalania hunt, continuous stereo guides toward a blue butterfly. A low pulsing tone warns of a nearby red butterfly; steer away from that tone. Both grow louder as you approach. F6 toggles this during the hunt.",L"butterfly_cues",1,0,1,1},
    {L"Overdrive cues",L"With auto-success off, speaks Auron's button sequence, beeps for Tidus's success zone and Wakka's symbols, and reads Lulu's cast count.",L"overdrive_cues",1,0,1,1},
    {L"Polish text",L"Automatically detect the installed Polish translation when its verified area names are ready. Polish forces Polish glyphs.",L"polish_text",0,0,1,1},
    {L"Speech backend",L"Select Automatic or an available Prism backend.",L"speech_backend",0,0,15,1},
    {L"Enable hidden destinations menu for airship map",L"Enable the optional six-destination search picker. Off keeps the menu and its shortcut disabled.",L"hidden_airship_destinations",0,0,1,1},
    {L"Jecht Shot auto-success",L"Complete the original practice and timed memory prompts aboard the S.S. Winno. The game performs the shot and decides its result. Turn off to play manually.",L"jecht_assist",0,0,1,1},
    {L"Jecht Shot cues",L"With Jecht Shot auto-success off, beep and speak the direction plus Confirm for each visible memory. Press the named controls together; center prompts require Confirm alone.",L"jecht_cues",1,0,1,1},
    {L"Gagazet puzzle auto-success",L"Complete Wakka's target throw and the three-swimmer puzzle through the game's original success paths. Turn off to solve manually.",L"gagazet_assist",0,0,1,1},
    {L"Gagazet puzzle cues",L"Speak instructions, selected openings and throw timing for the Gagazet Submerged Passage puzzles.",L"gagazet_cues",1,0,1,1},
    {L"Speak punctuation names",L"Speak names for highlighted punctuation during name or password entry. Off sends the original symbols to the screen reader.",L"speak_punctuation_names",0,0,1,1},
    {L"Sin object collection",L"Enable on any Sin map before entering The Nucleus. The game collects its normal objects and awards rewards. Stays enabled across battles; turn Off to collect manually.",L"sin_collection_assist",0,0,1,1},
    {L"Chocobo training auto-success",L"Enable on Calm Lands South before starting. Automatically finish the course you choose, including a perfect Catcher result. Confirm normal reward dialogue.",L"chocobo_assist",0,0,1,1},
    {L"Remiem race auto-success",L"Enable at Remiem before starting. Finish without poles: earn the first victory and each remaining chest reward in order, then use the normal five-chest repeat result. Confirm normal reward dialogue.",L"remiem_assist",0,0,1,1},
    {L"Butterfly hunt auto-success",L"Enable before starting. Collect seven butterflies in the current course and story phase. The normal timer and chest remain; open the chest and confirm its reward manually.",L"butterfly_assist",0,0,1,1},
    {L"Blitzball auto-win",L"Enable at team setup. Any confirmed live Action Commands option triggers a native win; setup, formation and forfeit choices do not. Native standings and prizes are preserved.",L"blitz_assist",0,0,1,1},
    // Append the persistent ID; menu order is independent, so old IDs/keys stay stable.
    {L"Automatically read extra info",L"Read the visible extra-information pane automatically. Independent of Autodetail. U repeats extra information; I repeats the selected description.",L"auto_extra_info",0,0,1,1},
    {L"Unavailable cue",unavailableCueHelp,L"unavailable_cue",0,0,1,1},
    {L"Sphere Grid node numbers",L"Say node numbers after Sphere Grid node names. Directions that require F6 always give the number to enter.",L"sphere_node_numbers",1,0,1,1},
    {L"Clock directions",L"Give destination directions as a clock position relative to the camera, such as 2 o'clock, and say above or below when the destination is at least two steps higher or lower. Off keeps compass words. Route directions always use compass words.",L"clock_directions",0,0,1,1},
    {L"Camera change cue",L"Announce sudden camera changes outside an active route.",L"camera_cuts",0,0,1,1},
    {L"Mission cues",L"Play timing cues for FFX-2 missions and puzzles. T reads the current timer or score.",L"ffx2_mission_cues",1,0,1,1}
};
static_assert(_countof(options)==static_cast<unsigned>(Setting::Count));
std::atomic<int> values[_countof(options)];
std::atomic<unsigned> revisions[_countof(options)];
const bool defaults=[] { for(unsigned i=0;i<_countof(options);++i) values[i]=options[i].initial; return true; }();
static_assert(_countof(options)<64);
constexpr uint64_t allSettings=(uint64_t{1}<<_countof(options))-1;
std::atomic<uint64_t> dirtySettings{0};
std::atomic<HANDLE> settingsWake{nullptr};
ProcessStorage<std::wstring> workerPathStorage;
std::wstring& workerPath() noexcept {return workerPathStorage.get();}
std::atomic<int> writerState{0};
std::atomic<HWND> inputDialog{nullptr};
HANDLE settingsMutex=nullptr; // Settings worker only; shared by game and launcher processes.
std::atomic<SettingsExtensionWriter> extensions[4];
#ifdef FFX_READER_TEST
SettingsWriteSinkForTest testSink=nullptr;
#endif
struct TemporarySettingsFile {
    wchar_t path[MAX_PATH]{};
    bool created=false;
    ~TemporarySettingsFile() {
        if(!created || DeleteFileW(path)) return;
        // CopyFile can preserve a read-only attribute on our temporary copy.
        const auto attributes=GetFileAttributesW(path);
        if(attributes!=INVALID_FILE_ATTRIBUTES && (attributes&FILE_ATTRIBUTE_READONLY)) {
            const auto writable=attributes&~FILE_ATTRIBUTE_READONLY;
            if(SetFileAttributesW(path,writable?writable:FILE_ATTRIBUTE_NORMAL)) DeleteFileW(path);
        }
    }
};

bool writeOwned(const int* snapshot,uint64_t dirty) {
#ifdef FFX_READER_TEST
    if(testSink) return testSink(workerPath(),snapshot,_countof(options));
#endif
    const auto& path=workerPath();
    const auto directory=path.substr(0,path.find_last_of(L"\\/")+1);
    TemporarySettingsFile staged;
    if(!GetTempFileNameW(directory.c_str(),L"ffx",0,staged.path)) {
        recordLog("settings staging failed error=%lu",GetLastError());return false;
    }
    staged.created=true;
    // Copy the latest INI under the shared mutex. Write through the same
    // profile API to preserve the encoding, other sections and unknown keys.
    const bool existed=CopyFileW(path.c_str(),staged.path,FALSE)!=0;
    if(!existed) {
        const auto error=GetLastError();
        if(error!=ERROR_FILE_NOT_FOUND) {recordLog("settings copy failed error=%lu",error);return false;}
        dirty=allSettings; // Keep the existing full defaults on first save.
    }
    for(unsigned i=0;i<_countof(options);++i) {
        if(!(dirty&(uint64_t{1}<<i))) continue;
        const auto value=std::to_wstring(snapshot[i]);
        if(!WritePrivateProfileStringW(L"Accessibility",options[i].key,value.c_str(),staged.path)) {
            recordLog("settings staged write failed error=%lu",GetLastError());return false;
        }
    }
    // Flush profile data and the staged file before moving it into place.
    // A flush-only profile call does not report success via its return value.
    WritePrivateProfileStringW(nullptr,nullptr,nullptr,staged.path);
    const auto file=CreateFileW(staged.path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
    if(file==INVALID_HANDLE_VALUE) {recordLog("settings flush open failed error=%lu",GetLastError());return false;}
    const bool flushed=FlushFileBuffers(file)!=0;
    const auto error=flushed?ERROR_SUCCESS:GetLastError();
    CloseHandle(file);
    if(!flushed) {recordLog("settings flush failed error=%lu",error);return false;}
    const DWORD moveFlags=MOVEFILE_WRITE_THROUGH|(existed?MOVEFILE_REPLACE_EXISTING:0);
    if(!MoveFileExW(staged.path,path.c_str(),moveFlags)) {
        recordLog("settings replace failed error=%lu",GetLastError());return false;
    }
    staged.created=false;
    return true;
}
bool drainOwned() {
    // Game and launcher can have independent settings workers. Keep the
    // read-copy-replace and existing Controller extension serialized across both.
    if(!settingsMutex) settingsMutex=CreateMutexW(nullptr,FALSE,L"Global\\FFXScreenReader.Settings");
    if(!settingsMutex) return false;
    const auto acquired=WaitForSingleObject(settingsMutex,0);
    if(acquired!=WAIT_OBJECT_0 && acquired!=WAIT_ABANDONED) return false;
    struct ReleaseSettingsMutex {~ReleaseSettingsMutex() {ReleaseMutex(settingsMutex);}} release;

    const auto dirty=dirtySettings.exchange(0);
    bool completed=true;
    if(dirty) {
        std::array<int,_countof(options)> snapshot{};
        for(unsigned i=0;i<snapshot.size();++i) snapshot[i]=values[i].load();
        try {completed=writeOwned(snapshot.data(),dirty);}
        catch(...) {completed=false;recordLog("settings save failed before publication");}
        if(!completed) dirtySettings.fetch_or(dirty);
    }
    for(auto& extension:extensions) if(const auto write=extension.load(std::memory_order_acquire))
        if(!write(workerPath())) completed=false;
    return completed && !dirtySettings.load();
}
DWORD WINAPI settingsWorker(void*) {
    DWORD timeout=INFINITE;
    for(;;) {
        WaitForSingleObject(settingsWake.load(),timeout);
        // A failed filesystem operation never becomes a busy retry loop.
        timeout=drainOwned()?INFINITE:1000;
    }
}
}
const SettingInfo& settingInfo(Setting id) { return options[static_cast<unsigned>(id)]; }
int setting(Setting id) { return values[static_cast<unsigned>(id)].load(); }
std::wstring settingsPath() {
    wchar_t path[MAX_PATH]{};
    const auto length=GetModuleFileNameW(nullptr,path,MAX_PATH);
    if(!length || length>=MAX_PATH) return {};
    std::wstring result(path); const auto slash=result.find_last_of(L"\\/");
    if(slash==std::wstring::npos) return {};
#ifdef FFX_ACCESSIBILITY_TEST
    return result.substr(0,slash+1)+L"FFXAccessibility.fixture-"+std::to_wstring(GetCurrentProcessId())+L".ini";
#else
#if FFX2_SUPPORT
    if(ffx2Executable(path)) return result.substr(0,slash+1)+L"FFX2Accessibility.ini";
#endif
    return result.substr(0,slash+1)+L"FFXAccessibility.ini";
#endif
}
void loadSettings() {
    const auto path=settingsPath(); if(path.empty()) return;
    for(unsigned i=0;i<_countof(options);++i) {
        const auto& option=options[i];
        const int value=GetPrivateProfileIntW(L"Accessibility",option.key,option.initial,path.c_str());
        values[i]=value>=option.minimum && value<=option.maximum?value:option.initial;
    }
}
void wakeSettingsWriter() noexcept {if(const auto wake=settingsWake.load(std::memory_order_acquire)) SetEvent(wake);}
bool registerSettingsWriterExtension(unsigned slot,SettingsExtensionWriter write) {
    if(slot>=_countof(extensions) || !write) return false;
    SettingsExtensionWriter expected=nullptr;
    if(!extensions[slot].compare_exchange_strong(expected,write,std::memory_order_release) && expected!=write) return false;
    wakeSettingsWriter();return true;
}
bool startSettingsWriter(HMODULE module) {
    (void)module;
    int expected=0;
    if(!writerState.compare_exchange_strong(expected,1)) return writerState.load()==2;
    HMODULE pinned=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_PIN,
        reinterpret_cast<LPCWSTR>(&startSettingsWriter),&pinned)) {writerState=3;return false;}
    workerPathStorage.prepare();
    workerPath()=settingsPath(); if(workerPath().empty()) {writerState=3;return false;}
    const auto wake=CreateEventW(nullptr,FALSE,FALSE,nullptr); if(!wake) {writerState=3;return false;}
    settingsWake.store(wake);
    const auto thread=CreateThread(nullptr,0,settingsWorker,nullptr,0,nullptr);
    // Once published, the handle remains valid for process life, even if
    // thread creation fails. A producer may already have copied it.
    if(!thread) {writerState=3;return false;}
    writerState=2;
    CloseHandle(thread);
    if(dirtySettings.load()) SetEvent(wake);
    return true;
}
unsigned settingRevision(Setting id) {return revisions[static_cast<unsigned>(id)].load(std::memory_order_acquire);}
void setSetting(Setting id,int value) {
    const auto& option=settingInfo(id);
    const auto next=std::clamp(value,option.minimum,option.maximum);
    const auto index=static_cast<unsigned>(id);
    if(values[index].exchange(next)==next) return;
    revisions[index].fetch_add(1,std::memory_order_release);
    dirtySettings.fetch_or(uint64_t{1}<<index);
    wakeSettingsWriter();
}
void adjustSetting(Setting id,int delta) {
    const auto& option=settingInfo(id);
    if(id==Setting::VoicedDialogue) { setSetting(id,(setting(id)+delta%3+3)%3); return; }
    setSetting(id,option.maximum==1?1-setting(id):setting(id)+delta*option.step);
}
std::wstring settingValue(Setting id) {
    const auto& option=settingInfo(id);
    if(id==Setting::VoicedDialogue) {
        static const wchar_t* names[]={L"Suppress",L"Braille only",L"Speak anyway"};
        return names[setting(id)];
    }
    if(id==Setting::CombatDetail) return setting(id)?L"Detailed":L"Normal";
    if(id==Setting::PolishText) { static const wchar_t* names[]={L"Auto",L"Polish"}; return names[setting(id)]; }
    if(option.maximum==1) return setting(id)?L"On":L"Off";
    return std::to_wstring(setting(id))+(id==Setting::WallRange?L" steps":L" percent");
}
std::wstring menuIndex(unsigned selected,unsigned count) {
    return setting(Setting::MenuIndex)?L", "+std::to_wstring(selected+1)+L" of "+std::to_wstring(count):L"";
}
void setInputDialogWindow(HWND window) {inputDialog.store(window,std::memory_order_release);}
static bool dialogFocused(HWND window) {
    const auto dialog=inputDialog.load(std::memory_order_acquire);
    return dialog && GetAncestor(window,GA_ROOT)==dialog;
}
bool inputDialogActive() {return dialogFocused(GetForegroundWindow());}
GameFocusState gameFocusState() {
    // The process and dialog checks must describe the same foreground sample.
    const auto window=GetForegroundWindow();
#ifdef FFX_READER_TEST
    extern bool testForeground;
    if(!testForeground) return GameFocusState::Foreign;
#else
    DWORD pid=0;
    if(!window || !GetWindowThreadProcessId(window,&pid) || !pid) return GameFocusState::Unavailable;
    if(pid!=GetCurrentProcessId()) return GameFocusState::Foreign;
#endif
    return dialogFocused(window)?GameFocusState::InputDialog:GameFocusState::Game;
}
bool gameFocused() {return gameFocusState()==GameFocusState::Game;}
#ifdef FFX_READER_TEST
void drainSettingsForTest() {
    // Fixtures without a worker drive the same owned-write routine explicitly.
    if(writerState.load()!=0) return;
    workerPathStorage.prepare();
    if(workerPath().empty()) workerPath()=settingsPath();
    for(unsigned attempt=0;attempt<8 && !drainOwned();++attempt) {}
}
void setSettingsWriteSinkForTest(SettingsWriteSinkForTest sink) { testSink=sink; }
#endif
}
