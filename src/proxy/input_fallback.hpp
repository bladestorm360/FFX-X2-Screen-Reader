#pragma once
#include "../native/log_capture.hpp"
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace ffx::proxy {
// FFX may finish input setup before the bootstrap worker starts the logger.
// Publish only the fact of use. No COM pointer crosses to the worker.
inline std::atomic<bool> mouseUsed{false};
inline std::atomic_flag mouseLogged=ATOMIC_FLAG_INIT;
inline std::atomic<bool> keyboardUsed{false};
inline std::atomic_flag keyboardLogged=ATOMIC_FLAG_INIT;
inline void reportInputFallback() {
    if(mouseUsed.load() && logCaptureHandler.load() && !mouseLogged.test_and_set())
        recordLog("DirectInput: no system mouse available, using an inert mouse for FFX.");
    if(keyboardUsed.load() && logCaptureHandler.load() && !keyboardLogged.test_and_set())
        recordLog("DirectInput: no raw keyboard attached, using Win32 keyboard state for FFX.");
}

constexpr DWORD mouseType=DI8DEVTYPE_MOUSE | (DI8DEVTYPEMOUSE_TRADITIONAL<<8);
inline DIDEVICEINSTANCEA mouseInstance() {
    DIDEVICEINSTANCEA item{};
    item.dwSize=sizeof(item);
    item.guidInstance=item.guidProduct=GUID_SysMouse;
    item.dwDevType=mouseType;
    strcpy_s(item.tszInstanceName,"Mouse");
    strcpy_s(item.tszProductName,"FFX inert mouse");
    return item;
}

class FallbackDevice : public IDirectInputDevice8A {
protected:
    std::atomic<ULONG> refs{0};
public:
    HRESULT WINAPI QueryInterface(REFIID iid,void** out) override {
        if(!out) return E_POINTER;
        *out=nullptr;
        if(iid!=__uuidof(IUnknown) && iid!=IID_IDirectInputDevice8A) return E_NOINTERFACE;
        *out=this;
        AddRef();
        return S_OK;
    }
    ULONG WINAPI AddRef() override {return ++refs;}
    ULONG WINAPI Release() override {return --refs;}
    HRESULT WINAPI EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA,void*,DWORD) override {return DI_OK;}
    HRESULT WINAPI GetProperty(REFGUID,LPDIPROPHEADER) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI SetEventNotification(HANDLE) override {return DI_OK;}
    HRESULT WINAPI GetObjectInfo(LPDIDEVICEOBJECTINSTANCEA,DWORD,DWORD) override {return DIERR_OBJECTNOTFOUND;}
    HRESULT WINAPI RunControlPanel(HWND,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI Initialize(HINSTANCE,DWORD,REFGUID) override {return DIERR_ALREADYINITIALIZED;}
    HRESULT WINAPI CreateEffect(REFGUID,LPCDIEFFECT,LPDIRECTINPUTEFFECT*,IUnknown*) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI EnumEffects(LPDIENUMEFFECTSCALLBACKA,void*,DWORD) override {return DI_OK;}
    HRESULT WINAPI GetEffectInfo(LPDIEFFECTINFOA,REFGUID) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI GetForceFeedbackState(DWORD*) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI SendForceFeedbackCommand(DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK,void*,DWORD) override {return DI_OK;}
    HRESULT WINAPI Escape(LPDIEFFESCAPE) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI SendDeviceData(DWORD,LPCDIDEVICEOBJECTDATA,DWORD*,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI EnumEffectsInFile(LPCSTR,LPDIENUMEFFECTSINFILECALLBACK,void*,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI WriteEffectToFile(LPCSTR,DWORD,LPDIFILEEFFECT,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI BuildActionMap(LPDIACTIONFORMATA,LPCSTR,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI SetActionMap(LPDIACTIONFORMATA,LPCSTR,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI GetImageInfo(LPDIDEVICEIMAGEINFOHEADERA) override {return DIERR_UNSUPPORTED;}
};

// Process-lifetime storage. The device has no mutable input state, window,
// event handle or buffer to retain across Acquire or Release.
class InertMouse final : public FallbackDevice {
public:
    HRESULT WINAPI GetCapabilities(DIDEVCAPS* caps) override {
        if(!caps || caps->dwSize!=sizeof(*caps)) return DIERR_INVALIDPARAM;
        *caps={};
        caps->dwSize=sizeof(*caps);
        caps->dwFlags=DIDC_ATTACHED;
        caps->dwDevType=mouseType;
        caps->dwAxes=3;
        caps->dwButtons=8;
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceInfo(DIDEVICEINSTANCEA* item) override {
        if(!item || item->dwSize!=sizeof(*item)) return DIERR_INVALIDPARAM;
        *item=mouseInstance();
        return DI_OK;
    }
    HRESULT WINAPI SetDataFormat(LPCDIDATAFORMAT) override {return DI_OK;}
    HRESULT WINAPI SetCooperativeLevel(HWND,DWORD) override {return DI_OK;}
    HRESULT WINAPI SetProperty(REFGUID,LPCDIPROPHEADER) override {return DI_OK;}
    HRESULT WINAPI Acquire() override {return DI_OK;}
    HRESULT WINAPI Unacquire() override {return DI_OK;}
    HRESULT WINAPI Poll() override {return DI_OK;}
    HRESULT WINAPI GetDeviceState(DWORD size,void* state) override {
        if(!state || !size || size>sizeof(DIMOUSESTATE2)) return DIERR_INVALIDPARAM;
        std::memset(state,0,size);
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceData(DWORD,LPDIDEVICEOBJECTDATA,DWORD* count,DWORD) override {
        if(!count) return DIERR_INVALIDPARAM;
        *count=0;
        return DI_OK;
    }
};
inline InertMouse inertMouse;

// SysKeyboard can enumerate, create and report attached with no keyboard
// behind it. Inspect a bounded inventory only for a missing enumeration entry
// or a creation request. Preserve Windows' result if the list is unavailable.
inline bool noRawKeyboard() {
    RAWINPUTDEVICELIST devices[64];
    UINT limit=_countof(devices);
    const UINT count=GetRawInputDeviceList(devices,&limit,sizeof(devices[0]));
    if(count>_countof(devices)) return false;
    for(UINT i=0;i<count;++i) if(devices[i].dwType==RIM_TYPEKEYBOARD) return false;
    return true;
}
constexpr DWORD keyboardType=DI8DEVTYPE_KEYBOARD | (DI8DEVTYPEKEYBOARD_PCENH<<8);
inline DIDEVICEINSTANCEA keyboardInstance() {
    DIDEVICEINSTANCEA item{};
    item.dwSize=sizeof(item);
    item.guidInstance=item.guidProduct=GUID_SysKeyboard;
    item.dwDevType=keyboardType;
    strcpy_s(item.tszInstanceName,"Keyboard");
    strcpy_s(item.tszProductName,"FFX Win32 keyboard");
    return item;
}
inline unsigned keyboardScan(unsigned vk) {
    if(vk==VK_PAUSE) return DIK_PAUSE;
    if(vk==VK_SNAPSHOT) return DIK_SYSRQ;
    if(vk==VK_NUMLOCK) return DIK_NUMLOCK;
    const auto scan=MapVirtualKeyW(vk,MAPVK_VK_TO_VSC_EX);
    if(!scan) return 0;
    // Windows can return unprefixed keypad scans for the navigation cluster.
    const bool extended=(scan&0xff00) || (vk>=VK_PRIOR && vk<=VK_DOWN) || vk==VK_INSERT || vk==VK_DELETE;
    return (scan&0x7f) | (extended?0x80:0);
}

// Each live COM object owns its acquisition, state and buffered transitions.
// Only the game's input owner samples it. No polling thread or desktop hook.
class Win32Keyboard final : public FallbackDevice {
    HWND window=nullptr;
    bool acquired=false,overflow=false;
    std::array<BYTE,256> held{};
    DIDEVICEOBJECTDATA events[256]{};
    DWORD capacity=0,first=0,pending=0,sequence=0;
    void clear() {
        held.fill(0);
        first=pending=0;
        overflow=false;
    }
    void sample() {
        const auto active=GetForegroundWindow();
        DWORD pid=0;
        const auto thread=GetWindowThreadProcessId(active,&pid);
        if(!active || pid!=GetCurrentProcessId() || (window && active!=window)) {clear();return;}
        // Use a single ready snapshot on the window's message thread. A
        // different polling thread would see its own unrelated message state.
        BYTE keys[256]{};
        const bool local=thread==GetCurrentThreadId() && GetKeyboardState(keys);
        std::array<BYTE,256> next{};
        for(unsigned vk=VK_BACK;vk<=VK_OEM_102;++vk) {
            if(vk==VK_SHIFT || vk==VK_CONTROL || vk==VK_MENU) continue;
            if(local?(keys[vk]&0x80):(GetAsyncKeyState(vk)&0x8000)) {
                const auto scan=keyboardScan(vk);
                if(scan) next[scan]=0x80;
            }
        }
        if(capacity && next!=held) {
            const DWORD now=GetTickCount();
            for(DWORD scan=0;scan<next.size();++scan) {
                if(next[scan]==held[scan]) continue;
                if(pending==capacity) {
                    first=(first+1)%capacity;
                    --pending;
                    overflow=true;
                }
                events[(first+pending++)%capacity]={scan,next[scan],now,++sequence,0};
            }
        }
        held=next;
    }
public:
    bool claim() {
        ULONG empty=0;
        if(!refs.compare_exchange_strong(empty,1)) return false;
        window=nullptr;
        acquired=false;
        capacity=_countof(events);
        sequence=0;
        clear();
        return true;
    }
    HRESULT WINAPI GetCapabilities(DIDEVCAPS* caps) override {
        if(!caps || caps->dwSize!=sizeof(*caps)) return DIERR_INVALIDPARAM;
        *caps={};
        caps->dwSize=sizeof(*caps);
        caps->dwFlags=DIDC_ATTACHED;
        caps->dwDevType=keyboardType;
        caps->dwButtons=256;
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceInfo(DIDEVICEINSTANCEA* item) override {
        if(!item || item->dwSize!=sizeof(*item)) return DIERR_INVALIDPARAM;
        *item=keyboardInstance();
        return DI_OK;
    }
    HRESULT WINAPI SetDataFormat(LPCDIDATAFORMAT format) override {
        return format && format->dwDataSize==held.size()?DI_OK:DIERR_INVALIDPARAM;
    }
    HRESULT WINAPI SetCooperativeLevel(HWND target,DWORD) override {window=target;return DI_OK;}
    HRESULT WINAPI SetProperty(REFGUID property,LPCDIPROPHEADER value) override {
        if(&property!=&DIPROP_BUFFERSIZE) return DI_OK;
        if(!value || value->dwSize!=sizeof(DIPROPDWORD)) return DIERR_INVALIDPARAM;
        capacity=std::min<DWORD>(reinterpret_cast<const DIPROPDWORD*>(value)->dwData,_countof(events));
        clear();
        return DI_OK;
    }
    HRESULT WINAPI Acquire() override {acquired=true;return DI_OK;}
    HRESULT WINAPI Unacquire() override {acquired=false;clear();return DI_OK;}
    HRESULT WINAPI Poll() override {
        if(!acquired) return DIERR_NOTACQUIRED;
        sample();
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceState(DWORD size,void* state) override {
        if(!state || size!=held.size()) return DIERR_INVALIDPARAM;
        if(!acquired) return DIERR_NOTACQUIRED;
        sample();
        std::memcpy(state,held.data(),held.size());
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceData(DWORD stride,LPDIDEVICEOBJECTDATA data,DWORD* count,DWORD flags) override {
        if(!count || (stride!=sizeof(*data) && stride!=sizeof(DIDEVICEOBJECTDATA_DX3)) ||
            (flags&~DIGDD_PEEK)) return DIERR_INVALIDPARAM;
        if(!acquired) return DIERR_NOTACQUIRED;
        if(!capacity) return DIERR_NOTBUFFERED;
        sample();
        *count=std::min(*count,pending);
        if(data) for(DWORD i=0;i<*count;++i)
            std::memcpy(reinterpret_cast<BYTE*>(data)+stride*i,&events[(first+i)%capacity],stride);
        const auto result=overflow?DI_BUFFEROVERFLOW:DI_OK;
        if(!(flags&DIGDD_PEEK)) {
            first=(first+*count)%capacity;
            pending-=*count;
            overflow=false;
        }
        return result;
    }
};
inline Win32Keyboard keyboards[4];

class InputFactory final : public IDirectInput8A {
    std::atomic<IDirectInput8A*> source{nullptr};
    std::atomic<ULONG> refs{0};
    std::atomic<bool> realMouse{false};
    struct Enumeration {
        InputFactory& input;
        LPDIENUMDEVICESCALLBACKA callback;
        void* context;
        bool mouse=false,keyboard=false,stopped=false;
    };
    static BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* data) {
        auto& scan=*static_cast<Enumeration*>(data);
        if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_KEYBOARD) scan.keyboard=true;
        if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_MOUSE) {
            scan.mouse=true;
            scan.input.realMouse=true;
        }
        const BOOL result=scan.callback(item,scan.context);
        scan.stopped=result==DIENUM_STOP;
        return result;
    }
public:
    bool bind(IDirectInput8A* input) {
        IDirectInput8A* empty=nullptr;
        if(!source.compare_exchange_strong(empty,input)) return false;
        realMouse=false;
        refs=1;
        return true;
    }
    HRESULT WINAPI QueryInterface(REFIID iid,void** out) override {
        if(!out) return E_POINTER;
        if(iid!=__uuidof(IUnknown) && iid!=IID_IDirectInput8A) return source.load()->QueryInterface(iid,out);
        *out=this;
        AddRef();
        return S_OK;
    }
    ULONG WINAPI AddRef() override {return ++refs;}
    ULONG WINAPI Release() override {
        const ULONG remaining=--refs;
        if(!remaining) source.exchange(nullptr)->Release();
        return remaining;
    }
    HRESULT WINAPI EnumDevices(DWORD type,LPDIENUMDEVICESCALLBACKA callback,void* context,DWORD flags) override {
        // FFX uses ALL + ATTACHEDONLY and dispatches on the low byte of
        // dwDevType. A keyboard-only list is a successful, mouse-less scan.
        const bool mouse=type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_POINTER || type==DI8DEVTYPE_MOUSE;
        const bool keyboard=type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_KEYBOARD || type==DI8DEVTYPE_KEYBOARD;
        if(!callback || (!mouse && !keyboard) ||
            (flags!=DIEDFL_ATTACHEDONLY && flags!=DIEDFL_ALLDEVICES))
            return source.load()->EnumDevices(type,callback,context,flags);
        Enumeration scan{*this,callback,context};
        const HRESULT result=source.load()->EnumDevices(type,visit,&scan,flags);
        if(FAILED(result) || scan.stopped) return result;
        if(keyboard && !scan.keyboard && noRawKeyboard()) {
            const auto item=keyboardInstance();
            if(callback(&item,context)==DIENUM_STOP) return result;
        }
        if(mouse && !scan.mouse) {
            realMouse=false;
            const auto item=mouseInstance();
            callback(&item,context);
        }
        return result;
    }
    HRESULT WINAPI CreateDevice(REFGUID guid,IDirectInputDevice8A** out,IUnknown* outer) override {
        const HRESULT result=source.load()->CreateDevice(guid,out,outer);
        if(!out || outer) return result;
        if(guid==GUID_SysKeyboard && noRawKeyboard()) {
            for(auto& device:keyboards) if(device.claim()) {
                if(SUCCEEDED(result) && *out) (*out)->Release();
                *out=&device;
                keyboardUsed=true;
                reportInputFallback();
                return DI_OK;
            }
        }
        if(SUCCEEDED(result) || guid!=GUID_SysMouse || realMouse.load()) return result;
        inertMouse.AddRef();
        *out=&inertMouse;
        mouseUsed=true;
        reportInputFallback();
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceStatus(REFGUID guid) override {return source.load()->GetDeviceStatus(guid);}
    HRESULT WINAPI RunControlPanel(HWND window,DWORD flags) override {return source.load()->RunControlPanel(window,flags);}
    HRESULT WINAPI Initialize(HINSTANCE instance,DWORD version) override {return source.load()->Initialize(instance,version);}
    HRESULT WINAPI FindDevice(REFGUID cls,LPCSTR name,LPGUID guid) override {return source.load()->FindDevice(cls,name,guid);}
    HRESULT WINAPI EnumDevicesBySemantics(LPCSTR user,LPDIACTIONFORMATA format,LPDIENUMDEVICESBYSEMANTICSCBA callback,
        void* context,DWORD flags) override {
        return source.load()->EnumDevicesBySemantics(user,format,callback,context,flags);
    }
    HRESULT WINAPI ConfigureDevices(LPDICONFIGUREDEVICESCALLBACK callback,LPDICONFIGUREDEVICESPARAMSA params,
        DWORD flags,void* context) override {
        return source.load()->ConfigureDevices(callback,params,flags,context);
    }
};

// FFX and FFX-2 (Last Mission included) set up input the same way. Other
// processes that load this proxy keep system forwarding.
inline bool inputFallbackHost(const wchar_t* path) {
    const wchar_t* name=path;
    for(auto p=path;*p;++p) if(*p==L'\\' || *p==L'/') name=p+1;
    return !_wcsicmp(name,L"FFX.exe") || !_wcsicmp(name,L"FFX-2.exe");
}

// FFX uses one factory, but a second caller can pass the same module handle.
// No heap, shared vtable writes or waits. On exhaustion keep system forwarding.
inline InputFactory factories[4];
inline IDirectInput8A* withInputFallback(IDirectInput8A* input) {
    for(auto& factory:factories) if(factory.bind(input)) return &factory;
    return input;
}
}
