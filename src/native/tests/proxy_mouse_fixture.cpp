#ifndef NOMINMAX
#define NOMINMAX
#endif
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <cstdio>
#include <cstring>
namespace {
bool attached=true,inventoryError=false;
HWND game=reinterpret_cast<HWND>(1),foreground=game;
bool sameThread=true;
SHORT asyncKeys[256]{};
DWORD windowThread(HWND,DWORD* pid) {
    *pid=GetCurrentProcessId();
    return sameThread?GetCurrentThreadId():GetCurrentThreadId()+1;
}
UINT inventory(RAWINPUTDEVICELIST* entries,UINT* count,UINT size) {
    if(inventoryError || !entries || !*count || size!=sizeof(*entries)) return UINT(-1);
    entries[0].dwType=attached?RIM_TYPEKEYBOARD:RIM_TYPEHID;
    return 1;
}
}
#define GetRawInputDeviceList inventory
#define GetForegroundWindow() foreground
#define GetWindowThreadProcessId windowThread
#define GetAsyncKeyState(vk) asyncKeys[vk]
#include "../../proxy/dinput8_proxy.cpp"
#undef GetAsyncKeyState
#undef GetWindowThreadProcessId
#undef GetForegroundWindow
#undef GetRawInputDeviceList

namespace {
void check(bool ok,const char* reason) {
    if(!ok) { std::fprintf(stderr,"FAIL: %s\n",reason);std::exit(1); }
}

unsigned logs=0;
void capture(const ffx::LogCapture&) noexcept { ++logs; }

// Exercise the exported proxy with controlled device inventory and focus.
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
    IDirectInputDevice8A* keyboard=nullptr;
    HRESULT keyboardResult=E_FAIL;
};
BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* context) {
    auto& seen=*static_cast<Enumeration*>(context);
    if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_KEYBOARD) {
        ++seen.keyboards;
        if(!attached || inventoryError) {
            check(item->guidInstance==GUID_SysKeyboard,"system keyboard instance");
            seen.keyboardResult=seen.input->CreateDevice(item->guidInstance,&seen.keyboard,nullptr);
        }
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

void checkKeyboardState(IDirectInputDevice8A* device) {
    DIDEVICEINSTANCEA info{};info.dwSize=sizeof(info);
    DIDEVCAPS caps{};caps.dwSize=sizeof(caps);
    check(device->GetDeviceInfo(&info)==DI_OK && info.guidInstance==GUID_SysKeyboard &&
        device->GetCapabilities(&caps)==DI_OK && GET_DIDEVICE_TYPE(caps.dwDevType)==DI8DEVTYPE_KEYBOARD &&
        caps.dwButtons==256,"keyboard identity and capabilities");
    DIDATAFORMAT format{};format.dwSize=sizeof(format);format.dwDataSize=256;
    DIPROPDWORD property{};property.diph.dwSize=sizeof(property);property.diph.dwHeaderSize=sizeof(property.diph);
    property.dwData=4;
    check(device->SetDataFormat(&format)==DI_OK && device->SetCooperativeLevel(game,6)==DI_OK &&
        device->SetProperty(DIPROP_BUFFERSIZE,&property.diph)==DI_OK && device->Acquire()==DI_OK,"keyboard setup");
    BYTE state[257]{};state[256]=0xa5;
    check(device->GetDeviceState(255,state)==DIERR_INVALIDPARAM && device->GetDeviceState(256,nullptr)==DIERR_INVALIDPARAM,
        "reject invalid state reads");
    BYTE keys[256]{};
    keys[VK_RETURN]=0x80;keys[VK_UP]=1;
    check(SetKeyboardState(keys)!=FALSE,"set private thread keyboard state");
    check(device->GetDeviceState(256,state)==DI_OK && state[DIK_RETURN]==0x80 && !state[DIK_UP] &&
        state[256]==0xa5,"report held keys only and respect buffer size");
    DIDEVICEOBJECTDATA data[4]{};
    DWORD count=4;
    check(device->GetDeviceData(sizeof(*data),data,&count,DIGDD_PEEK)==DI_OK && count==1 &&
        data[0].dwOfs==DIK_RETURN && data[0].dwData==0x80,"peek press from state poll");
    const DWORD first=data[0].dwSequence;
    keys[VK_RETURN]=0;
    check(SetKeyboardState(keys)!=FALSE,"release Enter on fixture thread");
    count=4;
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && count==2 &&
        data[0].dwSequence==first && data[1].dwSequence>first && data[1].dwOfs==DIK_RETURN && !data[1].dwData,
        "peek keeps press until read and release follows it");
    keys[VK_BACK]=keys[MapVirtualKeyW(DIK_B,MAPVK_VSC_TO_VK_EX)]=keys[VK_UP]=keys[VK_DOWN]=0x80;
    check(SetKeyboardState(keys)!=FALSE,"set title keys on fixture thread");
    check(device->GetDeviceState(256,state)==DI_OK && !state[DIK_RETURN] && state[DIK_BACK] && state[DIK_B] &&
        state[DIK_UP] && state[DIK_DOWN] && !state[DIK_NUMPAD8] && !state[DIK_NUMPAD2],"title keys use extended arrows");
    count=1;
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && count==1,"limited buffered read");
    count=INFINITE;
    check(device->GetDeviceData(sizeof(*data),nullptr,&count,DIGDD_PEEK)==DI_OK && count==3,
        "held keys do not repeat and unread records remain");
    std::memset(keys,0,sizeof(keys));
    check(SetKeyboardState(keys) && device->Poll()==DI_OK,"poll releases");
    count=4;
    check(device->GetDeviceData(sizeof(*data),data,&count,DIGDD_PEEK)==DI_BUFFEROVERFLOW && count==4 &&
        data[0].dwData==0 && data[3].dwData==0,"bounded buffer retains latest releases on overflow");
    foreground=nullptr;
    keys[MapVirtualKeyW(DIK_B,MAPVK_VSC_TO_VK_EX)]=0x80;
    check(SetKeyboardState(keys)!=FALSE,"background press on fixture thread");
    count=4;
    check(device->GetDeviceState(256,state)==DI_OK && !state[DIK_B] &&
        device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && !count,"focus loss clears state and queue");
    foreground=game;attached=true;
    sameThread=false;
    asyncKeys[VK_RCONTROL]=asyncKeys[VK_LEFT]=SHRT_MIN;
    check(device->GetDeviceState(256,state)==DI_OK && state[DIK_RCONTROL] && state[DIK_LEFT] &&
        !state[DIK_LCONTROL] && !state[DIK_B],"cross-thread poll uses later async keys instead of stale messages");
    check(device->Unacquire()==DI_OK && device->GetDeviceState(256,state)==DIERR_NOTACQUIRED &&
        !device->Release(),"unacquire and release keyboard");
}
void checkKeyboard(IDirectInput8A* input) {
    IDirectInputDevice8A* device=nullptr;
    check(input->CreateDevice(GUID_SysKeyboard,&device,nullptr)==DI_OK &&
        device==&native.systemKeyboard && !device->Release(),"attached keyboard passes through unchanged");
    native.keyboard=false;
    check(!enumerate(input,DI8DEVCLASS_KEYBOARD).keyboards,"leave native enumeration alone when hardware is attached");
    native.keyboard=true;
    attached=false;
    inventoryError=true;
    check(input->CreateDevice(GUID_SysKeyboard,&device,nullptr)==DI_OK &&
        device==&native.systemKeyboard && !device->Release(),"unknown hardware preserves successful native creation");
    inventoryError=false;
    // Windows can still enumerate and create SysKeyboard without a raw keyboard.
    const auto phantom=enumerate(input,DI8DEVCLASS_ALL);
    check(phantom.keyboards==1 && phantom.keyboardResult==DI_OK && phantom.keyboard &&
        phantom.keyboard!=&native.systemKeyboard,"replace the empty system keyboard without duplicating it");
    check(!phantom.keyboard->Release(),"release replacement");
    native.keyboard=false;
    native.keyboardResult=DIERR_DEVICENOTREG;
    native.mouse=false;native.creation=REGDB_E_CLASSNOTREG;
    const auto missing=enumerate(input,DI8DEVCLASS_ALL);
    check(missing.keyboards==1 && missing.mice==1 && missing.device && missing.device!=native.realDevice() &&
        missing.keyboardResult==DI_OK && missing.keyboard,"missing keyboard and mouse are both supplied");
    check(!missing.device->Release() && !missing.keyboard->Release(),"release both fallbacks");
    check(!enumerate(input,DI8DEVCLASS_GAMECTRL).keyboards &&
        !enumerate(input,DI8DEVCLASS_KEYBOARD,false,DIEDFL_FORCEFEEDBACK).keyboards,"respect unrelated filters");
    native.enumeration=E_FAIL;
    check(!enumerate(input,DI8DEVCLASS_ALL).keyboards,"no synthetic keyboard on enumeration error");
    native.enumeration=DI_OK;
    const auto stopped=enumerate(input,DI8DEVCLASS_ALL,true);
    check(stopped.keyboards==1 && !stopped.mice && stopped.keyboard && !stopped.keyboard->Release(),"stop after synthetic keyboard");
    const auto fallback=enumerate(input,DI8DEVTYPE_KEYBOARD);
    check(fallback.keyboards==1 && !fallback.mice && fallback.keyboard && logs==2,"one fallback report and keyboard only");
    checkKeyboardState(fallback.keyboard);
    native.keyboard=true;native.keyboardResult=DI_OK;
    check(input->CreateDevice(GUID_SysKeyboard,&device,nullptr)==DI_OK &&
        device==&native.systemKeyboard && !device->Release(),"reconnected keyboard wins on next creation, no reference leak");
    std::puts("PASS: DirectInput keyboard fallback, foreground key state, buffered edges and native passthrough");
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
    native.mouse=true;native.creation=DI_OK;
    const auto real=enumerate(input,DI8DEVCLASS_ALL);
    check(real.keyboards==1 && real.mice==1 && real.result==DI_OK && real.device==native.realDevice(),"real mouse passes through");
    native.creation=DIERR_INPUTLOST;
    check(enumerate(input,DI8DEVCLASS_ALL).result==DIERR_INPUTLOST,"keep errors for an enumerated real mouse");
    native.mouse=false;native.creation=REGDB_E_CLASSNOTREG;
    check(!enumerate(input,DI8DEVCLASS_ALL,true).mice,"honor callback stop");
    check(!enumerate(input,DI8DEVCLASS_KEYBOARD).mice && !enumerate(input,DI8DEVCLASS_GAMECTRL).mice,"unrelated classes");
    check(!enumerate(input,DI8DEVCLASS_ALL,false,DIEDFL_FORCEFEEDBACK).mice,"do not add a force feedback device");
    native.enumeration=E_FAIL;
    check(!enumerate(input,DI8DEVCLASS_ALL).mice,"no synthesis on failed enumeration");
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
    checkKeyboard(input);
    check(input->Release()==0 && !native.refs,"release factory ownership");
    std::puts("PASS: DirectInput mouse fallback, real device forwarding, callback control and inert state");
}
