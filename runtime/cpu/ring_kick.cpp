// The guest's ring kick, for CW_PUMP_WAKE (gpu/pump_split.cpp).
//
// WHY THIS EXISTS. sub_825B6418 is the D3D driver's ring submit: it writes the indirect
// buffer packets, stores the ring's write pointer at dev+0x2ACC (0x825B6608) and then in
// CP_RB_WPTR, 0x7FC80714 (0x825B6614). That second store is the only one of its register in
// the image, so this one function is every kick there is. The walk naps between looks at the
// ring, and a kick that lands during a nap used to wait the nap out.
//
// Case Zero hooks its copy, sub_828455C0, in a probe file that is not built here (its other
// probes name that game's addresses). The two functions have the same 319 instructions, with
// the same device offsets; only the addresses of globals differ.
#include "ppc_recomp_shared.h"
#include "../gpu/pump_split.h"

extern "C" PPC_FUNC(__imp__sub_825B6418);

PPC_FUNC(sub_825B6418)
{
    __imp__sub_825B6418(ctx, base);
    split::NoteKick();   // the write pointer has moved
}
