// Which cinematic is running, and whether the title is in the game (cinematic_state.h).
//
// The idea is Case Zero's Cinematic_InGameExclusive (its cpu/speedrun_block.cpp, 5f954e1). This
// port has no speedrun block, and EVERY ADDRESS AND OFFSET BELOW WAS READ FROM THIS IMAGE. A wrong
// one is silent: it reads as "no cutscene" for ever. So each names the instruction that states it.
//
//   THE TOP-LEVEL STATE. sub_824AC8C8 is the title's own accessor (tools/shape_match.py: the only
//   1.000 match of Case Zero's sub_824B57C8):
//       lwz r9,0x3020(0x82AF0000)      the game manager
//       lwz r9,0x24(r9)                the current state's name id
//       r10 = 0x82A75254, 11 words     returns the index of the word equal to it
//   sub_829AA3F8 (unique 1.000 match of sub_829A21C0) fills that table at boot. The strings it
//   interns, read from this image, are in kFlow order from slot 1: Startup, LegalScreen, BCGIntro,
//   FrontEnd, FEToGame, Loading, InGame, InGameTut1, FEToGameShow, GameShow.
//
//   THE RUNNING CINEMATIC. sub_82491868 (unique 1.000 match of sub_8248F728), every frame:
//       lwz r11,0x3DE0(0x82A70000) ; lwz r11,0x2C(r11) ; lwz r3,8(r11)    the cinematic manager
//       lwz r11,0x1830(r3)             the running cinematic; the manager is updated if it is not 0
//   Case Zero has it at +0x1570: the manager is larger here, which the shape match cannot show.
//   The image stores to +0x1830 in four places: 0x824799E4 (a cinematic starts) and 0x82479EA0,
//   0x8247B634 and 0x8247BCC0, which all store 0.
//
//   EXCLUSIVE. The manager's update, sub_8247A690, picks its debug text by
//       lbz r11,0x1C(cinematic)        not 0: "Exclusive Cinematic" (0x820606F8), 0: "Non-Exclusive"
#include "cinematic_state.h"

#include <cstring>

#include "ppc_recomp_shared.h"

namespace
{
constexpr uint32_t kGameManagerPtr = 0x82AF3020;
constexpr uint32_t kFlowTable = 0x82A75254;
constexpr int kFlowSlots = 11;
constexpr int kFrontEnd = 4, kInGame = 7, kInGameTut1 = 8, kGameShow = 10;
constexpr uint32_t kCineRootPtr = 0x82A73DE0;
constexpr uint32_t kCineRunning = 0x1830;
constexpr uint32_t kCineExclusive = 0x1C;

uint32_t Read32(const uint8_t* base, uint32_t va)
{
    uint32_t v;
    memcpy(&v, base + va, 4);
    return __builtin_bswap32(v);
}

// The pointer at `va`, or 0 when it does not leave room for `need` bytes. All 4 GB are mapped, so a
// stale pointer cannot fault: at worst one frame gets the wrong answer.
uint32_t Deref(const uint8_t* base, uint32_t va, uint32_t need)
{
    const uint32_t p = Read32(base, va);
    return p >= 0x10000u && uint64_t(p) + need < uint64_t(PPC_MEMORY_SIZE) ? p : 0;
}
}   // namespace

CinematicState Cinematic_Read(const uint8_t* base)
{
    CinematicState s;
    if (!base)
        return s;
    const uint32_t manager = Deref(base, kGameManagerPtr, 0x28);
    const uint32_t id = manager ? Read32(base, manager + 0x24) : 0;
    for (int i = 1; id && i < kFlowSlots; ++i)
        if (Read32(base, kFlowTable + i * 4) == id)
            s.flow = i;
    const uint32_t root = Deref(base, kCineRootPtr, 0x30);
    const uint32_t owner = root ? Deref(base, root + 0x2C, 0x0C) : 0;
    const uint32_t cinematics = owner ? Deref(base, owner + 8, kCineRunning + 4) : 0;
    s.running = cinematics ? Deref(base, cinematics + kCineRunning, kCineExclusive + 1) : 0;
    s.exclusive = s.running && base[s.running + kCineExclusive] != 0;
    return s;
}

bool Cinematic_InGameExclusive(const CinematicState& s)
{
    return s.exclusive && (s.flow == kInGame || s.flow == kInGameTut1 || s.flow == kGameShow);
}

bool Cinematic_FrontEndExclusive(const CinematicState& s)
{
    return s.exclusive && s.flow == kFrontEnd;
}
