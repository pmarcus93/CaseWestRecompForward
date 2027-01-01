#pragma once
// Is a full cutscene playing in the game right now? Read straight from the guest, without a hook.
// The renderer asks once a frame, to frame cutscenes at 16:9 on a wide screen.
#include <cstdint>

struct CinematicState
{
    int flow = -1;              // the title's top-level state, its own index; -1 = unknown
    uint32_t running = 0;       // guest address of the running cinematic, 0 = none
    bool exclusive = false;     // it is a full cutscene with its own camera
};
CinematicState Cinematic_Read(const uint8_t* base);

// An EXCLUSIVE cinematic IN THE GAME. The state matters: the main menu's moving backdrop is an
// exclusive cinematic too (state FrontEnd), and a menu is never shown between black bars.
bool Cinematic_InGameExclusive(const CinematicState& s);

// That backdrop. Its camera is authored for 16:9 as a cutscene's is, so it is framed the same way.
bool Cinematic_FrontEndExclusive(const CinematicState& s);
