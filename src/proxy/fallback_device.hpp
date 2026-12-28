#pragma once
#include <atomic>
#define DIRECTINPUT_VERSION 0x0800
#include <dinput.h>

namespace ffx::proxy {
// A keyboard candidate can retain the system device. Unhandled methods
// preserve that device's behavior. An inert device has no system delegate.
class FallbackDevice : public IDirectInputDevice8A {
protected:
    std::atomic<ULONG> refs{0};
    IDirectInputDevice8A* system=nullptr;
public:
    HRESULT WINAPI QueryInterface(REFIID iid,void** out) override {
        if(!out) return E_POINTER;
        *out=nullptr;
        if(iid!=__uuidof(IUnknown) && iid!=IID_IDirectInputDevice8A)
            return system?system->QueryInterface(iid,out):E_NOINTERFACE;
        *out=this;
        AddRef();
        return S_OK;
    }
    ULONG WINAPI AddRef() override {return ++refs;}
    ULONG WINAPI Release() override {return --refs;}
    HRESULT WINAPI EnumObjects(LPDIENUMDEVICEOBJECTSCALLBACKA callback,void* context,DWORD flags) override {
        return system?system->EnumObjects(callback,context,flags):DI_OK;
    }
    HRESULT WINAPI GetProperty(REFGUID property,LPDIPROPHEADER value) override {
        return system?system->GetProperty(property,value):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI SetEventNotification(HANDLE event) override {
        return system?system->SetEventNotification(event):DI_OK;
    }
    HRESULT WINAPI GetObjectInfo(LPDIDEVICEOBJECTINSTANCEA info,DWORD object,DWORD flags) override {
        return system?system->GetObjectInfo(info,object,flags):DIERR_OBJECTNOTFOUND;
    }
    HRESULT WINAPI RunControlPanel(HWND window,DWORD flags) override {
        return system?system->RunControlPanel(window,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI Initialize(HINSTANCE instance,DWORD version,REFGUID guid) override {
        return system?system->Initialize(instance,version,guid):DIERR_ALREADYINITIALIZED;
    }
    HRESULT WINAPI CreateEffect(REFGUID guid,LPCDIEFFECT effect,LPDIRECTINPUTEFFECT* out,IUnknown* outer) override {
        return system?system->CreateEffect(guid,effect,out,outer):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI EnumEffects(LPDIENUMEFFECTSCALLBACKA callback,void* context,DWORD type) override {
        return system?system->EnumEffects(callback,context,type):DI_OK;
    }
    HRESULT WINAPI GetEffectInfo(LPDIEFFECTINFOA info,REFGUID guid) override {
        return system?system->GetEffectInfo(info,guid):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI GetForceFeedbackState(DWORD* status) override {
        return system?system->GetForceFeedbackState(status):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI SendForceFeedbackCommand(DWORD flags) override {
        return system?system->SendForceFeedbackCommand(flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI EnumCreatedEffectObjects(LPDIENUMCREATEDEFFECTOBJECTSCALLBACK callback,void* context,DWORD flags) override {
        return system?system->EnumCreatedEffectObjects(callback,context,flags):DI_OK;
    }
    HRESULT WINAPI Escape(LPDIEFFESCAPE data) override {
        return system?system->Escape(data):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI SendDeviceData(DWORD size,LPCDIDEVICEOBJECTDATA data,DWORD* count,DWORD flags) override {
        return system?system->SendDeviceData(size,data,count,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI EnumEffectsInFile(LPCSTR file,LPDIENUMEFFECTSINFILECALLBACK callback,void* context,DWORD flags) override {
        return system?system->EnumEffectsInFile(file,callback,context,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI WriteEffectToFile(LPCSTR file,DWORD count,LPDIFILEEFFECT effects,DWORD flags) override {
        return system?system->WriteEffectToFile(file,count,effects,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI BuildActionMap(LPDIACTIONFORMATA actions,LPCSTR user,DWORD flags) override {
        return system?system->BuildActionMap(actions,user,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI SetActionMap(LPDIACTIONFORMATA actions,LPCSTR user,DWORD flags) override {
        return system?system->SetActionMap(actions,user,flags):DIERR_UNSUPPORTED;
    }
    HRESULT WINAPI GetImageInfo(LPDIDEVICEIMAGEINFOHEADERA info) override {
        return system?system->GetImageInfo(info):DIERR_UNSUPPORTED;
    }
};
}
