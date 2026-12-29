#include "memory_log.h"
#include "perf_stats.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <mutex>

#include "../kernel/heap.h"

#if defined(_WIN32)
#include <windows.h>
#include <psapi.h>
#else
#include <unistd.h>
#endif
#if defined(__APPLE__)
#include <mach/mach.h>
#endif

namespace MemoryLog
{
namespace
{

using Clock = std::chrono::steady_clock;

Memory g_lastMemory;                       // under g_mutex
std::mutex g_mutex;
std::atomic<int64_t> g_asked{ 0 };         // steady_clock ticks of the last KeepAsked
bool g_logDue = false;                     // renderer thread only; set by Due

double ProcessMb()
{
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS m{};
    if (!K32GetProcessMemoryInfo(GetCurrentProcess(), &m, sizeof m))
        return -1.0;
    return double(m.WorkingSetSize) / 1048576.0;
#elif defined(__APPLE__)
    // The footprint, the figure Activity Monitor shows.
    task_vm_info_data_t info{};
    mach_msg_type_number_t count = TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(), TASK_VM_INFO, task_info_t(&info), &count) != KERN_SUCCESS)
        return -1.0;
    return double(info.phys_footprint) / 1048576.0;
#else
    double mb = -1.0;
    if (FILE* f = fopen("/proc/self/statm", "r"))
    {
        long total = 0, resident = 0;
        if (fscanf(f, "%ld %ld", &total, &resident) == 2)
            mb = double(resident) * double(sysconf(_SC_PAGESIZE)) / 1048576.0;
        fclose(f);
    }
    return mb;
#endif
}

// Windows: what the process has committed. The working set above leaves out pages the system
// has taken back, so a leak nobody touches would not show in it. -1 elsewhere.
double PrivateMb()
{
#if defined(_WIN32)
    PROCESS_MEMORY_COUNTERS_EX m{};
    if (K32GetProcessMemoryInfo(GetCurrentProcess(),
                                reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&m), sizeof m))
        return double(m.PrivateUsage) / 1048576.0;
#endif
    return -1.0;
}

// What the system could still give out without swapping. -1 where it is not told.
double SystemFreeMb()
{
#if defined(_WIN32)
    MEMORYSTATUSEX m{};
    m.dwLength = sizeof m;
    if (GlobalMemoryStatusEx(&m))
        return double(m.ullAvailPhys) / 1048576.0;
#elif !defined(__APPLE__)
    double mb = -1.0;
    if (FILE* f = fopen("/proc/meminfo", "r"))
    {
        char line[128];
        unsigned long long kb = 0;
        while (mb < 0.0 && fgets(line, sizeof line, f))
            if (sscanf(line, "MemAvailable: %llu kB", &kb) == 1)
                mb = double(kb) / 1024.0;
        fclose(f);
    }
    return mb;
#endif
    return -1.0;
}

}   // namespace

bool Due()
{
    static Clock::time_point next{}, nextAsked{};
    const auto now = Clock::now();
    g_logDue = now >= next;
    if (g_logDue)
        next = now + std::chrono::seconds(10);
    const int64_t askedTicks = g_asked.load(std::memory_order_relaxed);
    const auto asked = askedTicks ? Clock::time_point(Clock::duration(askedTicks))
                                  : Clock::time_point{};
    const bool wanted = askedTicks && now - asked < std::chrono::seconds(2) && now >= nextAsked;
    if (wanted)
        nextAsked = now + std::chrono::seconds(1);
    return g_logDue || wanted;
}

void KeepAsked()
{
    g_asked.store(Clock::now().time_since_epoch().count(), std::memory_order_relaxed);
}

Memory Last()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_lastMemory;
}

void Write(const GpuMemory& gpu)
{
    {
        constexpr double kMb = 1048576.0;
        size_t free = 0, largest = 0, size = 0;
        g_heap.PhysicalFree(free, largest, size);
        const Memory m{ true, gpu, ProcessMb(), SystemFreeMb(), double(size) / kMb,
                        double(free) / kMb, double(largest) / kMb };
        std::lock_guard<std::mutex> lock(g_mutex);
        g_lastMemory = m;
    }
    if (!g_logDue)
        return;
    static const Clock::time_point start = Clock::now();
    char priv[32] = "", sys[40] = "", used[64] = "";
    if (const double mb = PrivateMb(); mb >= 0.0)
        snprintf(priv, sizeof priv, " (private %.0f)", mb);
    if (const double mb = SystemFreeMb(); mb >= 0.0)
        snprintf(sys, sizeof sys, ", system free %.0f", mb);
    if (gpu.usedMb >= 0.0)
        snprintf(used, sizeof used, " | gpu %.0f of %.0f", gpu.usedMb, gpu.budgetMb);
    fprintf(stderr,
            "[mem] %.0f s, MB: process %.0f%s, game heap %.0f%s%s | textures %zu in %.0f "
            "(blocks %.0f, freed %llu, rebuilt %llu) | pipelines %zu\n",
            std::chrono::duration<double>(Clock::now() - start).count(), ProcessMb(), priv,
            double(g_heap.UsedBytes()) / 1048576.0, sys, used, gpu.textures, gpu.textureMb,
            gpu.blockMb, (unsigned long long)gpu.texturesFreed,
            (unsigned long long)gpu.texturesFreedBack, gpu.pipelines);
}

}   // namespace MemoryLog

namespace PerfStats
{
Memory MemoryNow()
{
    MemoryLog::KeepAsked();
    return MemoryLog::Last();
}
} // namespace PerfStats
