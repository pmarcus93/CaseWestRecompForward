// Checks the performance panel's readings (runtime/host/perf_stats.cpp) without the game.
//
// WHY THIS EXISTS. A reading that is quietly wrong is worse than none: the panel is read to
// decide what to make faster. The load here is known, so each number has a right answer, and
// a clock this machine does not have must come back as "not available" and not as zero.
//
// Build: the CMake target perf_stats_test. Takes about three seconds. Exit 1 if any
// prediction failed.

#include "perf_stats.h"

#include "../runtime/cpu/guest_thread.h"
#include "../runtime/gpu/pump_split.h"

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <thread>

// The guest's clocks, as this test sets them.
static double g_mainSeconds = 0.0;
double GuestThread::CpuSecondsOf(const char* name)
{
    return !strcmp(name, "Main Thread") ? g_mainSeconds : -1.0;   // no Draw Thread bound
}
double split::WalkCpuSeconds() { return -1.0; }   // as with CW_PUMP_SPLIT=0

static int g_fail = 0;
static void Check(bool ok, const char* what, double got = 0.0)
{
    std::printf("  %s %s (%.2f)\n", ok ? "ok  " : "FAIL", what, got);
    g_fail += !ok;
}

static void Spin(double ms)
{
    const auto end = std::chrono::steady_clock::now() + std::chrono::duration<double, std::milli>(ms);
    while (std::chrono::steady_clock::now() < end) {}
}

// Frames of about 20 ms: 8 of them busy on this thread, the renderer's.
static void Run(int frames, uint64_t gpuNs)
{
    for (int i = 0; i < frames; ++i)
    {
        const auto next = std::chrono::steady_clock::now() + std::chrono::milliseconds(20);
        Spin(8.0);
        g_mainSeconds += 0.005;
        PerfStats::PanelCost(0.5);
        std::this_thread::sleep_until(next);
        PerfStats::Frame(gpuNs);
    }
}

int main()
{
    using namespace PerfStats;
    Check(!Read().ready, "nothing is shown before anything is measured");
    Run(10, 6'000'000);
    Check(!Read().ready, "nor before one whole second");
    Run(60, 6'000'000);
    Snapshot s = Read();
    Check(s.ready && s.frameMs > 19.0 && s.frameMs < 40.0, "the frame", s.frameMs);
    Check(std::fabs(s.ms[GameMain] - 5.0) < 0.3, "a guest thread's time per frame", s.ms[GameMain]);
    Check(s.ms[Renderer] > 6.0 && s.ms[Renderer] < 9.5, "the calling thread's own", s.ms[Renderer]);
    Check(std::fabs(s.ms[Gpu] - 6.0) < 0.01, "the GPU's", s.ms[Gpu]);
    Check(std::fabs(s.panelMs - 0.5) < 0.05, "the panel's own cost", s.panelMs);
    Check(s.ms[GameDraw] < 0.0 && s.ms[Commands] < 0.0,
          "a thread with no clock is not available, not zero", s.ms[GameDraw]);
    Check(s.cpuPercent > 0.0 && s.cpuPercent <= 100.0 && s.cores > 0, "the process", s.cpuPercent);
    Check(s.memoryMb > 0.5, "its memory", s.memoryMb);
#if defined(__APPLE__)
    Check(s.heat && *s.heat, s.heat ? s.heat : "no heat reading");
#else
    Check(!s.heat, "no heat reading on this system");
#endif

    std::this_thread::sleep_for(std::chrono::milliseconds(1100));   // the panel was hidden
    Frame(0);
    Check(!Read().ready, "after a pause the old readings are dropped");
    Run(60, 0);
    Check(Read().ready && Read().ms[Gpu] < 0.0, "a GPU with no timer is not available",
          Read().ms[Gpu]);
    std::printf("%s (%d failed)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
