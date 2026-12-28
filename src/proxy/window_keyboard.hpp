#pragma once
#include "fallback_device.hpp"
#include "../native/resource_reset.hpp"
#include "../native/input_device.hpp"
#include "../native/keyboard_scan.hpp"
#include "../native/log_capture.hpp"
#include <commctrl.h>
#include <algorithm>
#include <array>
#include <cstring>
#include <utility>

namespace ffx::proxy {
inline bool localRawKeyboardAbsent() {
    // Raw Input omits RDP devices. Fail closed on a remote or unknown inventory.
    if(GetSystemMetrics(SM_REMOTESESSION)) return false;
    RAWINPUTDEVICELIST devices[64];
    UINT capacity=_countof(devices);
    const auto count=GetRawInputDeviceList(devices,&capacity,sizeof(devices[0]));
    if(count>_countof(devices)) return false;
    for(UINT i=0;i<count;++i) if(devices[i].dwType==RIM_TYPEKEYBOARD) return false;
    return true;
}
constexpr DWORD keyboardType=DI8DEVTYPE_KEYBOARD | (DI8DEVTYPEKEYBOARD_PCENH<<8);
inline DIDEVICEINSTANCEA keyboardInstance() {
    DIDEVICEINSTANCEA info{};
    info.dwSize=sizeof(info);
    info.guidInstance=info.guidProduct=GUID_SysKeyboard;
    info.dwDevType=keyboardType;
    strcpy_s(info.tszInstanceName,"Keyboard");
    strcpy_s(info.tszProductName,"FFX window keyboard");
    return info;
}
inline std::atomic<bool> windowKeyboardUsed{false};
inline std::atomic_flag windowKeyboardLogged=ATOMIC_FLAG_INIT;
inline void reportWindowKeyboard() {
    if(windowKeyboardUsed.load() && logCaptureHandler.load() && !windowKeyboardLogged.test_and_set())
        recordLog("DirectInput: using the game window keyboard input for FFX.");
}

// All event state belongs to the cooperative window's device owner. One
// acquisition chooses the native stream or the window stream for both reads.
class WindowKeyboard final : public FallbackDevice {
    enum class Source {Undecided,Native,Window};
    std::atomic<bool> reserved{false},released{false};
    std::atomic<DWORD> owner{0};
    HWND window=nullptr;
    HANDLE notification=nullptr;
    bool bindingReady=false,formatReady=false,acquired=false,lost=false,overflow=false,japanese=false;
    unsigned inputEpoch=0;
    Source source=Source::Undecided;
    std::array<BYTE,256> held{},pressed{};
    std::array<DWORD,256> pressSequence{};
    std::array<DIDEVICEOBJECTDATA,256> events{};
    DWORD capacity=0,first=0,pending=0,sequence=0;

    bool onOwner() const {return owner==GetCurrentThreadId();}
    bool canObserve() const {return bindingReady && formatReady && acquired && source!=Source::Native;}
    void clear() {
        held.fill(0);
        pressed.fill(0);
        first=pending=0;
        overflow=false;
    }
    void loseFocus() {
        if(acquired) {
            lost=true;
            acquired=false;
            clear();
            if(notification) SetEvent(notification);
        }
    }
    bool syncInputEpoch() {
        const unsigned ready=ffx::nativeResourceLoading()?0:ffx::generation();
        if(ready!=inputEpoch) {
            clear();
            inputEpoch=ready;
        }
        return ready!=0;
    }
    bool removeWindow() {
        bindingReady=false;
        if(window && !RemoveWindowSubclass(window,windowProc,reinterpret_cast<UINT_PTR>(this))) return false;
        window=nullptr;
        return true;
    }
    void selectNative() {
        source=Source::Native;
        clear();
    }
    void selectWindow() {
        if(source==Source::Window) return;
        source=Source::Window;
        windowKeyboardUsed.store(true);
        reportWindowKeyboard();
        if(notification && pending) SetEvent(notification);
    }
    HRESULT windowStatus() const {
        return acquired?DI_OK:lost?DIERR_INPUTLOST:DIERR_NOTACQUIRED;
    }
    static bool isKeyboardFormat(LPCDIDATAFORMAT format) {
        if(!format || format->dwSize!=sizeof(*format) || format->dwObjSize!=sizeof(DIOBJECTDATAFORMAT) ||
           format->dwDataSize!=256 || format->dwNumObjs!=256 || !format->rgodf) return false;
        for(unsigned i=0;i<256;++i) {
            const auto& object=format->rgodf[i];
            if(object.dwOfs!=i || DIDFT_GETINSTANCE(object.dwType)!=i || !(DIDFT_GETTYPE(object.dwType)&DIDFT_BUTTON)) return false;
        }
        return true;
    }
    static unsigned scanCode(WPARAM key,LPARAM details) {
        if(key==VK_PAUSE) return DIK_PAUSE;
        if(key==VK_SNAPSHOT) return DIK_SYSRQ;
        if(key==VK_NUMLOCK) return DIK_NUMLOCK;
        const auto raw=(static_cast<uintptr_t>(details)>>16)&0xff;
        if(raw && raw<0x80) return static_cast<unsigned>(raw)|((details&0x01000000)?0x80u:0u);
        if(raw || key>=256 || key==VK_PACKET || key==VK_PROCESSKEY) return 0;
        const auto mapped=MapVirtualKeyW(static_cast<UINT>(key),MAPVK_VK_TO_VSC_EX);
        if(!mapped) return 0;
        const bool extended=(mapped&0xff00) || (details&0x01000000) ||
            (key>=VK_PRIOR && key<=VK_DOWN) || key==VK_INSERT || key==VK_DELETE;
        return (mapped&0x7fu)|(extended?0x80u:0u);
    }
    void keyMessage(UINT message,WPARAM key,LPARAM details,DWORD time) {
        if(!canObserve() || !syncInputEpoch()) return;
        const bool down=message==WM_KEYDOWN || message==WM_SYSKEYDOWN;
        if(!down && message!=WM_KEYUP && message!=WM_SYSKEYUP) return;
        const auto scan=keyboardScan::direct(scanCode(key,details),japanese);
        if(!scan || (down && (details&0x40000000))) return;
        const BYTE value=down?0x80:0;
        if(held[scan]==value) return; // Window autorepeat is not a DirectInput edge.
        held[scan]=value;
        ++sequence;
        if(down) {
            pressed[scan]=0x80;
            pressSequence[scan]=sequence;
        }
        if(capacity) {
            if(pending==capacity) {
                first=(first+1)%capacity;
                --pending;
                overflow=true;
            }
            events[(first+pending++)%capacity]={scan,value,time,sequence,0};
        }
        if(notification) SetEvent(notification);
    }
    static LRESULT CALLBACK windowProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam,UINT_PTR,DWORD_PTR ref) {
        auto& self=*reinterpret_cast<WindowKeyboard*>(ref);
        if(message==WM_NCDESTROY || self.released.load(std::memory_order_acquire)) {
            self.loseFocus();
            const bool removed=self.removeWindow();
            if(message==WM_NCDESTROY) self.window=nullptr;
            if((removed || message==WM_NCDESTROY) && self.released.load(std::memory_order_acquire))
                self.reserved.store(false,std::memory_order_release);
        } else if(message==WM_KILLFOCUS || (message==WM_ACTIVATEAPP && !wParam) ||
                  (message==WM_ACTIVATE && LOWORD(wParam)==WA_INACTIVE)) {
            self.loseFocus();
        } else if(message==WM_KEYDOWN || message==WM_KEYUP || message==WM_SYSKEYDOWN || message==WM_SYSKEYUP) {
            self.keyMessage(message,wParam,lParam,static_cast<DWORD>(GetMessageTime()));
        }
        return DefSubclassProc(hwnd,message,wParam,lParam);
    }
public:
    bool claim(IDirectInputDevice8A* native) {
        bool free=false;
        if(!reserved.compare_exchange_strong(free,true) &&
           (!onOwner() || !released.load(std::memory_order_acquire) || window)) return false;
        released=false;
        owner=GetCurrentThreadId();
        system=native;
        window=nullptr;
        notification=nullptr;
        bindingReady=formatReady=acquired=lost=false;
        japanese=GetKeyboardType(0)==7;
        inputEpoch=0;
        capacity=sequence=0;
        source=Source::Undecided;
        clear();
        refs.store(1,std::memory_order_release);
        return true;
    }
    void suppressedMessage(const MSG& message) {
        if(refs.load(std::memory_order_acquire) && onOwner() && window==message.hwnd)
            keyMessage(message.message,message.wParam,message.lParam,message.time);
    }
    ULONG WINAPI Release() override {
        const auto remaining=--refs;
        if(remaining) return remaining;
        if(auto* native=std::exchange(system,nullptr)) native->Release();
        const auto error=GetLastError();
        // A foreign final Release never makes a cross-thread window call.
        // The window callback can detach the retired process-lifetime slot.
        if(onOwner()) {
            const bool removed=removeWindow();
            released.store(true,std::memory_order_release);
            if(removed) reserved.store(false,std::memory_order_release);
        } else released.store(true,std::memory_order_release);
        SetLastError(error);
        return 0;
    }
    HRESULT WINAPI GetCapabilities(DIDEVCAPS* caps) override {
        if(system) return system->GetCapabilities(caps);
        if(!caps || caps->dwSize!=sizeof(*caps)) return DIERR_INVALIDPARAM;
        *caps={};
        caps->dwSize=sizeof(*caps);
        caps->dwFlags=DIDC_ATTACHED;
        caps->dwDevType=keyboardType;
        caps->dwButtons=256;
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceInfo(LPDIDEVICEINSTANCEA info) override {
        if(system) return system->GetDeviceInfo(info);
        if(!info || info->dwSize!=sizeof(*info)) return DIERR_INVALIDPARAM;
        *info=keyboardInstance();
        return DI_OK;
    }
    HRESULT WINAPI SetDataFormat(LPCDIDATAFORMAT format) override {
        const auto result=system?system->SetDataFormat(format):DI_OK;
        if(FAILED(result) || !onOwner()) return system?result:DIERR_INVALIDPARAM;
        if(!system && acquired) return DIERR_ACQUIRED;
        formatReady=isKeyboardFormat(format);
        return system || formatReady?result:DIERR_INVALIDPARAM;
    }
    HRESULT WINAPI SetCooperativeLevel(HWND target,DWORD flags) override;
    HRESULT WINAPI SetEventNotification(HANDLE event) override {
        const auto result=system?system->SetEventNotification(event):DI_OK;
        if(SUCCEEDED(result) && onOwner()) notification=event;
        return result;
    }
    HRESULT WINAPI GetProperty(REFGUID property,LPDIPROPHEADER value) override {
        if(system && (!onOwner() || source!=Source::Window)) return system->GetProperty(property,value);
        if(&property!=&DIPROP_BUFFERSIZE) return FallbackDevice::GetProperty(property,value);
        if(!validBufferProperty(value)) return DIERR_INVALIDPARAM;
        reinterpret_cast<DIPROPDWORD*>(value)->dwData=capacity;
        return DI_OK;
    }
    HRESULT WINAPI SetProperty(REFGUID property,LPCDIPROPHEADER value) override {
        if(&property!=&DIPROP_BUFFERSIZE) return system?system->SetProperty(property,value):DIERR_UNSUPPORTED;
        const auto result=system?system->SetProperty(property,value):DI_OK;
        if(FAILED(result) || !onOwner()) return system?result:DIERR_INVALIDPARAM;
        if(!validBufferProperty(value)) return system?result:DIERR_INVALIDPARAM;
        if(!system && acquired) return DIERR_ACQUIRED;
        capacity=std::min<DWORD>(reinterpret_cast<const DIPROPDWORD*>(value)->dwData,static_cast<DWORD>(events.size()));
        clear();
        return result;
    }
    HRESULT WINAPI Acquire() override {
        if(onOwner() && acquired && source==Source::Window) return DI_NOEFFECT;
        const auto result=system?system->Acquire():DI_OK;
        if(FAILED(result) || !onOwner()) return system?result:DIERR_NOTINITIALIZED;
        if(!bindingReady || !formatReady) {
            if(system) selectNative();
            return system?result:DIERR_NOTINITIALIZED;
        }
        if(acquired) return system?result:DI_NOEFFECT;
        if(GetFocus()!=window || GetForegroundWindow()!=window) return system?result:DIERR_OTHERAPPHASPRIO;
        acquired=true;
        lost=false;
        clear();
        inputEpoch=ffx::nativeResourceLoading()?0:ffx::generation();
        source=system && !localRawKeyboardAbsent()?Source::Native:Source::Undecided;
        if(!system) selectWindow();
        return result;
    }
    HRESULT WINAPI Unacquire() override {
        const auto result=system?system->Unacquire():acquired?DI_OK:DI_NOEFFECT;
        if(SUCCEEDED(result) && onOwner()) {
            acquired=lost=false;
            clear();
        }
        return result;
    }
    HRESULT WINAPI Poll() override {
        if(system && (!onOwner() || source!=Source::Window)) return system->Poll();
        return windowStatus();
    }
    HRESULT WINAPI GetDeviceState(DWORD size,void* out) override {
        if(system && (!onOwner() || source!=Source::Window)) {
            const auto result=system->GetDeviceState(size,out);
            if(!onOwner() || !canObserve() || !syncInputEpoch() || size!=held.size() || !out || result!=DI_OK) return result;
            const auto* keys=static_cast<const BYTE*>(out);
            if(std::any_of(keys,keys+size,[](BYTE key){return (key&0x80)!=0;})) {
                selectNative();
                return result;
            }
            if(!std::any_of(pressed.begin(),pressed.end(),[](BYTE key){return key!=0;})) return result;
            selectWindow();
        }
        if(!onOwner() || !out || size!=held.size()) return DIERR_INVALIDPARAM;
        if(!acquired) return windowStatus();
        syncInputEpoch();
        auto* keys=static_cast<BYTE*>(out);
        for(unsigned i=0;i<held.size();++i) keys[i]=held[i]|pressed[i];
        pressed.fill(0);
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceData(DWORD stride,LPDIDEVICEOBJECTDATA out,DWORD* count,DWORD flags) override {
        if(system && (!onOwner() || source!=Source::Window)) {
            const DWORD requested=count?*count:0;
            const auto result=system->GetDeviceData(stride,out,count,flags);
            if(!onOwner() || !canObserve() || !syncInputEpoch() || !count || !requested || FAILED(result)) return result;
            if(*count) {
                selectNative();
                return result;
            }
            if(!pending || result!=DI_OK) return result;
            *count=requested;
            selectWindow();
        }
        if(!onOwner() || !count || (stride!=sizeof(*out) && stride!=sizeof(DIDEVICEOBJECTDATA_DX3)) ||
            (flags&~DIGDD_PEEK)) return DIERR_INVALIDPARAM;
        if(!acquired) return windowStatus();
        if(!capacity) return DIERR_NOTBUFFERED;
        syncInputEpoch();
        const auto amount=std::min(*count,pending);
        const bool consume=(flags&DIGDD_PEEK)==0;
        for(DWORD i=0;i<amount;++i) {
            const auto& event=events[(first+i)%capacity];
            if(out) std::memcpy(reinterpret_cast<BYTE*>(out)+stride*i,&event,stride);
            if(consume && event.dwData && event.dwSequence==pressSequence[event.dwOfs]) pressed[event.dwOfs]=0;
        }
        *count=amount;
        const auto result=overflow?DI_BUFFEROVERFLOW:DI_OK;
        if(consume) {
            first=(first+amount)%capacity;
            pending-=amount;
            overflow=false;
        }
        return result;
    }
private:
    static bool validBufferProperty(LPCDIPROPHEADER value) {
        return value && value->dwSize==sizeof(DIPROPDWORD) && value->dwHeaderSize==sizeof(DIPROPHEADER) &&
            value->dwHow==DIPH_DEVICE && value->dwObj==0;
    }
};

inline WindowKeyboard keyboardCandidates[4];
inline void relaySuppressedKeyboard(const MSG& message) noexcept {
    for(auto& device:keyboardCandidates) device.suppressedMessage(message);
}
inline HRESULT WindowKeyboard::SetCooperativeLevel(HWND target,DWORD flags) {
    const auto result=system?system->SetCooperativeLevel(target,flags):DI_OK;
    if(FAILED(result) || !onOwner()) return system?result:DIERR_INVALIDPARAM;
    if(acquired) return system?result:DIERR_ACQUIRED;
    DWORD pid=0;
    const bool ownsWindow=target && GetWindowThreadProcessId(target,&pid)==owner && pid==GetCurrentProcessId();
    if(!ownsWindow || flags!=(DISCL_FOREGROUND|DISCL_NONEXCLUSIVE)) {
        removeWindow();
        return system?result:DIERR_UNSUPPORTED;
    }
    if(target==window) {bindingReady=true;return result;}
    if(!removeWindow() || !SetWindowSubclass(target,windowProc,reinterpret_cast<UINT_PTR>(this),reinterpret_cast<DWORD_PTR>(this)))
        return system?result:DIERR_UNSUPPORTED;
    window=target;
    bindingReady=true;
    suppressedKeyboardSink.store(relaySuppressedKeyboard,std::memory_order_release);
    return result;
}
}
