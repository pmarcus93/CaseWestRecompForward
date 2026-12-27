#pragma once

// Which sound output to use when the system's default one is a game controller. The choice
// alone, without Windows calls, so that tools/audio_route_test.cpp can check it anywhere.
// audio_route_win.cpp reads the outputs and explains why this exists.

#include <string>
#include <vector>

namespace audio_route {

enum class Kind
{
    Other,       // a monitor, a receiver, or not known: may have no speakers behind it
    LineOut,
    Listening,   // speakers, headphones, a headset
};

struct Output
{
    std::wstring id;
    std::wstring name;   // the friendly name, which is also SDL's name for it
    Kind kind = Kind::Other;
};

// A DualShock 4 calls itself only "Wireless Controller", which an Xbox pad's name contains.
// An Xbox pad has an output only while a headset is plugged into it, so it keeps the sound.
inline bool IsPad(const Output& o)
{
    const auto has = [&](const wchar_t* s) { return o.name.find(s) != std::wstring::npos; };
    return has(L"DualSense") || has(L"DualShock") ||
           (has(L"Wireless Controller") && !has(L"Xbox"));
}

// The output to open by name, or null to follow the system's default. `beforePad` is the id
// of the last default that was not a pad, empty if none was seen; it is updated here.
inline const Output* Pick(const Output& def, const std::vector<Output>& all,
                          std::wstring& beforePad)
{
    if (!IsPad(def))
    {
        beforePad = def.id;
        return nullptr;
    }
    const Output* best = nullptr;
    int bestRank = -1;
    for (const Output& o : all)
    {
        if (IsPad(o))
            continue;
        const int rank = o.id == beforePad ? 3 : int(o.kind);
        if (rank > bestRank)
        {
            best = &o;
            bestRank = rank;
        }
    }
    return best;   // null when the pad is the only output: better than no sound
}

} // namespace audio_route
