#ifndef NOMINMAX
#define NOMINMAX
#endif
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <cstdio>
#include <cstring>
#include "../../proxy/dinput8_proxy.cpp"

namespace {
void check(bool ok,const char* reason) {
    if(!ok) { std::fprintf(stderr,"FAIL: %s\n",reason);std::exit(1); }
}

unsigned logs=0;
void capture(const ffx::LogCapture&) noexcept { ++logs; }

// Exercise the exported proxy with controlled device inventory.
// Call CreateDevice synchronously from the callback, just as FFX does.
struct SystemInput final : IDirectInput8A {
    bool mouse=false,keyboard=true;
    HRESULT keyboardResult=DI_OK;
    ffx::proxy::InertMouse systemKeyboard; // Real COM lifetime, distinct identity.
    HRESULT enumeration=DI_OK;
    HRESULT creation=REGDB_E_CLASSNOTREG;
    ULONG refs=0;
    DWORD requested=0,flags=0;
    IDirectInputDevice8A* realDevice() { return reinterpret_cast<IDirectInputDevice8A*>(this); }
    HRESULT WINAPI EnumDevices(DWORD type,LPDIENUMDEVICESCALLBACKA callback,void* context,DWORD options) override {
        requested=type;flags=options;
        if(FAILED(enumeration)) return enumeration;
        DIDEVICEINSTANCEA item{};
        item.dwSize=sizeof(item);
        if(keyboard && (type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_KEYBOARD || type==DI8DEVTYPE_KEYBOARD)) {
            item.guidInstance=GUID_SysKeyboard;
            item.dwDevType=DI8DEVTYPE_KEYBOARD;
            if(callback(&item,context)==DIENUM_STOP) return DI_OK;
        }
        if(mouse && (type==DI8DEVCLASS_ALL || type==DI8DEVCLASS_POINTER || type==DI8DEVTYPE_MOUSE)) {
            item.guidInstance=GUID_SysMouse;
            item.dwDevType=DI8DEVTYPE_MOUSE | (DI8DEVTYPEMOUSE_TOUCHPAD<<8) | DIDEVTYPE_HID;
            callback(&item,context);
        }
        return enumeration;
    }
    HRESULT WINAPI CreateDevice(REFGUID guid,IDirectInputDevice8A** out,IUnknown*) override {
        if(guid==GUID_SysKeyboard) {
            *out=SUCCEEDED(keyboardResult)?&systemKeyboard:nullptr;
            if(*out) (*out)->AddRef();
            return keyboardResult;
        }
        if(guid!=GUID_SysMouse) return DIERR_DEVICENOTREG;
        *out=SUCCEEDED(creation)?realDevice():nullptr;
        return creation;
    }
    ULONG WINAPI AddRef() override {return ++refs;}
    ULONG WINAPI Release() override {return --refs;}
    HRESULT WINAPI QueryInterface(REFIID,void**) override {return E_NOINTERFACE;}
    HRESULT WINAPI GetDeviceStatus(REFGUID) override {return DI_NOTATTACHED;}
    HRESULT WINAPI RunControlPanel(HWND,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI Initialize(HINSTANCE,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI FindDevice(REFGUID,LPCSTR,LPGUID) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI EnumDevicesBySemantics(LPCSTR,LPDIACTIONFORMATA,LPDIENUMDEVICESBYSEMANTICSCBA,void*,DWORD) override {return DIERR_UNSUPPORTED;}
    HRESULT WINAPI ConfigureDevices(LPDICONFIGUREDEVICESCALLBACK,LPDICONFIGUREDEVICESPARAMSA,DWORD,void*) override {return DIERR_UNSUPPORTED;}
} native;

HRESULT WINAPI create(HINSTANCE,DWORD,REFIID,void** out,IUnknown*) {
    native.AddRef();
    *out=static_cast<IDirectInput8A*>(&native);
    return DI_OK;
}
BOOL CALLBACK initializeFixture(PINIT_ONCE,PVOID,PVOID*) {
    realCreate=create;
    ffxInstance=GetModuleHandleW(nullptr);
    return TRUE;
}

struct Enumeration {
    IDirectInput8A* input;
    bool stop=false;
    unsigned keyboards=0,mice=0;
    IDirectInputDevice8A* device=nullptr;
    HRESULT result=E_FAIL;
};
BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* context) {
    auto& seen=*static_cast<Enumeration*>(context);
    if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_KEYBOARD) {
        ++seen.keyboards;
        return seen.stop?DIENUM_STOP:DIENUM_CONTINUE;
    }
    check(item->dwSize==sizeof(*item) && GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_MOUSE &&
        item->guidInstance==GUID_SysMouse,"mouse callback has the expected type and instance");
    if(native.mouse) check(GET_DIDEVICE_SUBTYPE(item->dwDevType)==DI8DEVTYPEMOUSE_TOUCHPAD,"preserve real mouse subtype");
    ++seen.mice;
    seen.result=seen.input->CreateDevice(item->guidInstance,&seen.device,nullptr);
    return DIENUM_CONTINUE;
}
Enumeration enumerate(IDirectInput8A* input,DWORD type,bool stop=false,DWORD flags=DIEDFL_ATTACHEDONLY) {
    Enumeration seen{input,stop};
    check(input->EnumDevices(type,visit,&seen,flags)==native.enumeration && native.requested==type && native.flags==flags,
        "preserve native enumeration arguments and status");
    return seen;
}

void checkInertDevice(IDirectInputDevice8A* device) {
    DIDATAFORMAT format{};
    format.dwSize=sizeof(format);format.dwDataSize=sizeof(DIMOUSESTATE2);
    DIPROPDWORD property{};
    property.diph.dwSize=sizeof(property);property.diph.dwHeaderSize=sizeof(property.diph);
    check(device->SetDataFormat(&format)==DI_OK && device->SetCooperativeLevel(nullptr,6)==DI_OK &&
        device->SetProperty(DIPROP_BUFFERSIZE,&property.diph)==DI_OK && device->Acquire()==DI_OK,"mouse setup and acquire");
    for(unsigned i=0;i<3;++i) {
        unsigned char state[sizeof(DIMOUSESTATE2)+1];
        std::memset(state,0xa5,sizeof(state));
        check(device->Poll()==DI_OK && device->GetDeviceState(sizeof(state)-1,state)==DI_OK,"poll and state");
        for(unsigned j=0;j<sizeof(state)-1;++j) check(state[j]==0,"no axis motion or held buttons");
        check(state[sizeof(state)-1]==0xa5,"respect state buffer size");
        DIDEVICEOBJECTDATA data{};
        DWORD count=1;
        check(device->GetDeviceData(sizeof(data),&data,&count,i?DIGDD_PEEK:0)==DI_OK && !count,"no buffered input");
    }
    void* identity=nullptr;
    check(device->QueryInterface(IID_IDirectInputDevice8A,&identity)==S_OK && identity==device,"mouse COM identity");
    static_cast<IDirectInputDevice8A*>(identity)->Release();
    check(device->Unacquire()==DI_OK && device->Release()==0,"mouse release");
}

}

namespace ffx {
bool startSpeech(HMODULE,const wchar_t*) {logCaptureHandler.store(capture);return true;}
void cancelSpeechStartup() {}
unsigned startReader() {return 0;}
void startModToggle() {}
}

int main() {
    check(ffx::proxy::inputFallbackHost(L"D:\\Steam\\FFX.exe") && ffx::proxy::inputFallbackHost(L"D:\\Steam\\ffx-2.EXE") &&
        ffx::proxy::inputFallbackHost(L"FFX-2.exe") && !ffx::proxy::inputFallbackHost(L"D:\\Steam\\FFX&X-2_LAUNCHER.exe") &&
        !ffx::proxy::inputFallbackHost(L"D:\\FFX.exe\\other.exe"),"input fallback covers FFX and FFX-2 only");
    check(InitOnceExecuteOnce(&initialized,initializeFixture,nullptr,nullptr)!=FALSE,"fixture initialization");
    const auto factory=[](HINSTANCE instance) {
        IDirectInput8A* input=nullptr;
        check(proxy_DirectInput8Create(instance,DIRECTINPUT_VERSION,IID_IDirectInput8A,
            reinterpret_cast<void**>(&input),nullptr)==DI_OK && input,"ANSI DirectInput factory");
        return input;
    };
    auto* foreign=factory(GetModuleHandleW(L"kernel32.dll"));
    check(foreign==&native,"leave other modules alone");
    foreign->Release();
    auto* input=factory(GetModuleHandleW(nullptr));
    const auto checkMissingOutsideCallback=[&] {
        IDirectInputDevice8A* device=nullptr;
        check(input->CreateDevice(GUID_SysMouse,&device,nullptr)==REGDB_E_CLASSNOTREG && !device,
            "mouse creation without synthetic callback preserves the system error");
    };
    checkMissingOutsideCallback();
    native.mouse=true;native.creation=DI_OK;
    const auto real=enumerate(input,DI8DEVCLASS_ALL);
    check(real.keyboards==1 && real.mice==1 && real.result==DI_OK && real.device==native.realDevice(),"real mouse passes through");
    native.creation=DIERR_INPUTLOST;
    check(enumerate(input,DI8DEVCLASS_ALL).result==DIERR_INPUTLOST,"keep errors for an enumerated real mouse");
    native.mouse=false;native.creation=REGDB_E_CLASSNOTREG;
    check(!enumerate(input,DI8DEVCLASS_ALL,true).mice,"honor callback stop");
    checkMissingOutsideCallback();
    check(!enumerate(input,DI8DEVCLASS_KEYBOARD).mice && !enumerate(input,DI8DEVCLASS_GAMECTRL).mice,"unrelated classes");
    check(!enumerate(input,DI8DEVCLASS_ALL,false,DIEDFL_FORCEFEEDBACK).mice,"do not add a force feedback device");
    native.enumeration=E_FAIL;
    check(!enumerate(input,DI8DEVCLASS_ALL).mice,"no synthesis on failed enumeration");
    checkMissingOutsideCallback();
    native.enumeration=DI_OK;
    auto* second=factory(GetModuleHandleW(nullptr));
    native.creation=DI_OK;
    const auto recovered=enumerate(second,DI8DEVCLASS_ALL);
    check(recovered.mice==1 && recovered.device==native.realDevice(),"second factory still tries a recovered system mouse first");
    second->Release();
    native.creation=REGDB_E_CLASSNOTREG;
    const auto missing=enumerate(input,DI8DEVCLASS_ALL);
    check(missing.keyboards==1 && missing.mice==1 && missing.result==DI_OK && missing.device,"keyboard-only startup gets exactly one mouse");
    checkInertDevice(missing.device);
    checkMissingOutsideCallback();
    native.creation=DIERR_INPUTLOST;
    const auto unrelatedFailure=enumerate(input,DI8DEVCLASS_ALL);
    check(unrelatedFailure.mice==1 && unrelatedFailure.result==DIERR_INPUTLOST && !unrelatedFailure.device,
        "synthetic enumeration cannot mask an unrelated creation failure");
    native.creation=REGDB_E_CLASSNOTREG;
    bootstrap(nullptr);
    check(logs==1,"report early mouse fallback once when the logger starts");
    const auto empty=enumerate(input,DI8DEVCLASS_POINTER);
    check(empty.mice==1 && empty.device && logs==1,"empty pointer enumeration gets one mouse without repeated logs");
    checkInertDevice(empty.device);
    IDirectInputDevice8A* other=nullptr;
    native.keyboardResult=DIERR_DEVICENOTREG;
    check(input->CreateDevice(GUID_SysKeyboard,&other,nullptr)==DIERR_DEVICENOTREG,"preserve keyboard failure");
    native.keyboardResult=DI_OK;
    native.mouse=true;native.creation=DI_OK;
    check(enumerate(input,DI8DEVCLASS_ALL).device==native.realDevice(),"real mouse after reconnect takes precedence");
    check(input->Release()==0 && !native.refs,"release factory ownership");
    std::puts("PASS: DirectInput mouse fallback, real device forwarding, callback control and inert state");
}
