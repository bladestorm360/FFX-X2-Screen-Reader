#ifndef NOMINMAX
#define NOMINMAX
#endif
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>
#include <commctrl.h>
#include <cstdio>
#include <cstring>
namespace {
bool rawKeyboard=true,inventoryKnown=true,remote=false,loading=false;
unsigned inputEpoch=1;
int keyboardType=4;
HWND foreground=nullptr;
UINT WINAPI inputInventory(PRAWINPUTDEVICELIST list,PUINT count,UINT) {
    if(!inventoryKnown || !*count) return UINT(-1);
    if(!rawKeyboard) return 0;
    list[0].dwType=RIM_TYPEKEYBOARD;
    return 1;
}
int WINAPI systemMetrics(int index) {return index==SM_REMOTESESSION && remote;}
HWND WINAPI focusedFixtureWindow() {return foreground;}
int WINAPI fixtureKeyboardType(int) {return keyboardType;}
}
#define GetRawInputDeviceList inputInventory
#define GetSystemMetrics systemMetrics
#define GetFocus focusedFixtureWindow
#define GetForegroundWindow focusedFixtureWindow
#define GetKeyboardType fixtureKeyboardType
#include "../../proxy/dinput8_proxy.cpp"
#undef GetKeyboardType
#undef GetForegroundWindow
#undef GetFocus
#undef GetSystemMetrics
#undef GetRawInputDeviceList

namespace {
void check(bool ok,const char* reason) {
    if(!ok) { std::fprintf(stderr,"FAIL: %s\n",reason);std::exit(1); }
}

unsigned logs=0;
void capture(const ffx::LogCapture&) noexcept { ++logs; }

struct SystemKeyboard final : ffx::proxy::FallbackDevice {
    HRESULT readResult=DI_OK;
    BYTE nativeKey=0;
    HRESULT WINAPI SetDataFormat(LPCDIDATAFORMAT) override {return DI_OK;}
    HRESULT WINAPI SetProperty(REFGUID,LPCDIPROPHEADER) override {return DI_OK;}
    HRESULT WINAPI SetCooperativeLevel(HWND,DWORD) override {return DI_OK;}
    HRESULT WINAPI Acquire() override {return DI_OK;}
    HRESULT WINAPI Unacquire() override {return DI_OK;}
    HRESULT WINAPI Poll() override {return DI_OK;}
    HRESULT WINAPI GetDeviceState(DWORD size,void* out) override {
        if(FAILED(readResult)) return readResult;
        if(size!=256 || !out) return DIERR_INVALIDPARAM;
        std::memset(out,0,size);
        static_cast<BYTE*>(out)[DIK_B]=nativeKey;
        return DI_OK;
    }
    HRESULT WINAPI GetDeviceData(DWORD,LPDIDEVICEOBJECTDATA,DWORD* count,DWORD) override {
        *count=0;return DI_OK;
    }
    HRESULT WINAPI GetCapabilities(LPDIDEVCAPS) override {return DI_OK;}
    HRESULT WINAPI GetDeviceInfo(LPDIDEVICEINSTANCEA) override {return DI_OK;}
};

// Exercise the exported proxy with controlled device inventory.
// Call CreateDevice synchronously from the callback, just as FFX does.
struct SystemInput final : IDirectInput8A {
    bool mouse=false,keyboard=true;
    HRESULT keyboardResult=DI_OK;
    SystemKeyboard systemKeyboard;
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
    bool createKeyboard=false;
    IDirectInputDevice8A* keyboardDevice=nullptr;
    HRESULT keyboardResult=E_FAIL;
};
BOOL CALLBACK visit(const DIDEVICEINSTANCEA* item,void* context) {
    auto& seen=*static_cast<Enumeration*>(context);
    if(GET_DIDEVICE_TYPE(item->dwDevType)==DI8DEVTYPE_KEYBOARD) {
        ++seen.keyboards;
        if(seen.createKeyboard)
            seen.keyboardResult=seen.input->CreateDevice(item->guidInstance,&seen.keyboardDevice,nullptr);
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

Enumeration enumerateKeyboard(IDirectInput8A* input) {
    Enumeration seen{input};
    seen.createKeyboard=true;
    check(input->EnumDevices(DI8DEVCLASS_KEYBOARD,visit,&seen,DIEDFL_ATTACHEDONLY)==DI_OK,"enumerate keyboard");
    return seen;
}
void configureKeyboard(IDirectInputDevice8A* device,HWND window) {
    check(device->SetDataFormat(&c_dfDIKeyboard)==DI_OK,"accept actual SDK keyboard format");
    check(device->SetCooperativeLevel(window,DISCL_FOREGROUND|DISCL_NONEXCLUSIVE)==DI_OK,"bind the real window subclass");
}
constexpr LPARAM enter=0x1c0000,numEnter=enter|0x01000000,upArrow=0x01480000;
void tap(HWND window,WPARAM key,LPARAM scan) {
    SendMessageW(window,WM_KEYDOWN,key,scan);
    SendMessageW(window,WM_KEYUP,key,scan);
}
void checkSyntheticKeyboard(IDirectInputDevice8A* device,HWND window) {
    check(device->SetCooperativeLevel(window,DISCL_FOREGROUND|DISCL_EXCLUSIVE)==DIERR_UNSUPPORTED,
        "a window keyboard cannot claim an exclusive device");
    configureKeyboard(device,window);
    check(device->Acquire()==DI_OK,"acquire registered fixture keyboard");
    BYTE state[256]{};
    DIDEVICEOBJECTDATA data[8]{};
    DWORD count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DIERR_NOTBUFFERED,"buffer starts disabled");
    check(device->Unacquire()==DI_OK,"permit buffer configuration before acquisition");
    DIPROPDWORD setting{{sizeof(setting),sizeof(DIPROPHEADER),0,DIPH_DEVICE},4};
    check(device->SetProperty(DIPROP_BUFFERSIZE,&setting.diph)==DI_OK && device->Acquire()==DI_OK,
        "configure and acquire buffered keyboard");

    tap(window,VK_RETURN,enter);
    check(device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_RETURN],
        "complete tap remains visible for the next PInput state read");
    check(device->GetDeviceState(sizeof state,state)==DI_OK && !state[DIK_RETURN],"released tap produces one state pulse");
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,DIGDD_PEEK)==DI_OK && count==2 &&
        data[0].dwOfs==DIK_RETURN && data[0].dwData==0x80 && data[1].dwOfs==DIK_RETURN &&
        !data[1].dwData && data[1].dwSequence>data[0].dwSequence,"Peek preserves ordered press and release");
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && count==2,"read both buffered edges");

    SendMessageW(window,WM_KEYDOWN,VK_RETURN,numEnter);
    SendMessageW(window,WM_KEYDOWN,VK_RETURN,numEnter|0x40000000);
    SendMessageW(window,WM_KEYUP,VK_RETURN,numEnter);
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && count==2 &&
        data[0].dwOfs==DIK_NUMPADENTER && data[1].dwOfs==DIK_NUMPADENTER,"keypad Enter and repeat identity");
    check(device->GetDeviceState(sizeof state,state)==DI_OK && !state[DIK_NUMPADENTER],"consumed buffer retires pending pulse");

    MSG diverted{};
    diverted.hwnd=window;diverted.message=WM_KEYDOWN;diverted.wParam=VK_UP;diverted.lParam=upArrow;
    ffx::suppressedKeyboardSink.load()(diverted);
    diverted.message=WM_KEYUP;
    ffx::suppressedKeyboardSink.load()(diverted);
    check(device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_UP] && !state[DIK_NUMPAD8],
        "suppressed-message route preserves the physical arrow scan");
    tap(window,VK_UP,0);
    check(device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_UP] && !state[DIK_NUMPAD8],
        "a virtual arrow without scan bits maps to the arrow cluster");
    SendMessageW(window,WM_KILLFOCUS,0,0);
    SendMessageW(window,WM_SETFOCUS,0,0);
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DIERR_INPUTLOST,
        "an unobserved focus round trip invalidates acquisition");
    check(device->Acquire()==DI_OK,"reacquire with a fresh keyboard");
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && !count,
        "reacquire has no old arrow press");

    SendMessageW(window,WM_KEYDOWN,VK_RETURN,enter);
    loading=true;
    tap(window,VK_UP,upArrow);
    loading=false;
    ++inputEpoch;
    count=_countof(data);
    check(device->GetDeviceData(sizeof(*data),data,&count,0)==DI_OK && !count &&
        device->GetDeviceState(sizeof state,state)==DI_OK && !state[DIK_RETURN] && !state[DIK_UP],
        "load boundary retires earlier and in-load events");
    check(!device->Release(),"release synthetic keyboard and its observer");
}
void checkRetainedKeyboard(IDirectInputDevice8A* device,HWND window) {
    configureKeyboard(device,window);
    check(device->Acquire()==DI_OK,"acquire native candidate");
    BYTE state[256]{};
    native.systemKeyboard.readResult=DIERR_INPUTLOST;
    SendMessageW(window,WM_KEYDOWN,VK_UP,upArrow);
    check(device->GetDeviceState(sizeof state,state)==DIERR_INPUTLOST,"preserve native read errors");
    native.systemKeyboard.readResult=DI_OK;
    native.systemKeyboard.nativeKey=0x80;
    check(device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_B] && !state[DIK_UP],
        "native input wins before selecting the fallback");
    native.systemKeyboard.nativeKey=0;
    SendMessageW(window,WM_KEYDOWN,VK_RETURN,enter);
    check(device->GetDeviceState(sizeof state,state)==DI_OK && !state[DIK_RETURN],"one producer for the acquisition");
    check(device->Unacquire()==DI_OK && device->Acquire()==DI_OK,"fresh acquisition of a silent native device");
    tap(window,VK_RETURN,enter);
    check(device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_RETURN],"silent native state switches to window input");
    check(DestroyWindow(window)!=FALSE && device->GetDeviceState(sizeof state,state)==DIERR_INPUTLOST,
        "destroying the cooperative window retires the active source");
    native.systemKeyboard.nativeKey=0x80;
    check(device->Acquire()==DI_OK && device->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_B],
        "native acquisition still forwards after the event window has gone");
    native.systemKeyboard.nativeKey=0;
    check(!device->Release(),"release native source after window teardown");
}
void checkKeyboardFallback(IDirectInput8A* input) {
    const auto instance=GetModuleHandleW(nullptr);
    WNDCLASSW type{};
    type.lpfnWndProc=DefWindowProcW;
    type.hInstance=instance;
    type.lpszClassName=L"FFXKeyboardFixture";
    check(RegisterClassW(&type)!=0,"register a private fixture window");
    const HWND window=CreateWindowExW(0,type.lpszClassName,L"",WS_OVERLAPPED,0,0,64,64,nullptr,nullptr,instance,nullptr);
    check(window!=nullptr,"create a hidden fixture window for subclassing");
    foreground=window;

    auto result=enumerateKeyboard(input);
    check(result.keyboardDevice==&native.systemKeyboard && !result.keyboardDevice->Release(),
        "connected keyboard returns the native device");
    rawKeyboard=false;remote=true;
    result=enumerateKeyboard(input);
    check(result.keyboardDevice==&native.systemKeyboard && !result.keyboardDevice->Release(),
        "Remote Desktop inventory preserves the system keyboard");
    remote=false;inventoryKnown=false;
    result=enumerateKeyboard(input);
    check(result.keyboardDevice==&native.systemKeyboard && !result.keyboardDevice->Release(),
        "failed inventory preserves the system keyboard");
    inventoryKnown=true;
    native.keyboardResult=DIERR_NOTINITIALIZED;
    IDirectInputDevice8A* direct=nullptr;
    check(input->CreateDevice(GUID_SysKeyboard,&direct,nullptr)==DIERR_NOTINITIALIZED && !direct,
        "direct keyboard creation preserves its native error without callback evidence");
    result=enumerateKeyboard(input);
    check(result.keyboardResult==DIERR_NOTINITIALIZED && !result.keyboardDevice,
        "qualified callback preserves an unrelated native error");

    native.keyboard=false;native.keyboardResult=DIERR_DEVICENOTREG;
    result=enumerateKeyboard(input);
    check(result.keyboards==1 && result.keyboardResult==DI_OK && result.keyboardDevice,
        "complete local scan supplies missing keyboard");
    const auto beforeWindowLogs=logs;
    checkSyntheticKeyboard(result.keyboardDevice,window);

    keyboardType=7;
    result=enumerateKeyboard(input);
    check(result.keyboardDevice!=nullptr,"qualify the Japanese keyboard with the same factory path");
    configureKeyboard(result.keyboardDevice,window);
    check(result.keyboardDevice->Acquire()==DI_OK,"acquire Japanese keyboard layout");
    tap(window,VK_OEM_PLUS,0x0d0000);
    BYTE state[256]{};
    check(result.keyboardDevice->GetDeviceState(sizeof state,state)==DI_OK && state[DIK_CIRCUMFLEX] && !state[DIK_EQUALS],
        "Japanese-106 physical scan maps to the DirectInput slot used by the game");
    check(!result.keyboardDevice->Release(),"release Japanese keyboard");
    keyboardType=4;

    native.keyboard=true;native.keyboardResult=DI_OK;
    result=enumerateKeyboard(input);
    check(result.keyboardDevice && result.keyboardDevice!=&native.systemKeyboard,
        "retain a native keyboard candidate on the verified local path");
    checkRetainedKeyboard(result.keyboardDevice,window);
    foreground=nullptr;rawKeyboard=true;
    check(logs==beforeWindowLogs+1,"report window keyboard activation once across acquisitions");
    std::puts("PASS: keyboard factory gates, Win32 focus and scan identity, short taps, native forwarding and load retirement");
}

}

namespace ffx {
bool nativeResourceLoading() noexcept {return loading;}
unsigned generation() {return inputEpoch;}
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
    checkKeyboardFallback(input);
    check(input->Release()==0 && !native.refs,"release factory ownership");
    std::puts("PASS: DirectInput mouse fallback, real device forwarding, callback control and inert state");
}
