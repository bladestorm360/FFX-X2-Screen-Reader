#pragma once
#include "controller_model.hpp"
#include "input_help_text.hpp"
#include "input_device.hpp"
#include <atomic>
#include <string>
#include <string_view>
namespace ffx {
// Spoken names for mod keys that follow the last used input device. Text is
// resolved when it is spoken, so a device switch applies to the next message.
// The controller bindings array belongs to the native owner. This copy is safe
// to read on any thread; the owner publishes it after load and every rebind.
inline std::atomic<int> spokenControllerBindings[pad::CountCommands]{};
inline std::atomic<bool> spokenControllerBindingsReady{false};
template<class Bindings> void publishSpokenControllerBindings(const Bindings& values) {
    for(int i=0;i<pad::CountCommands;++i) spokenControllerBindings[i].store(values[i],std::memory_order_relaxed);
    spokenControllerBindingsReady.store(true,std::memory_order_release);
}
inline int spokenControllerBinding(int command) {
    if(command<0 || command>=pad::CountCommands) return -1;
    return spokenControllerBindingsReady.load(std::memory_order_acquire)?
        spokenControllerBindings[command].load(std::memory_order_relaxed):pad::defaults[command];
}
enum class ModKey {Route,PuzzleStep,PuzzlePath,ModMenu};
// Keyboard: backslash, F9, F10, F8. Controller: the saved binding; mod-layer
// commands start with View (controller.cpp: View toggles the mod layer).
inline std::wstring modKeyName(ModKey key,bool onPad=nativeInputUsesController(),unsigned locale=1) {
    const auto& words=inputHelpText(locale);
    const wchar_t* keyNames[]={locale==1?L"backslash":words.backslash,L"F9",L"F10",L"F8"};
    const auto index=static_cast<unsigned>(key);
    if(!onPad) return keyNames[index];
    if(key==ModKey::ModMenu) return std::wstring(words.viewThen)+pad::controlNames[pad::Menu];
    const int command=key==ModKey::Route?pad::Route:key==ModKey::PuzzleStep?pad::PuzzleStep:pad::PuzzlePath;
    const int control=spokenControllerBinding(command);
    if(control<0 || control>=pad::Count) return std::wstring(keyNames[index])+words.keyboard;
    const wchar_t* button=pad::controlNames[control];
    if(control<=pad::North) button=words.buttons[control];
    else if(control>=pad::L3 && control<=pad::Right) button=words.buttons[control-3];
    else if(control==pad::RT) button=words.rightTrigger;
    else if(control==pad::LT) button=words.leftTrigger;
    return (key==ModKey::Route?std::wstring():std::wstring(words.viewThen))+button;
}
// Static text written with keyboard names (guide steps, setting descriptions):
// on a controller, swap whole-word F9, F10 and backslash for the bindings.
// Shift chords have no controller equivalent and stay as written.
inline std::wstring deviceKeyText(std::wstring text,bool onPad=nativeInputUsesController(),unsigned locale=1,bool grid=false) {
    if(!onPad) return text;
    const auto& words=inputHelpText(locale);
    if(grid) {
        // Grid uses the fixed trigger pair even if field Route is rebound.
        const std::wstring_view keyboard=words.gridKeyboard;
        if(const auto at=text.find(keyboard);at!=std::wstring::npos) text.replace(at,keyboard.size(),words.gridTriggers);
        return text;
    }
    struct Token {const wchar_t* key;ModKey mod;};
    // The setting descriptions can still use the English key name while
    // contextual Help uses the selected language.
    const auto* routeKey=text.find(words.backslash)==std::wstring::npos?L"Backslash":words.backslash;
    const Token tokens[]={{L"F10",ModKey::PuzzlePath},{L"F9",ModKey::PuzzleStep},{L"backslash",ModKey::Route},{routeKey,ModKey::Route}};
    constexpr std::wstring_view modifier[]={L"Shift",L"Maj",L"May\u00fas",L"Umschalt",L"Maiusc"};
    const auto word=[](wchar_t ch) {return (ch>=L'0' && ch<=L'9') || (ch>=L'A' && ch<=L'Z') || (ch>=L'a' && ch<=L'z');};
    for(const auto& token:tokens) {
        const std::wstring_view key=token.key;
        for(size_t at=text.find(key);at!=std::wstring::npos;at=text.find(key,at)) {
            const auto end=at+key.size();
            bool shifted=false;
            if(at && (text[at-1]==L'+' || text[at-1]==L' ')) for(const auto prefix:modifier)
                if(at>prefix.size() && text.compare(at-prefix.size()-1,prefix.size(),prefix)==0) shifted=true;
            if(shifted || (at && word(text[at-1])) || (end<text.size() && word(text[end]))) {at=end;continue;}
            const auto name=modKeyName(token.mod,true,locale);text.replace(at,key.size(),name);at+=name.size();
        }
    }
    return text;
}
}
