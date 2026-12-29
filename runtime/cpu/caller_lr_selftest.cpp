// Behavioural self-test for XenonRecomp patch 0018's caller-LR tracking
// (CW_CALLER_LR_SELFTEST=1).
//
// WHY THIS EXISTS
// ---------------
// skip_lr removed the per-call LR store; the behavioural hooks that use caller LR as
// their call-site discriminator are now gated on a value the recompiler writes only
// for the addresses in config/caller_lr.toml (plus tail-branch closure and bctrl).
// The generated-code check (tools/verify_caller_lr.py) proves the stores are emitted;
// this test drives the real hook and host-trampoline paths with controlled contexts
// so a wrong gate, a stale value or a host-call leak fails loudly. Run with
//   CW_CALLER_LR_SELFTEST=1 [CW_XLIVE_COOP=1]
// (CW_XLIVE_COOP enables the XamGetSystemVersion positive check; without it the
// session wrapper branch must still return 0, as it does on an ordinary offline boot).
//
// Covers: XamGetSystemVersion's wrapper range and the host GuestCall stale-LR clear.
// The zombie-heap (sub_82792530 / sub_82790278) and camera-FOV (sub_8246D1A0) readers
// are exercised by the live boot/route logs and their generated call sites by
// tools/verify_caller_lr.py; they need real guest objects to call safely.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "ppc_recomp_shared.h"
#include "caller_lr.h"
#include "../kernel/heap.h"
#include "../kernel/memory.h"
#include "../kernel/xlive_session.h"

// native_kbm.cpp's host-initiated guest call trampoline (test-only entry point).
bool NativeKbm_GuestCallForSelfTest(PPCContext& ctx, uint8_t* base, uint32_t fnAddr);

void CallerLr_SelfTest()
{
    const char* on = std::getenv("CW_CALLER_LR_SELFTEST");
    if (!on || !*on || *on == '0')
        return;

    bool ok = true;
    auto check = [&](bool cond, const char* what) {
        if (!cond)
        {
            ok = false;
            fprintf(stderr, "[caller-lr-test] FAIL: %s\n", what);
        }
    };

    // 1. XamGetSystemVersion: only the two session wrapper ranges hear the version.
    {
        if (!XliveSession_Enabled())
        {
            const char* coop = std::getenv("CW_XLIVE_COOP");
            if (coop && coop[0] == '1')
                XliveSession_Start();
        }
        PPCContext ctx{};
        ctx.lr = 0x82606798u;   // sub_82606770..sub_826068A0 (session details wrapper)
        __imp__XamGetSystemVersion(ctx, g_memory.base);
        const uint32_t insideDetails = ctx.r3.u32;

        ctx = PPCContext{};
        ctx.lr = 0x82606D5Cu;   // sub_82606D30..sub_82606E28 (session migrate wrapper)
        __imp__XamGetSystemVersion(ctx, g_memory.base);
        const uint32_t insideMigrate = ctx.r3.u32;

        ctx = PPCContext{};
        ctx.lr = 0x825AA84Cu;   // one of the other direct call sites
        __imp__XamGetSystemVersion(ctx, g_memory.base);
        const uint32_t outside = ctx.r3.u32;

        if (XliveSession_Enabled())
        {
            check(insideDetails == 0x200CE900u,
                  "XamGetSystemVersion returns the session version in sub_82606770");
            check(insideMigrate == 0x200CE900u,
                  "XamGetSystemVersion returns the session version in sub_82606D30");
        }
        else
        {
            fprintf(stderr, "[caller-lr-test] note: CW_XLIVE_COOP is not set; "
                            "XamGetSystemVersion positive check skipped\n");
            check(insideDetails == 0 && insideMigrate == 0,
                  "XamGetSystemVersion returns 0 inside the session wrappers offline");
        }
        check(outside == 0, "XamGetSystemVersion returns 0 outside the session wrappers");
    }

    // 2. A host-initiated guest call has no guest return address and must clear the
    //    tracked LR so a behavioural hook cannot see a stale value from an earlier
    //    tracked or indirect call. sub_82833530 is a leaf integer-to-double helper;
    //    only r1 is dereferenced (-8(r1)), so it is safe with a scratch stack.
    {
        uint8_t* host = static_cast<uint8_t*>(g_heap.Alloc(0x4000));
        if (!host)
        {
            check(false, "scratch heap for GuestCall stale-LR check");
        }
        else
        {
            std::memset(host, 0, 0x4000);
            const uint32_t va = g_memory.MapVirtual(host);
            PPCContext ctx{};
            ctx.r1.u64 = va + 0x3000;
            ctx.r3.u64 = 12345;
            ctx.lr = 0x82588994u;   // a plausible stale tracked return address
            const bool called = NativeKbm_GuestCallForSelfTest(ctx, g_memory.base, 0x82833530u);
            check(called, "GuestCall reaches a real guest function");
#if defined(PPC_CONFIG_SKIP_LR) && defined(PPC_CONFIG_CALLER_LR)
            check(ctx.lr == 0, "GuestCall clears the tracked caller LR");
#else
            check(ctx.lr == 0x82588994u, "GuestCall leaves LR alone when skip_lr is off");
#endif
            g_heap.Free(host);
        }
    }

    if (ok)
        fprintf(stderr, "[caller-lr-test] OK: tracked caller identity holds "
                        "(XamGetSystemVersion wrappers, GuestCall stale-LR clear)\n");
    else
    {
        fprintf(stderr, "[caller-lr-test] FAILED\n");
        std::exit(1);
    }
}
