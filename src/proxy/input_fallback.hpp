#pragma once
#include "../native/log_capture.hpp"
#include "window_keyboard.hpp"

namespace ffx::proxy {
// FFX may finish input setup before the bootstrap worker starts the logger.
// Publish only the fact of use. No COM pointer crosses to the worker.
inline std::atomic<bool> mouseUsed{false};
inline std::atomic_flag mouseLogged=ATOMIC_FLAG_INIT;
inline void reportInputFallback() {
    if(mouseUsed.load() && logCaptureHandler.load() && !mouseLogged.test_and_set())
        recordLog("DirectInput: no system mouse available, using an inert mouse for FFX.");
    reportWindowKeyboard();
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

class InputFactory final : public IDirectInput8A {
    std::atomic<IDirectInput8A*> source{nullptr};
    std::atomic<ULONG> refs{0};
    enum class Candidate {None,MissingMouse,NativeKeyboard,MissingKeyboard};
    struct Callback {InputFactory* factory;Candidate device;};
    static inline thread_local Callback current{nullptr,Candidate::None};
    struct CallbackScope {
        Callback previous=current;
        explicit CallbackScope(Callback callback) {current=callback;}
        ~CallbackScope() {current=previous;}
    };
    struct Enumeration {
        InputFactory* factory;
        LPDIENUMDEVICESCALLBACKA callback;
        void* context;
        bool keyboardEligible;
        bool mouse=false,keyboard=false,stopped=false;
    };
    static BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* data) {
        auto& scan=*static_cast<Enumeration*>(data);
        const auto type=GET_DIDEVICE_TYPE(item->dwDevType);
        if(type==DI8DEVTYPE_MOUSE) scan.mouse=true;
        if(type==DI8DEVTYPE_KEYBOARD) scan.keyboard=true;
        const bool local=scan.keyboardEligible && type==DI8DEVTYPE_KEYBOARD && item->guidInstance==GUID_SysKeyboard;
        CallbackScope scope({scan.factory,local?Candidate::NativeKeyboard:Candidate::None});
        const BOOL result=scan.callback(item,scan.context);
        scan.stopped=result==DIENUM_STOP;
        return result;
    }
public:
    bool bind(IDirectInput8A* input) {
        IDirectInput8A* empty=nullptr;
        if(!source.compare_exchange_strong(empty,input)) return false;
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
        CallbackScope scope({nullptr,Candidate::None});
        const bool mouse=type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_POINTER || type==DI8DEVTYPE_MOUSE;
        const bool keyboard=type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_KEYBOARD || type==DI8DEVTYPE_KEYBOARD;
        if(!callback || (!mouse && !keyboard) || (flags!=DIEDFL_ATTACHEDONLY && flags!=DIEDFL_ALLDEVICES))
            return source.load()->EnumDevices(type,callback,context,flags);
        Enumeration scan{this,callback,context,keyboard && localRawKeyboardAbsent()};
        const HRESULT result=source.load()->EnumDevices(type,visit,&scan,flags);
        if(FAILED(result) || scan.stopped) return result;
        if(scan.keyboardEligible && !scan.keyboard) {
            const auto item=keyboardInstance();
            CallbackScope synthetic({this,Candidate::MissingKeyboard});
            if(callback(&item,context)==DIENUM_STOP) return result;
        }
        if(mouse && !scan.mouse) {
            const auto item=mouseInstance();
            CallbackScope synthetic({this,Candidate::MissingMouse});
            callback(&item,context);
        }
        return result;
    }
    HRESULT WINAPI CreateDevice(REFGUID guid,IDirectInputDevice8A** out,IUnknown* outer) override {
        const HRESULT result=source.load()->CreateDevice(guid,out,outer);
        if(!out || outer || current.factory!=this) return result;
        const bool missing=result==DIERR_DEVICENOTREG || result==DIERR_NOTFOUND || result==REGDB_E_CLASSNOTREG;
        if(missing && guid==GUID_SysMouse && current.device==Candidate::MissingMouse) {
            inertMouse.AddRef();
            *out=&inertMouse;
            mouseUsed=true;
            reportInputFallback();
            return DI_OK;
        }
        if(guid!=GUID_SysKeyboard || (current.device!=Candidate::NativeKeyboard && current.device!=Candidate::MissingKeyboard))
            return result;
        IDirectInputDevice8A* native=nullptr;
        if(SUCCEEDED(result)) {
            native=*out;
            if(!native) return result;
        } else if(!missing) return result;
        for(auto& device:keyboardCandidates) {
            if(!device.claim(native)) continue;
            *out=&device;
            return native?result:DI_OK;
        }
        return result;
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
