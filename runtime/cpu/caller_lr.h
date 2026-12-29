// Caller identity for diagnostics under XenonRecomp's skip_lr.
//
// WHY THIS EXISTS
// ---------------
// With skip_lr the recompiled code no longer writes ctx.lr on every guest call. A few
// behavioural hooks identify their call site by LR; XenonRecomp patch 0018 keeps that
// exact by writing ctx.lr only for the targets in config/caller_lr.toml (plus their
// tail-call closure) and for every indirect call (bctrl). Every other port hook that
// used to print ctx.lr is a diagnostic: under skip_lr its ctx.lr holds whatever the
// last tracked/indirect call left there, so printing it as the caller would be a stale
// address presented as truth (gotcha 13/50).
//
// These macros make the two worlds explicit. Under PPC_CONFIG_SKIP_LR a diagnostic
// prints "n/a" and any value-only use gets 0 (so a gate such as `lr == 0x...` cannot
// match a stale tracked address); otherwise they format the real value exactly as
// before. Behavioural hooks that need the value use ctx.lr directly and are listed in
// config/caller_lr.toml. Guest stack saved-LR walks (mflr/mtlr are also suppressed by
// skip_lr) are handled in cpu/crash_report.cpp for the same reason.
#pragma once

#include <cstdint>
#include <cstdio>

#include <ppc_config.h>

namespace cw_caller_lr
{
inline const char* Hex(uint32_t lr)
{
    static thread_local char ring[8][9];
    static thread_local unsigned next = 0;
    char* b = ring[next++ & 7];
    std::snprintf(b, 9, "%08X", lr);
    return b;
}
} // namespace cw_caller_lr

#ifdef PPC_CONFIG_SKIP_LR
#define CW_CALLER_LR_AVAILABLE 0
#define CW_CALLER_LR_VALUE(ctx) 0u
#define CW_CALLER_LR_PTR_VALUE(ptr) 0u
#define CW_CALLER_LR_TEXT(ctx) "n/a"
#define CW_CALLER_LR_PTR_TEXT(ptr) "n/a"
#define CW_CALLER_LR_TEXT_VALUE(value) "n/a"
// A host-initiated guest call (GuestCall / callback / APC / timer / thread entry) has
// no guest return address. Clear the tracked channel so it cannot present a stale
// tracked caller to a behavioural hook; old code exposed whatever ctx.lr last held,
// which no hook could rely on as a call site.
#if defined(PPC_CONFIG_CALLER_LR)
#define CW_RESET_CALLER_LR(ctx) ((ctx).lr = 0)
#else
#define CW_RESET_CALLER_LR(ctx) ((void)0)
#endif
#else
#define CW_CALLER_LR_AVAILABLE 1
#define CW_CALLER_LR_VALUE(ctx) uint32_t((ctx).lr)
#define CW_CALLER_LR_PTR_VALUE(ptr) uint32_t((ptr) ? (ptr)->lr : 0)
#define CW_CALLER_LR_TEXT(ctx) cw_caller_lr::Hex(uint32_t((ctx).lr))
#define CW_CALLER_LR_PTR_TEXT(ptr) cw_caller_lr::Hex(uint32_t((ptr) ? (ptr)->lr : 0))
#define CW_CALLER_LR_TEXT_VALUE(value) cw_caller_lr::Hex(uint32_t(value))
#define CW_RESET_CALLER_LR(ctx) ((void)0)
#endif
