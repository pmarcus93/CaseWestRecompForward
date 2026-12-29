// CASE WEST GUEST ADDRESSES, for the input delay timer (host/input_timer.h) and for the start
// of a frame under a cap (host/frame_start.h).
//
// This file is their only part that belongs to this title. A port of another game on
// the same engine finds the same four functions in its own image and replaces the numbers;
// everything else is shared.
//
// The title's input and frame, as far as the timer needs them (Case Zero's four functions
// and their Case West matches):
//
//   sub_825A4ED0   one turn of the title's main loop: measures its time step, updates, renders
//                  and hands the frame over. The input is taken early in the update.
//                  (Case Zero sub_825D2610; the first 17 instructions match exactly, then
//                  Case West inserts a 17-instruction block before the render handoff. Its
//                  sole caller loops in the setup-then-infinite-loop shape at sub_825A9E18.)
//   sub_82801760   a controller moves everything it has polled since the last frame (up to 32
//                  XInput states, 16 bytes each, first word the packet number) from its
//                  pending queue to the one it converts this frame. Early in the update.
//                  (Case Zero sub_82806E28, shape_match 1.000 unique.)
//   sub_82767E08   end of the render half: waits for the draw thread to finish the previous
//                  frame, counts this one at +0xB50 (2896) and signals the draw thread.
//                  (Case Zero sub_827CC770; same offsets, callees and order.)
//   sub_8276EF98   the draw thread plays one frame. The next hand-off waits for it, so the
//                  counter read here is the number of the frame being drawn.
//                  (Case Zero sub_827D2FC0; whole 174-instruction body matches.)
#include "ppc_recomp_shared.h"

#include "../gpu/vd.h"
#include "../host/frame_start.h"
#include "../host/input_timer.h"
#include "input_latency.h"

extern "C" PPC_FUNC(__imp__sub_825A4ED0);
extern "C" PPC_FUNC(__imp__sub_82801760);
extern "C" PPC_FUNC(__imp__sub_82767E08);
extern "C" PPC_FUNC(__imp__sub_8276EF98);

namespace
{
constexpr uint32_t kPendingSamples = 9876, kPendingCount = 9132, kUserIndex = 9236;
constexpr uint32_t kSampleBytes = 16, kMaxSamples = 32;
constexpr uint32_t kFrameCounter = 2896;
}

PPC_FUNC(sub_825A4ED0)
{
    // The cap is two of our vblanks (gpu/vd.cpp); without one they come every millisecond.
    const int vblankUs = Vd_VblankPeriodUs();
    FrameStart::Wait(vblankUs > 1000 ? uint64_t(vblankUs) * 2000 : 0);
    __imp__sub_825A4ED0(ctx, base);
}

PPC_FUNC(sub_82801760)
{
    InputLatency_BeforeTake(ctx, base, ctx.r3.u32);
    if (InputTimer::On())
    {
        const uint32_t pad = ctx.r3.u32;
        uint32_t n = PPC_LOAD_U32(pad + kPendingCount);
        if (n > kMaxSamples)
            n = kMaxSamples;
        if (n && PPC_LOAD_U32(pad + kUserIndex) == 0)
            InputTimer::GameTook(
                PPC_LOAD_U32(pad + kPendingSamples + (n - 1) * kSampleBytes), int(n));
    }
    __imp__sub_82801760(ctx, base);
}

PPC_FUNC(sub_82767E08)
{
    // Numbered before the call: only this thread moves the counter, and the draw thread may
    // be through the frame's first packets by the time the call returns.
    const uint32_t frame = PPC_LOAD_U32(ctx.r3.u32 + kFrameCounter) + 1;
    FrameStart::HandedOff(frame);
    InputTimer::FrameHandedOff(frame);
    __imp__sub_82767E08(ctx, base);
}

PPC_FUNC(sub_8276EF98)
{
    const uint32_t frame = PPC_LOAD_U32(ctx.r3.u32 + kFrameCounter);
    FrameStart::Drawing(frame);
    InputTimer::FrameDrawing(frame);
    __imp__sub_8276EF98(ctx, base);
}
