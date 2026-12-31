// The heap log (runtime/cpu/heap_watch.cpp) against invented heaps: a table of sizes and names in
// a stand-in for the image, and stand-ins for the title's allocator, queries and lock.
//
// Checks: a failed allocation gives one line with the right numbers, at most six for each heap,
// and moves no register of the title. A streamed texture that found no room is logged too. With CW_HEAP_WATCH=1 it also checks which heaps are logged
// and when; without it, that nothing is measured. Run it both ways. Exit 1 = a check failed.
#include "ppc_recomp_shared.h"
#include "../runtime/cpu/live_values.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

PPC_FUNC(sub_82791878);
PPC_FUNC(sub_8278ED00);
PPC_FUNC(sub_8276A9F8);

static constexpr uint32_t kImage = 0x82000000, kStack = 0x82900000;
static constexpr uint32_t kSizes = 0x82A88180, kNames = 0x82A055A0, kLock = 0x82AA1B90;
static const char* const kLog = "heap_watch_test.log";

static uint32_t g_free[128], g_largest[128];
static int g_lock = 0, g_unlocked = 0, g_badArguments = 0, g_queries = 0, g_allocations = 0, g_reports = 0;
static int g_told = 0;             // allocations the live panel's values heard of
static uint32_t g_made = 1;        // what the title's texture call answers; 0 = no room
static int g_failed = 0;

static void Check(bool ok, const char* what)
{
    printf("%s: %s\n", ok ? "ok" : "FAILED", what);
    g_failed += !ok;
}

// ---- The title's functions ----

static void Query(PPCContext& ctx, uint32_t answer)
{
    ++g_queries;
    g_unlocked += g_lock == 0;
    g_badArguments += ctx.r1.u32 >= kStack;
    ctx.r3.u64 = answer;
    ctx.r4.u64 = ctx.r11.u64 = ctx.r31.u64 = 0xBAD;
}
extern "C" PPC_FUNC(__imp__sub_82788FE0) { Query(ctx, g_free[ctx.r3.u32]); }
extern "C" PPC_FUNC(__imp__sub_82788F28)
{
    g_badArguments += ctx.r4.u32 != 16;
    Query(ctx, g_largest[ctx.r3.u32]);
}
extern "C" PPC_FUNC(__imp__sub_8285B3E0) { ++g_lock; g_badArguments += ctx.r3.u32 != kLock; }
extern "C" PPC_FUNC(__imp__sub_827772E8) { --g_lock; g_badArguments += ctx.r3.u32 != kLock; }

static bool Untouched(const PPCContext& ctx)
{
    return ctx.r1.u32 == kStack && ctx.r11.u32 == 11 && ctx.r31.u32 == 31;
}
extern "C" PPC_FUNC(__imp__sub_8278ED00)
{
    ++g_reports;
    g_badArguments += !Untouched(ctx) || ctx.r3.u32 != 5000 || ctx.r4.u32 >= 128;
}
extern "C" PPC_FUNC(__imp__sub_82791878)
{
    ++g_allocations;
    g_badArguments += !Untouched(ctx) || ctx.r3.u32 != 64 || ctx.r4.u32 != 2 || ctx.r5.u32 != 1;
    ctx.r3.u64 = 0x40002000;
}
extern "C" PPC_FUNC(__imp__sub_821D58A8)   // the heap for streamed textures
{
    g_badArguments += ctx.r3.u32 != 3;
    ctx.r3.u64 = 7;
}
extern "C" PPC_FUNC(__imp__sub_8276A9F8) { ctx.r3.u64 = g_made; }

// Our side: what the live panel is told of each allocation.
void LiveValues_Allocated(uint32_t block, uint32_t size)
{
    ++g_told;
    g_badArguments += block != 0x40002000 || size != 64;
}

// ---- The test ----

static PPCContext Registers()
{
    PPCContext ctx{};
    ctx.r1.u64 = kStack;
    ctx.r11.u64 = 11;
    ctx.r31.u64 = 31;
    return ctx;
}

static void Fail(uint8_t* base, uint32_t heap)
{
    PPCContext ctx = Registers();
    ctx.r3.u64 = 5000;
    ctx.r4.u64 = heap;
    sub_8278ED00(ctx, base);
}

static void Allocate(uint8_t* base)
{
    PPCContext ctx = Registers();
    ctx.r3.u64 = 64;
    ctx.r4.u64 = 2;
    ctx.r5.u64 = 1;
    sub_82791878(ctx, base);
}

static void SetHeap(uint8_t* base, uint32_t heap, uint32_t size, uint32_t name, uint32_t free,
                    uint32_t largest)
{
    PPC_STORE_U32(kSizes + heap * 4, size);
    PPC_STORE_U32(kNames + heap * 4, name);
    g_free[heap] = free;
    g_largest[heap] = largest;
}

// The lines logged since the last call.
static std::vector<std::string> NewLines()
{
    static long at = 0;
    fflush(stderr);
    std::vector<std::string> lines;
    FILE* f = fopen(kLog, "r");
    if (!f)
        return lines;
    fseek(f, at, SEEK_SET);
    char line[512];
    while (fgets(line, sizeof line, f))
        lines.push_back(line);
    at = ftell(f);
    fclose(f);
    return lines;
}

static bool Has(const std::string& line, const char* text)
{
    return line.find(text) != std::string::npos;
}

int main()
{
    if (!freopen(kLog, "w", stderr))
        return 2;
    const char* e = getenv("CW_HEAP_WATCH");
    const bool watch = e && *e && *e != '0';

    std::vector<uint8_t> image(0xB40000);
    uint8_t* const base = image.data() - kImage;
    const uint32_t first = kImage + 0x100, second = kImage + 0x200, madeAtRunTime = 0x40001000;
    strcpy(reinterpret_cast<char*>(base + first), "First heap");
    strcpy(reinterpret_cast<char*>(base + second), "Second heap");
    SetHeap(base, 1, 100000, first, 9000, 4000);
    SetHeap(base, 7, 200000, second, 50000, 40000);

    // A failed allocation.
    Fail(base, 1);
    auto lines = NewLines();
    Check(lines.size() == 1 && Has(lines[0], "[gameheap] out of memory: heap 1 \"First heap\" (size "
                                             "100000): asked 5000 bytes, free 9000, largest free 4000"),
          "a failed allocation is logged with its numbers");
    for (int i = 0; i < 20; ++i)
        Fail(base, 1);
    Check(NewLines().size() == 5, "at most six lines for one heap");
    Fail(base, 7);
    lines = NewLines();
    Check(lines.size() == 1 && Has(lines[0], "heap 7 \"Second heap\""),
          "a noisy heap does not hide another");
    SetHeap(base, 9, 1000, madeAtRunTime, 0, 0);
    Fail(base, 9);
    lines = NewLines();
    Check(lines.size() == 1 && Has(lines[0], "heap 9 \"?\""), "a name outside the image is not read");
    SetHeap(base, 9, 0, 0, 0, 0);
    Check(g_reports == 23, "the title's own report always runs");

    // A streamed texture. The bytes it needs are read from where r8 points.
    const auto texture = [&](uint32_t made) {
        PPCContext ctx = Registers();
        ctx.r8.u64 = kImage + 0x300;
        PPC_STORE_U32(kImage + 0x300, 70000);
        g_made = made;
        ++g_lock;   // its one query is a single call, which in the title takes the lock itself
        sub_8276A9F8(ctx, base);
        --g_lock;
    };
    texture(1);
    Check(NewLines().empty(), "a texture that was made is not logged");
    texture(0);
    lines = NewLines();
    Check(lines.size() == 1 && Has(lines[0], "a texture was left out: heap 7 \"Second heap\" has no "
                                             "piece of 70000 bytes (largest free 40000)"),
          "a texture that found no room is logged with its numbers");

    // The watch.
    const int queries = g_queries;
    const auto second1 = std::chrono::milliseconds(1050);
    Allocate(base);
    lines = NewLines();
    if (!watch)
    {
        std::this_thread::sleep_for(second1);
        Allocate(base);
        Check(lines.empty() && NewLines().empty() && g_queries == queries,
              "without CW_HEAP_WATCH nothing is measured");
    }
    else
    {
        Check(lines.size() == 2 && Has(lines[0], "heap 1 \"First heap\": size 100000, free 9000, "
                                                 "largest free 4000 (first)")
                  && Has(lines[1], "heap 7 \"Second heap\": size 200000") && Has(lines[1], "(first)"),
              "the first look logs every heap there is");
        SetHeap(base, 1, 100000, first, 3000, 2000);
        for (int i = 0; i < 1000; ++i)
            Allocate(base);
        Check(NewLines().empty(), "not measured again within the second");
        std::this_thread::sleep_for(second1);
        Allocate(base);
        lines = NewLines();
        Check(lines.size() == 1 && Has(lines[0], "heap 1 \"First heap\": size 100000, free 3000, "
                                                 "largest free 2000\n"), "a new low is logged");
        g_largest[1] = 1500;    // less than 1% of the heap lower
        g_largest[7] = 60000;   // more than before
        std::this_thread::sleep_for(second1);
        Allocate(base);
        Check(NewLines().empty(), "a small step and a gain are not logged");
        SetHeap(base, 7, 300000, first, 90000, 80000);
        std::this_thread::sleep_for(second1);
        Allocate(base);
        lines = NewLines();
        Check(lines.size() == 1 && Has(lines[0], "heap 7 \"First heap\": size 300000")
                  && Has(lines[0], "(first)"), "another heap under a used number starts again");
    }
    Check(g_lock == 0 && g_unlocked == 0, "the numbers are read under the lock, and it is released");
    Check(g_told == g_allocations, "the live panel hears of every allocation");
    Check(g_badArguments == 0 && g_allocations > 0, "the title's calls get the title's registers");
    printf(g_failed ? "%d checks FAILED\n" : "all checks passed\n", g_failed);
    fclose(stderr);
    remove(kLog);
    return g_failed ? 1 : 0;
}
