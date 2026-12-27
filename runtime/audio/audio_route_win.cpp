// Which output the game plays through on Windows, and the one it must not: a game controller.
//
// WHY. A DualSense on a USB cable is also a sound card, and Windows can make it the default
// output as soon as it is connected. SDL follows the default, so the game goes silent: the
// pad's speaker is not something a player hears the game from.
//
// HOW. While the default output is a PlayStation pad, name another one: the default from
// before the pad, if this run saw it, or else the best of what is connected (speakers and
// headphones ahead of a monitor's HDMI sound, which may have no speakers behind it). Any
// other default is the player's choice and is followed. The Windows setting is not touched.
// The choice itself is in audio_route_pick.h.
//
// CW_PAD_SPEAKER=1 lets the pad have the sound: the control arm, and the way to play through
// headphones plugged into the pad.
#include "audio_route_win.h"

#include <windows.h>

// The COM headers still spell pointers `FAR *` and `NEAR *`; windows.h makes those `far`
// and `near`, and win_compat.h has taken both away.
#undef FAR
#undef NEAR
#define FAR
#define NEAR
#include <initguid.h>   // before the two below: it makes them define their GUIDs here
#include <mmdeviceapi.h>
#include <functiondiscoverykeys_devpkey.h>
#include <objbase.h>
#include <wrl/client.h>

#include <cstdlib>

#include "audio_route_pick.h"

using Microsoft::WRL::ComPtr;

namespace {

audio_route::Kind KindOf(UINT form)
{
    switch (form)
    {
    case Speakers:
    case Headphones:
    case Headset:
        return audio_route::Kind::Listening;
    case LineLevel:
        return audio_route::Kind::LineOut;
    default:
        return audio_route::Kind::Other;
    }
}

bool Read(IMMDevice* dev, audio_route::Output& out)
{
    LPWSTR id = nullptr;
    if (FAILED(dev->GetId(&id)))
        return false;
    out.id = id;
    CoTaskMemFree(id);

    ComPtr<IPropertyStore> props;
    if (FAILED(dev->OpenPropertyStore(STGM_READ, &props)))
        return false;
    PROPVARIANT v;
    PropVariantInit(&v);
    if (SUCCEEDED(props->GetValue(PKEY_Device_FriendlyName, &v)) && v.vt == VT_LPWSTR)
        out.name = v.pwszVal;
    PropVariantClear(&v);
    if (SUCCEEDED(props->GetValue(PKEY_AudioEndpoint_FormFactor, &v)) && v.vt == VT_UI4)
        out.kind = KindOf(v.ulVal);
    PropVariantClear(&v);
    return !out.name.empty();
}

std::string Utf8(const std::wstring& w)
{
    const int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), nullptr, 0,
                                      nullptr, nullptr);
    std::string s(size_t(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.data(), int(w.size()), s.data(), n, nullptr, nullptr);
    return s;
}

std::string PickName()
{
    static std::wstring beforePad;   // the default output before a pad took its place

    ComPtr<IMMDeviceEnumerator> outputs;
    if (FAILED(CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL,
                                IID_PPV_ARGS(&outputs))))
        return {};
    ComPtr<IMMDevice> dev;
    audio_route::Output def;
    // eConsole is the role SDL opens.
    if (FAILED(outputs->GetDefaultAudioEndpoint(eRender, eConsole, &dev)) ||
        !Read(dev.Get(), def))
        return {};

    std::vector<audio_route::Output> all;
    if (audio_route::IsPad(def))
    {
        ComPtr<IMMDeviceCollection> list;
        UINT count = 0;
        if (FAILED(outputs->EnumAudioEndpoints(eRender, DEVICE_STATE_ACTIVE, &list)) ||
            FAILED(list->GetCount(&count)))
            return {};
        for (UINT i = 0; i < count; i++)
        {
            ComPtr<IMMDevice> d;
            audio_route::Output o;
            if (SUCCEEDED(list->Item(i, &d)) && Read(d.Get(), o))
                all.push_back(std::move(o));
        }
    }
    const audio_route::Output* pick = audio_route::Pick(def, all, beforePad);
    return pick ? Utf8(pick->name) : std::string();
}

} // namespace

std::string AudioRoute_Pick()
{
    static const bool allowPad = getenv("CW_PAD_SPEAKER") != nullptr;
    if (allowPad)
        return {};
    // The first call comes from a guest thread, whose COM state is not ours to assume.
    const HRESULT co = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    std::string name = PickName();
    if (SUCCEEDED(co))
        CoUninitialize();
    return name;
}
