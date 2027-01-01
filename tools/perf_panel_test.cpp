// Checks the performance panel's data source (runtime/host/pacing_graph.cpp) without a window.
//
// WHY THIS EXISTS. The old CPU-rasterised panel is gone: F6 is drawn with Dear ImGui over the
// finished frame (host/perf_panel.cpp, gpu/imgui_layer.cpp), so there are no pixels to inspect
// here. What remains testable without Vulkan is what the window reads: the pacing samples, the
// display-over-CPU source choice, the time and count windows, and the F6 switch.
//
// Build: the CMake target perf_panel_test. Exit 1 if any prediction failed.

#include "pacing_graph.h"
#include "settings.h"

#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

// The settings and hitch-recorder seams pacing_graph.cpp reaches for.
static CzPerfPanel g_setting = CzPerfPanel::Off;
CzPerfPanel Settings_PerfPanel() { return g_setting; }
void Settings_SetPerfPanel(CzPerfPanel shown) { g_setting = shown; }
namespace HitchRecorder
{
void Present(uint32_t, double) {}
void Displayed(double) {}
void DisplayLost() {}
}

static int g_fail = 0;
static void Check(bool ok, const char* what)
{
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    g_fail += !ok;
}

int main()
{
    using namespace PacingGraph;
    std::vector<float> last;
    int late[4];
    Source src = Last(10, last, late);
    Check(src == Source::Cpu && last.empty(), "nothing is shown before a frame is sampled");

    for (int i = 0; i < 20; ++i)
        AddSample(10.0 + i, Source::Cpu);
    src = Last(5, last, late);
    Check(src == Source::Cpu && last.size() == 5 && last.front() == 25.0f && last.back() == 29.0f,
          "the CPU's last five intervals, oldest first");

    std::vector<Sample> recent;
    src = Recent(1.0, recent);
    Check(src == Source::Cpu && recent.size() == 20 && recent.front().ms == 10.0f &&
              recent.back().ms == 29.0f,
          "Recent gives every sample of the window, oldest first");
    Check(recent.size() < 2 || recent[1].atNs >= recent[0].atNs, "and they are in time order");

    AddSample(0.0, Source::Cpu);
    AddSample(-1.0, Source::Cpu);
    AddSample(1001.0, Source::Cpu);
    Last(100, last, late);
    Check(last.back() == 29.0f, "nonsense intervals are dropped");

    AddSample(16.0, Source::Display);
    AddSample(17.0, Source::Display);
    src = Last(2, last, late);
    Check(src == Source::Display && last.size() == 2 && last.back() == 17.0f,
          "display samples win while they are flowing");
    AddSample(26.7, Source::Display, 0, LateFrame::Screen);
    AddSample(26.7, Source::Display, 0, LateFrame::Gpu);
    Last(4, last, late);
    Check(last.size() == 4 && late[int(LateFrame::No)] == 2 && late[int(LateFrame::Screen)] == 1 &&
              late[int(LateFrame::Gpu)] == 1 && !late[int(LateFrame::Game)],
          "late frames are counted by cause");

    const int64_t old = std::chrono::nanoseconds(
        std::chrono::steady_clock::now().time_since_epoch()).count() - 2'000'000'000;
    std::vector<Sample> onlyRecent;
    // Recent(0.5) is empty at once with no sample inside half a second unless one just arrived;
    // wait for the display ring to stop flowing and make sure the CPU fallback returns.
    std::this_thread::sleep_for(std::chrono::milliseconds(1100));
    src = Recent(60.0, onlyRecent);
    Check(src == Source::Cpu && onlyRecent.size() == 20,
          "when the display stops reporting the CPU samples are used again");
    (void)old;

    Check(!Visible(), "F6 starts hidden from the saved setting");
    Next();
    Check(g_setting == CzPerfPanel::Fps && Visible(), "F6 shows the frame rate and saves it");
    Next();
    Check(g_setting == CzPerfPanel::Graph && Visible(), "then adds its graph");
    Next();
    Check(g_setting == CzPerfPanel::Full && Visible(), "then the full panel");
    Next();
    Check(g_setting == CzPerfPanel::Off && !Visible(), "and then hides it again");

    std::printf("%s (%d failed)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
