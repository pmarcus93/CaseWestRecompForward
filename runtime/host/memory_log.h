// THE MEMORY LINE, `[mem]` in every player's log, one every 10 s.
//
// WHY IT EXISTS. On Case Zero a Steam Deck slowed down after an hour and a half and was well
// again after a restart. The log could not say whether memory had grown, let alone which part
// of it. The renderer passes what only it knows; the rest is read here.
//
// HOW TO READ IT. Over a long session, look for the column that climbs with `process` or `gpu`.
#pragma once

#include <cstddef>
#include <cstdint>

namespace MemoryLog
{

struct GpuMemory
{
    size_t textures = 0;       // held by the texture cache
    double textureMb = 0.0;    // handed out inside the image blocks
    double blockMb = 0.0;      // the blocks themselves
    uint64_t texturesFreed = 0;       // dropped by the texture memory limit so far
    uint64_t texturesFreedBack = 0;   // ...and wanted again, so built a second time
    size_t pipelines = 0;
    double usedMb = -1.0;      // this process, by the driver's count; -1 = not told
    double budgetMb = -1.0;    // what the driver says it can have now
};

// The same numbers for the live panel's Memory tab, with the 512 MB block that stands for the
// console's memory.
struct Memory
{
    bool ready = false;
    GpuMemory gpu;
    double processMb = -1.0, systemFreeMb = -1.0;   // -1 = not told here
    double consoleMb = 0.0, consoleFreeMb = 0.0, consoleLargestMb = 0.0;
};

// True when the next line is due, so the caller gathers its numbers only then. While the live
// panel asks (MemoryNow) that is once a second, and only every tenth is written to the log.
bool Due();
void Write(const GpuMemory& gpu);
void KeepAsked();                 // the live panel's MemoryNow asks for a fresh sample
Memory Last();

}   // namespace MemoryLog
