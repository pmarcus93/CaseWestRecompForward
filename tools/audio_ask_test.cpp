// The faster answer from the title's audio thread (runtime/cpu/audio_ask.cpp), against a small
// model of the title's own functions: a loop that reads messages, updates and sleeps out a 10 ms
// tick, and a thread that asks and looks for the answer once a millisecond. The model keeps the
// frame sizes of the real functions, by which audio_ask.cpp knows its two sleeps.
//
// Checks: questions in a row are answered at once, the ticks keep their distance, and messages
// are never read during an update. Exit 1 = a check failed. With CW_AUDIO_ASK_FAST=0 it checks
// the title's own behaviour instead, so run it both ways.
#include "ppc_recomp_shared.h"

#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <thread>

#include "guest_thread.h"
#include "hitch_recorder.h"

extern "C" PPC_FUNC(__imp__sub_827773D0);
PPC_FUNC(sub_827DEB50);
PPC_FUNC(sub_827EEDE0);
PPC_FUNC(sub_8279BC68);
PPC_FUNC(sub_827773D0);

GuestThread::WaitScope::WaitScope(WaitKind k) : kind(k), t0(0) {}
GuestThread::WaitScope::~WaitScope() {}

// The timing log, off: with it on, audio_ask.cpp only adds a report of how long each wait took.
bool HitchRecorder::On() { return false; }
void HitchRecorder::WaitForAudioThread(const uint8_t*, double) {}

using Clock = std::chrono::steady_clock;

static constexpr uint32_t kSystem = 0x1234;
static std::atomic<int> g_asked{ 0 }, g_answered{ 0 };
static std::atomic<bool> g_run{ true }, g_updating{ false };
static std::atomic<int> g_ticks{ 0 }, g_readsInUpdate{ 0 }, g_wrongSystem{ 0 }, g_lostRegisters{ 0 };

static double Ms(Clock::time_point from)
{
    return std::chrono::duration<double, std::milli>(Clock::now() - from).count();
}

static void Sleep(PPCContext& ctx, uint8_t* base, uint32_t ms)
{
    ctx.r3.u64 = ms;
    ctx.r4.u64 = 0;
    sub_827773D0(ctx, base);
}

// ---- The title's functions, as the image has them in outline ----

extern "C" PPC_FUNC(__imp__sub_827773D0)
{
    std::this_thread::sleep_for(std::chrono::milliseconds(ctx.r3.u32));
}

PPC_FUNC(sub_827DE9B0)   // read the messages
{
    g_wrongSystem += ctx.r3.u32 != kSystem;
    g_readsInUpdate += g_updating;
    g_answered = g_asked.load();
    ctx.r31.u64 = 0xBAD;
}

extern "C" PPC_FUNC(__imp__sub_827EEDE0)   // the loop
{
    ctx.r1.u32 -= 0xA0;
    ctx.r31.u64 = kSystem;
    while (g_run)
    {
        const auto start = Clock::now();
        PPCContext call = ctx;
        call.r3.u64 = kSystem;
        sub_827DE9B0(call, base);
        // The update. Now and then it sleeps too, in a frame of its own.
        if (++g_ticks % 7 == 0)
        {
            g_updating = true;
            call = ctx;
            call.r1.u32 -= 0x70;
            Sleep(call, base, 3);
            g_updating = false;
        }
        const double left = 10 - Ms(start);
        Sleep(ctx, base, left > 0 ? uint32_t(left + 0.5) : 0);
        g_lostRegisters += ctx.r31.u32 != kSystem;
    }
    ctx.r1.u32 += 0xA0;
}

extern "C" PPC_FUNC(__imp__sub_8279BC68)   // one turn of the wait
{
    ctx.r1.u32 -= 0x60;
    Sleep(ctx, base, 1);
    ctx.r1.u32 += 0x60;
}

extern "C" PPC_FUNC(__imp__sub_827DEB50)   // ask, and wait
{
    const int mine = ++g_asked;
    while (g_answered < mine)
        sub_8279BC68(ctx, base);
}

int main()
{
    const char* e = getenv("CW_AUDIO_ASK_FAST");
    const bool fast = !e || atoi(e) != 0;
    int failed = 0;
    const auto check = [&](bool ok, const char* what) {
        printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
        failed += !ok;
    };

    std::thread audio([] {
        PPCContext ctx{};
        ctx.r1.u32 = 0x40010000;
        ctx.r3.u64 = kSystem;
        sub_827EEDE0(ctx, nullptr);
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(100));

    PPCContext ctx{};
    ctx.r1.u32 = 0x50010000;
    const int ticks0 = g_ticks;
    const auto start = Clock::now();
    constexpr int kQuestions = 100;
    for (int i = 0; i < kQuestions; i++)
        sub_827DEB50(ctx, nullptr);
    const double asked = Ms(start);
    // Then one at a time for the rest of a second, so that some come during an update.
    while (Ms(start) < 1000)
    {
        std::this_thread::sleep_for(std::chrono::milliseconds(1));
        sub_827DEB50(ctx, nullptr);
    }
    const double ticksPerSecond = (g_ticks - ticks0) * 1000.0 / Ms(start);
    g_run = false;
    audio.join();

    printf("%d questions in a row: %.1f ms. %.0f ticks a second\n", kQuestions, asked,
           ticksPerSecond);
    if (fast)
        check(asked < 200, "questions in a row do not wait for a tick each");
    else
        check(asked > 500, "without the change each question waits for a tick");
    check(ticksPerSecond > 50 && ticksPerSecond < 110, "the ticks stay about 10 ms apart");
    check(g_readsInUpdate == 0, "no message is read during an update");
    check(g_wrongSystem == 0, "the read gets the audio system");
    check(g_lostRegisters == 0, "the loop keeps its registers");
    printf("%s\n", failed ? "FAILED" : "all passed");
    return failed != 0;
}
