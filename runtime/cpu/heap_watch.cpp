// Names the title's heap that runs out, and measures how full each one gets.
//
// WHY THIS EXISTS (2026-12-27, Case Zero 5e6fa84 and 34ff589, every address derived again on
// this image). When a heap is full the title's allocator reads the block it did not get, at
// guest 0x1C, and the game crashes. The title has an "out of memory!" text with all the numbers,
// but the byte at 0x82A02F0C is 1 in the image and keeps it silent. So a crash report cannot say
// WHICH heap was full. Two parts:
//
//   * ALWAYS ON: a failed allocation logs the heap's number and name, the bytes asked, and the
//     free and largest free bytes. sub_8278ED00(size, heap) is the title's own report of it.
//     Only the two block finders (sub_82790438, sub_82790560) call it, on their failure path,
//     and only the allocator calls them.
//   * CW_HEAP_WATCH=1: once a second, on whichever thread allocates next, every heap is
//     measured, and one that reached a new low is logged. This walks the free lists under the
//     title's heap lock, so quote no frame time from such a run.
//
// The numbers come from the title's own two queries, the ones sub_8278ED00 and the title's heap
// table (sub_82789358) use. Both take the heap lock, a critical section, which a thread may take
// again. The tables were read from sub_82790278, which makes a heap: size 0x82A88180[i], name
// 0x82A055A0[i]. sub_82782E20 removes a heap and sets its size to 0.
//
// A heap's free bytes do not include free blocks in its pools of small blocks.
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

#include "live_guest.h"
#include "live_values.h"
#include "ppc_recomp_shared.h"

extern "C" PPC_FUNC(__imp__sub_82791878);   // allocate(size, flags, heap, ...)
extern "C" PPC_FUNC(__imp__sub_8278ED00);   // out of memory(size, heap) (the failed-allocation report)
extern "C" PPC_FUNC(__imp__sub_82788FE0);   // total free bytes of a heap
extern "C" PPC_FUNC(__imp__sub_82788F28);   // largest free block of a heap, at an alignment
extern "C" PPC_FUNC(__imp__sub_8285B3E0);   // take a lock
extern "C" PPC_FUNC(__imp__sub_827772E8);   // release a lock
extern "C" PPC_FUNC(__imp__sub_8276A9F8);   // create a streamed texture; 0 = its heap has no room (CZ sub_827CEE78)
extern "C" PPC_FUNC(__imp__sub_821D58A8);   // heap selection for a streamed texture (r3 = 3)

namespace
{
constexpr uint32_t kHeaps = 128;
constexpr uint32_t kSizes = 0x82A88180, kNames = 0x82A055A0, kLock = 0x82AA1B90;
constexpr uint32_t kImage = 0x82000000, kImageEnd = 0x82B40000;
constexpr uint32_t kLinesPerHeap = 6;

thread_local uint32_t t_size = 0;     // the allocation in progress on this thread
thread_local bool t_inside = false;   // our own queries must not recurse
static thread_local bool t_refuse = false;

// Call on a COPY of the context: the title's registers must not move under its caller.
uint32_t Call(PPCFunc* fn, const PPCContext& ctx, uint8_t* base, uint32_t r3, uint32_t r4 = 0)
{
    PPCContext c = ctx;
    c.r1.u64 = c.r1.u32 - 0x200;
    c.r3.u64 = r3;
    c.r4.u64 = r4;
    fn(c, base);
    return c.r3.u32;
}

struct Heap
{
    uint32_t size = 0, name = 0, free = 0, largest = 0;
};

// All of it under one hold of the lock, so the numbers belong together. size is 0 when there is
// no such heap.
Heap Measure(const PPCContext& ctx, uint8_t* base, uint32_t heap)
{
    Heap h;
    Call(__imp__sub_8285B3E0, ctx, base, kLock);
    h.size = PPC_LOAD_U32(kSizes + heap * 4);
    if (h.size)
    {
        h.name = PPC_LOAD_U32(kNames + heap * 4);
        h.free = Call(__imp__sub_82788FE0, ctx, base, heap);
        h.largest = Call(__imp__sub_82788F28, ctx, base, heap, 16);
    }
    Call(__imp__sub_827772E8, ctx, base, kLock);
    return h;
}

// A name that is not text in the image was made at run time and may be gone.
const char* Text(uint8_t* base, uint32_t p)
{
    return p >= kImage && p < kImageEnd ? reinterpret_cast<const char*>(base + p) : "?";
}

void Sample(const PPCContext& ctx, uint8_t* base)
{
    static Heap low[kHeaps];
    static const auto start = std::chrono::steady_clock::now();
    const double at =
        std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    for (uint32_t i = 0; i < kHeaps; ++i)
    {
        const Heap h = Measure(ctx, base, i);
        if (!h.size)
            continue;
        // A number is used again after its heap is removed: another size or name is another heap.
        const bool first = h.size != low[i].size || h.name != low[i].name;
        // A new low is a line only when it moved by 1% of the heap, or the log is all lows.
        if (!first && (h.largest >= low[i].largest || low[i].largest - h.largest < h.size / 100))
            continue;
        low[i] = h;
        fprintf(stderr, "[heapwatch] %.0f s heap %u \"%.60s\": size %u, free %u, largest free %u%s\n",
                at, i, Text(base, h.name), h.size, h.free, h.largest, first ? " (first)" : "");
    }
}

int64_t NowMs()
{
    return std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
int64_t NowNs()
{
    return std::chrono::nanoseconds(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}

// The live panel's samples: taken only while it keeps asking.
std::atomic<int64_t> g_wantedUntil{ 0 };
std::mutex g_m;
std::vector<LiveGuest::Heap> g_heaps;
std::atomic<bool> g_keepHistory{ false };
std::map<uint32_t, std::deque<LiveGuest::HeapPoint>> g_history;   // by heap number
constexpr size_t kHistory = 1800;                                 // half an hour
std::map<std::pair<uint32_t, bool>, LiveGuest::Shortage> g_shortages;

void NoteShortage(uint8_t* base, uint32_t heap, bool failed, uint32_t asked, uint32_t largest)
{
    std::lock_guard<std::mutex> lock(g_m);
    LiveGuest::Shortage& s = g_shortages[{ heap, failed }];
    s.number = heap;
    s.name = Text(base, heap < kHeaps ? PPC_LOAD_U32(kNames + heap * 4) : 0);
    s.failed = failed;
    ++s.times;
    s.last = asked;
    s.biggest = std::max(s.biggest, asked);
    s.largest = largest;
    s.atNs = NowNs();
}

void SampleForPanel(const PPCContext& ctx, uint8_t* base)
{
    std::vector<LiveGuest::Heap> now;
    for (uint32_t h = 0; h < kHeaps; ++h)
    {
        const Heap m = Measure(ctx, base, h);
        if (!m.size)
            continue;
        now.push_back({ h, Text(base, m.name), m.size, m.free, m.largest, m.free, m.free });
    }
    const int64_t at = NowNs();
    std::lock_guard<std::mutex> lock(g_m);
    if (g_keepHistory.load(std::memory_order_relaxed))
        for (const LiveGuest::Heap& n : now)
        {
            std::deque<LiveGuest::HeapPoint>& h = g_history[n.number];
            h.push_back({ at, n.size - std::min(n.free, n.size), n.size });
            if (h.size() > kHistory)
                h.pop_front();
        }
    for (LiveGuest::Heap& n : now)
        for (const LiveGuest::Heap& was : g_heaps)
            if (was.number == n.number && was.size == n.size)
            {
                n.lowest = std::min(n.lowest, was.lowest);
                n.highest = std::max(n.highest, was.highest);
            }
    g_heaps = std::move(now);
}
}   // namespace

std::vector<LiveGuest::Heap> LiveGuest::Heaps()
{
    g_wantedUntil.store(NowMs() + 2000, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(g_m);
    return g_heaps;
}
void LiveGuest::KeepHeapHistory() { g_keepHistory.store(true, std::memory_order_relaxed); }
void LiveGuest::HeapHistory(uint32_t number, int64_t fromNs, std::vector<HeapPoint>& out)
{
    out.clear();
    std::lock_guard<std::mutex> lock(g_m);
    const auto it = g_history.find(number);
    if (it == g_history.end())
        return;
    for (const HeapPoint& p : it->second)
        if (p.atNs >= fromNs)
            out.push_back(p);
}
std::vector<LiveGuest::Shortage> LiveGuest::Shortages()
{
    std::vector<Shortage> out;
    std::lock_guard<std::mutex> lock(g_m);
    for (const auto& [key, s] : g_shortages)
        out.push_back(s);
    return out;
}

PPC_FUNC(sub_8278ED00)
{
    // The limit is per heap: one noisy heap must not use up the line about another.
    static std::atomic<uint32_t> logged[kHeaps];
    const uint32_t asked = ctx.r3.u32, heap = ctx.r4.u32;
    if (heap < kHeaps)
    {
        const Heap h = Measure(ctx, base, heap);
        NoteShortage(base, heap, true, asked, h.largest);
        if (logged[heap].fetch_add(1) < kLinesPerHeap)
        {
            fprintf(stderr, "[gameheap] out of memory: heap %u \"%.60s\" (size %u): asked %u bytes, "
                            "free %u, largest free %u\n",
                    heap, Text(base, h.name), h.size, asked, h.free, h.largest);
            fflush(stderr);
        }
    }
    __imp__sub_8278ED00(ctx, base);
}

// CW_TEXTURE_REFUSE=N, the control for the count of textures left out: every Nth streamed
// texture is told that its heap has no room, so that a count of 0 means something.
PPC_FUNC(sub_82788F28)
{
    __imp__sub_82788F28(ctx, base);
    if (t_refuse)
        ctx.r3.u64 = 0;
}

// Makes one streamed texture (CZ sub_827CEE78). The size it needs goes out through r8.
PPC_FUNC(sub_8276A9F8)
{
    static const long every = [] {
        const char* e = getenv("CW_TEXTURE_REFUSE");
        return e ? atol(e) : 0L;
    }();
    static std::atomic<long> made{ 0 };
    const uint32_t sizeAt = ctx.r8.u32;
    t_refuse = every > 0 && ++made % every == 0;
    __imp__sub_8276A9F8(ctx, base);
    t_refuse = false;
    if (ctx.r3.u32 & 0xFF)
        return;
    const bool outer = t_inside;
    t_inside = true;
    const uint32_t heap = Call(__imp__sub_821D58A8, ctx, base, 3);
    const uint32_t asked =
        sizeAt >= 0x10000u && sizeAt < 0xFFFF0000u ? PPC_LOAD_U32(sizeAt) : 0;
    if (heap >= kHeaps || !PPC_LOAD_U32(kSizes + heap * 4))
    {
        t_inside = outer;
        return;
    }
    const uint32_t largest = Call(__imp__sub_82788F28, ctx, base, heap, 16);
    t_inside = outer;
    NoteShortage(base, heap, false, asked, largest);
    static std::atomic<uint32_t> logged{ 0 };
    if (logged.fetch_add(1) < 6)
        fprintf(stderr, "[gameheap] a texture was left out: heap %u \"%.60s\" has no piece of %u bytes "
                        "(largest free %u)\n", heap, Text(base, PPC_LOAD_U32(kNames + heap * 4)),
                asked, largest);
}

PPC_FUNC(sub_82791878)
{
    static const bool watch = [] {
        const char* e = getenv("CW_HEAP_WATCH");
        return e && *e && *e != '0';
    }();
    const bool keep = g_keepHistory.load(std::memory_order_relaxed);
    const bool wanted = NowMs() < g_wantedUntil.load(std::memory_order_relaxed);
    if ((watch || keep || wanted) && !t_inside)
    {
        static std::atomic<int64_t> next{ 0 };
        const bool panel = keep || wanted;
        const int64_t now = NowMs();
        int64_t due = next.load(std::memory_order_relaxed);
        if ((watch || panel) && now >= due && next.compare_exchange_strong(due, now + 1000))
        {
            t_inside = true;
            if (watch)
                Sample(ctx, base);
            if (panel)
                SampleForPanel(ctx, base);
            t_inside = false;
        }
    }
    const uint32_t outer = t_size;
    t_size = ctx.r3.u32;
    __imp__sub_82791878(ctx, base);
    LiveValues_Allocated(ctx.r3.u32, t_size);
    t_size = outer;
}
