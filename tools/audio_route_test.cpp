// The choice of a sound output when a game controller is the system's default one
// (runtime/audio/audio_route_pick.h). The code that reads the outputs is Windows only and is
// not covered here. Exit 1 = a check failed.
#include "audio_route_pick.h"

#include <cstdio>

using namespace audio_route;

static int g_failed = 0;

static void Check(const char* what, const Output* got, const wchar_t* want)
{
    const std::wstring name = got ? got->name : L"";
    const bool ok = name == want;
    g_failed += !ok;
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (!ok)
        printf("      got '%ls', expected '%ls'\n", name.c_str(), want);
}

int main()
{
    const Output pad{ L"p", L"Speakers (DualSense Wireless Controller)", Kind::Listening };
    const Output ds4{ L"4", L"Speakers (Wireless Controller)", Kind::Listening };
    const Output xbox{ L"x", L"Headset (Xbox Wireless Controller)", Kind::Listening };
    const Output hdmi{ L"h", L"Monitor (HDMI)", Kind::Other };
    const Output line{ L"l", L"Line out (USB)", Kind::LineOut };
    const Output pc{ L"s", L"Speakers (Realtek)", Kind::Listening };
    std::wstring before;

    Check("an ordinary default is followed", Pick(pc, {}, before), L"");
    Check("an Xbox pad's headset is followed", Pick(xbox, {}, before), L"");

    before.clear();
    Check("speakers before a monitor", Pick(pad, { pad, hdmi, line, pc }, before),
          L"Speakers (Realtek)");
    Check("a line output before a monitor", Pick(pad, { hdmi, pad, line }, before),
          L"Line out (USB)");
    Check("a DualShock 4 is a pad too", Pick(ds4, { ds4, pad, pc }, before),
          L"Speakers (Realtek)");
    Check("a pad alone keeps the sound", Pick(pad, { pad, ds4 }, before), L"");

    Pick(hdmi, {}, before);
    Check("the default from before the pad comes first", Pick(pad, { pc, pad, hdmi }, before),
          L"Monitor (HDMI)");
    Check("but not once it is gone", Pick(pad, { pc, pad }, before), L"Speakers (Realtek)");
    Check("and it is still remembered", Pick(pad, { pc, hdmi, pad }, before),
          L"Monitor (HDMI)");

    printf("%s\n", g_failed ? "FAILED" : "all passed");
    return g_failed != 0;
}
