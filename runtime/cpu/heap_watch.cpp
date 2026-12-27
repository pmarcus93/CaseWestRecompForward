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
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "ppc_recomp_shared.h"

extern "C" PPC_FUNC(__imp__sub_82791878);   // allocate(size, flags, heap, ...)
extern "C" PPC_FUNC(__imp__sub_8278ED00);   // out of memory(size, heap)
extern "C" PPC_FUNC(__imp__sub_82788FE0);   // total free bytes of a heap
extern "C" PPC_FUNC(__imp__sub_82788F28);   // largest free block of a heap, at an alignment
extern "C" PPC_FUNC(__imp__sub_8285B3E0);   // take a lock
extern "C" PPC_FUNC(__imp__sub_827772E8);   // release a lock

namespace
{
constexpr uint32_t kHeaps = 128;
constexpr uint32_t kSizes = 0x82A88180, kNames = 0x82A055A0, kLock = 0x82AA1B90;
constexpr uint32_t kImage = 0x82000000, kImageEnd = 0x82B40000;
constexpr uint32_t kLinesPerHeap = 6;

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
}   // namespace

PPC_FUNC(sub_8278ED00)
{
    // The limit is per heap: one noisy heap must not use up the line about another.
    static std::atomic<uint32_t> logged[kHeaps];
    const uint32_t asked = ctx.r3.u32, heap = ctx.r4.u32;
    if (heap < kHeaps && logged[heap].fetch_add(1) < kLinesPerHeap)
    {
        const Heap h = Measure(ctx, base, heap);
        fprintf(stderr, "[gameheap] out of memory: heap %u \"%.60s\" (size %u): asked %u bytes, "
                        "free %u, largest free %u\n",
                heap, Text(base, h.name), h.size, asked, h.free, h.largest);
        fflush(stderr);
    }
    __imp__sub_8278ED00(ctx, base);
}

PPC_FUNC(sub_82791878)
{
    static const bool watch = [] {
        const char* e = getenv("CW_HEAP_WATCH");
        return e && *e && *e != '0';
    }();
    if (watch)
    {
        static std::atomic<int64_t> next{ 0 };
        static std::atomic<bool> busy{ false };
        const int64_t now = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::steady_clock::now().time_since_epoch()).count();
        if (now >= next.load() && !busy.exchange(true))
        {
            if (now >= next.load())   // another thread may have measured in between
            {
                next.store(now + 1000);
                Sample(ctx, base);
            }
            busy.store(false);
        }
    }
    __imp__sub_82791878(ctx, base);
}
