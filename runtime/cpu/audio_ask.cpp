// AN ANSWER FROM THE AUDIO THREAD WITHOUT WAITING FOR ITS NEXT TICK (from Case Zero).
//
// The title can ask its Audio Thread a question and stand still until the answer comes
// (sub_827DEB50, which looks once a millisecond). The Audio Thread (sub_827EEDE0) reads its
// messages, updates, and sleeps for the rest of a 10 ms tick, so a question asked just after it
// went to sleep costs a whole tick, and questions asked one after another cost one each.
//
// So while somebody waits, the sleep is interrupted: the Audio Thread reads its messages, with
// the call its next tick would have begun with, and sleeps on. Its ticks stay where they were.
//
// On by default; CW_AUDIO_ASK_FAST=0 is the control. CW_AUDIO_ASK_TRACE=1 logs, on both sides,
// how long the questions took.
//
// THE ADDRESSES were found in this image, not taken from Case Zero's. docs/imported-fixes.md
// has the evidence for each. The thread is created with the name "Audio Thread".
#include "ppc_recomp_shared.h"

#include <chrono>
#include <condition_variable>
#include <cstdio>
#include <cstdlib>
#include <mutex>

#include "guest_thread.h"
#include "hitch_recorder.h"

extern "C" PPC_FUNC(__imp__sub_827EEDE0);   // the Audio Thread's loop, r3 = the audio system
extern "C" PPC_FUNC(__imp__sub_8279BC68);   // one turn of the wait: housekeeping, then 1 ms
extern "C" PPC_FUNC(__imp__sub_827773D0);   // sleep: r3 = ms, r4 = alertable
extern "C" PPC_FUNC(__imp__sub_827DEB50);   // ask, and wait for the answer
PPC_FUNC(sub_827DE9B0);                      // read the messages, r3 = the audio system

namespace
{
using Clock = std::chrono::steady_clock;

std::mutex g_mutex;
std::condition_variable g_asked, g_answered;
uint64_t g_questions = 0, g_reads = 0;   // turns of a wait; the last one the thread has read for

// Only two sleeps are touched: the one that ends the loop's tick and the one that ends a turn of
// the wait. Both functions reach others through what they call, and reading messages in the
// middle of an update is something the title never does. The sleep has no stack frame of its
// own, so r1 in it is its caller's: these are the sizes of the two callers' frames.
constexpr uint32_t kLoopFrame = 0xA0, kTurnFrame = 0x60;
thread_local uint32_t t_audioSystem = 0, t_loopFrame = 0;   // on the Audio Thread, in its loop
thread_local uint32_t t_turnFrame = 0;                      // on a thread inside a turn

bool On()
{
    static const bool on = [] {
        const char* e = getenv("CW_AUDIO_ASK_FAST");
        const bool v = !e || atoi(e) != 0;
        fprintf(stderr, "[audio] CW_AUDIO_ASK_FAST %s\n",
                v ? "ON: a question to the audio thread is read at once"
                  : "off: a question to the audio thread waits for its next tick");
        return v;
    }();
    return on;
}

// CW_AUDIO_ASK_TRACE=1: one line for each 10 s in which there were questions.
void Trace(Clock::duration took)
{
    static std::mutex mutex;
    static Clock::time_point since = Clock::now();
    static unsigned asked = 0, slow = 0;
    static double total = 0, longest = 0;

    const double ms = std::chrono::duration<double, std::milli>(took).count();
    std::lock_guard lock(mutex);
    asked++;
    slow += ms >= 3;
    total += ms;
    longest = ms > longest ? ms : longest;
    const double seconds = std::chrono::duration<double>(Clock::now() - since).count();
    if (seconds < 10)
        return;
    fprintf(stderr, "[audioask] %.0f s: %u questions, %.1f ms in all, longest %.1f ms, "
                    "%u of 3 ms or more\n", seconds, asked, total, longest, slow);
    since = Clock::now();
    asked = slow = 0;
    total = longest = 0;
}
}   // namespace

PPC_FUNC(sub_827DEB50)
{
    static const bool trace = getenv("CW_AUDIO_ASK_TRACE") != nullptr;
    const bool timed = trace || HitchRecorder::On();
    const auto start = timed ? Clock::now() : Clock::time_point();
    __imp__sub_827DEB50(ctx, base);
    if (timed)
    {
        const auto took = Clock::now() - start;
        if (trace)
            Trace(took);
        if (HitchRecorder::On())
            HitchRecorder::WaitForAudioThread(
                base, std::chrono::duration<double, std::milli>(took).count());
    }
}

PPC_FUNC(sub_827EEDE0)
{
    t_audioSystem = ctx.r3.u32;
    t_loopFrame = ctx.r1.u32 - kLoopFrame;
    __imp__sub_827EEDE0(ctx, base);
    t_loopFrame = 0;
}

// Called only by a wait whose question is already queued and not yet answered.
PPC_FUNC(sub_8279BC68)
{
    const uint32_t outer = t_turnFrame;
    t_turnFrame = On() ? ctx.r1.u32 - kTurnFrame : 0;
    __imp__sub_8279BC68(ctx, base);
    t_turnFrame = outer;
}

PPC_FUNC(sub_827773D0)
{
    if (t_turnFrame && ctx.r1.u32 == t_turnFrame)
    {
        // The turn's 1 ms, cut short once the messages have been read.
        GuestThread::WaitScope counted(GuestThread::kWaitDelay);
        std::unique_lock lock(g_mutex);
        const uint64_t mine = ++g_questions;
        g_asked.notify_one();
        g_answered.wait_for(lock, std::chrono::milliseconds(ctx.r3.u32),
                            [&] { return g_reads >= mine; });
        return;
    }
    if (!t_loopFrame || ctx.r1.u32 != t_loopFrame || !On() || ctx.r3.s32 <= 0)
    {
        __imp__sub_827773D0(ctx, base);
        return;
    }
    const auto until = Clock::now() + std::chrono::milliseconds(ctx.r3.u32);
    const auto asked = [&](std::unique_lock<std::mutex>& lock) {
        GuestThread::WaitScope counted(GuestThread::kWaitDelay);
        return g_asked.wait_until(lock, until, [] { return g_questions != g_reads; });
    };
    std::unique_lock lock(g_mutex);
    while (asked(lock))
    {
        const uint64_t upTo = g_questions;
        lock.unlock();
        PPCContext call = ctx;   // never the loop's registers
        call.r3.u64 = t_audioSystem;
        sub_827DE9B0(call, base);
        lock.lock();
        g_reads = upTo;
        g_answered.notify_all();
    }
}
