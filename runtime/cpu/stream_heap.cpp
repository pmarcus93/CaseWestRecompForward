// The "Streaming world heap" grown by 8 MiB, taken from the streamed world textures' heap.
//
// WHY THIS EXISTS (2026-12-27, Case Zero #61, every address derived again on this image). The
// title crashes when this heap runs out: its allocator reads the block it did not get, at guest
// 0x1C. The title makes it 26,628,096 bytes. CW_HEAP_WATCH=1 showed 0.88 MB of it free in two
// levels here (the first area, and the crowd), less than the 1.3 MB Case Zero found.
//
// WHERE THE MEMORY COMES FROM. The "SW Texture heap", as in zombie_heap.cpp, which explains
// the title's one fixed block. Both sizes are functions with one caller (they return to
// 0x8242EDEC and 0x8242EDF4, once at boot, this one first). The caller keeps this answer and
// uses it for the block and for the heap made in it. sub_82484BB0 returns GROWTH more, and
// zombie_heap.cpp's sub_82484BF8 returns GROWTH less.
//
// CW_STREAM_HEAP_GROWTH_MB=N picks another amount (0..32); 0 is the title's size, the control.
// With CW_ZOMBIE_HEAP_GROWTH_MB set (mods) the default is 0: that setup takes its bytes from
// the same heap, and mods were made without this.
#include "stream_heap.h"

#include <cstdio>
#include <cstdlib>

#include "ppc_recomp_shared.h"

extern "C" PPC_FUNC(__imp__sub_82484BB0);

uint32_t StreamHeapGrowth()
{
    static const uint32_t g = [] {
        if (const char* e = getenv("CW_STREAM_HEAP_GROWTH_MB"); e && *e)
        {
            char* end = nullptr;
            const long v = strtol(e, &end, 10);
            if (!*end && v >= 0 && v <= 32)
                return uint32_t(v) << 20;
            fprintf(stderr, "[streamheap] CW_STREAM_HEAP_GROWTH_MB=%s ignored (0..32)\n", e);
        }
        const char* mods = getenv("CW_ZOMBIE_HEAP_GROWTH_MB");
        return mods && *mods ? 0u : 8u << 20;
    }();
    return g;
}

PPC_FUNC(sub_82484BB0)
{
    __imp__sub_82484BB0(ctx, base);
    const uint32_t g = StreamHeapGrowth(), was = ctx.r3.u32;
    if (!g)
        return;
    ctx.r3.u64 = was + g;
    fprintf(stderr, "[streamheap] Streaming world heap: %u -> %u bytes, from the SW Texture heap "
                    "(CW_STREAM_HEAP_GROWTH_MB=0 keeps both)\n", was, ctx.r3.u32);
}
