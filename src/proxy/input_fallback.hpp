#pragma once
#include "../native/log_capture.hpp"
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace ffx::proxy {
// FFX may finish input setup before the bootstrap worker starts the logger.
// Publish only the fact of use. No COM pointer crosses to the worker.
inline std::atomic<bool> mouseUsed{false};
inline std::atomic_flag mouseLogged=ATOMIC_FLAG_INIT;
inline void reportInputFallback() {
    if(mouseUsed.load() && logCaptureHandler.load() && !mouseLogged.test_and_set())
        recordLog("DirectInput: no system mouse available, using an inert mouse for FFX.");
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

class InputFactory final : public IDirectInput8A {
    std::atomic<IDirectInput8A*> source{nullptr};
    std::atomic<ULONG> refs{0};
    // The game creates its mouse in the enumeration callback. Authorize
    // only the synthetic callback on this thread and this factory.
    static inline thread_local InputFactory* syntheticMouseOwner=nullptr;
    struct Enumeration {
        LPDIENUMDEVICESCALLBACKA callback;
        void* context;
        bool mouse=false,stopped=false;
    };
    static BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* data) {
        auto& scan=*static_cast<Enumeration*>(data);
        if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_MOUSE) scan.mouse=true;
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
        struct Scope {
            InputFactory* previous=syntheticMouseOwner;
            Scope() {syntheticMouseOwner=nullptr;}
            ~Scope() {syntheticMouseOwner=previous;}
        } scope;
        const bool mouse=type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_POINTER || type==DI8DEVTYPE_MOUSE;
        if(!callback || !mouse || (flags!=DIEDFL_ATTACHEDONLY && flags!=DIEDFL_ALLDEVICES))
            return source.load()->EnumDevices(type,callback,context,flags);
        Enumeration scan{callback,context};
        const HRESULT result=source.load()->EnumDevices(type,visit,&scan,flags);
        if(SUCCEEDED(result) && !scan.stopped && !scan.mouse) {
            const auto item=mouseInstance();
            syntheticMouseOwner=this;
            callback(&item,context);
        }
        return result;
    }
    HRESULT WINAPI CreateDevice(REFGUID guid,IDirectInputDevice8A** out,IUnknown* outer) override {
        const HRESULT result=source.load()->CreateDevice(guid,out,outer);
        const bool missing=result==DIERR_DEVICENOTREG || result==DIERR_NOTFOUND || result==REGDB_E_CLASSNOTREG;
        if(!missing || !out || outer || guid!=GUID_SysMouse || syntheticMouseOwner!=this) return result;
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
