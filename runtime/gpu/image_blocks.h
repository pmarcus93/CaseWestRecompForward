// The books of the shared memory blocks that texture images live in: which bytes of each
// block are free. The renderer (CreateImage, ReleasePooledMemory) makes the Vulkan calls and
// holds the lock; nothing here knows Vulkan, so tools/image_blocks_test.cpp can check it alone.
//
// WHY IT EXISTS. The blocks used to be filled from front to back and never given back, on the
// argument that a texture image lives as long as the process. Then full texture tables started
// to recycle images, and the texture memory limit frees them all the time. A range given back
// twice, or handed out while an image still uses it, would show as one texture drawn with
// another's pixels, so Give refuses a range that is not in use instead of trusting its caller.
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <vector>

struct FreeRanges
{
    struct Range { uint64_t at, size; };
    std::vector<Range> free;    // ascending, never touching each other
    uint64_t size = 0;
    uint64_t used = 0;          // bytes held by images now

    explicit FreeRanges(uint64_t bytes) : free{ { 0, bytes } }, size(bytes) {}

    // First fit. The padding in front of an aligned image stays in the list.
    bool Take(uint64_t bytes, uint64_t align, uint64_t& at)
    {
        for (size_t i = 0; i < free.size(); ++i)
        {
            const Range r = free[i];
            const uint64_t start = (r.at + align - 1) / align * align;
            const uint64_t pad = start - r.at;
            if (pad + bytes > r.size)
                continue;
            const uint64_t tail = r.size - pad - bytes;
            if (pad && tail)
            {
                free[i].size = pad;
                free.insert(free.begin() + i + 1, Range{ start + bytes, tail });
            }
            else if (pad)
                free[i].size = pad;
            else if (tail)
                free[i] = Range{ start + bytes, tail };
            else
                free.erase(free.begin() + i);
            used += bytes;
            at = start;
            return true;
        }
        return false;
    }

    // False, and nothing changes, when any part of the range is outside the block or free.
    bool Give(uint64_t at, uint64_t bytes)
    {
        if (!bytes || at > size || bytes > size - at)
            return false;
        auto next = std::lower_bound(free.begin(), free.end(), at,
                                     [](const Range& r, uint64_t a) { return r.at < a; });
        const auto prev = next != free.begin() ? std::prev(next) : free.end();
        if ((next != free.end() && at + bytes > next->at) ||
            (prev != free.end() && prev->at + prev->size > at))
            return false;
        used -= bytes;
        const bool joinsNext = next != free.end() && at + bytes == next->at;
        const bool joinsPrev = prev != free.end() && prev->at + prev->size == at;
        if (joinsPrev && joinsNext)
        {
            prev->size += bytes + next->size;
            free.erase(next);
        }
        else if (joinsPrev)
            prev->size += bytes;
        else if (joinsNext)
        {
            next->at = at;
            next->size += bytes;
        }
        else
            free.insert(next, Range{ at, bytes });
        return true;
    }
};

// `Mem` is the block's handle: VkDeviceMemory in the renderer, a number in the test.
template <class Mem>
struct ImageBlocks
{
    struct Block
    {
        uint32_t typeIndex;
        Mem mem;
        FreeRanges ranges;
    };
    std::vector<Block> blocks;
    uint64_t blockBytes;        // the usual size; an image bigger than it gets its own block

    explicit ImageBlocks(uint64_t bytes) : blockBytes(bytes) {}

    bool Take(uint32_t typeIndex, uint64_t bytes, uint64_t align, Mem& mem, uint64_t& at)
    {
        for (Block& b : blocks)
            if (b.typeIndex == typeIndex && b.ranges.Take(bytes, align, at))
            {
                mem = b.mem;
                return true;
            }
        return false;
    }

    void Add(uint32_t typeIndex, Mem mem, uint64_t bytes)
    {
        blocks.push_back({ typeIndex, mem, FreeRanges(bytes) });
    }

    enum class Given
    {
        Kept,       // the block stays
        BlockEmpty, // the block is out of the books: the caller frees `mem`
        Refused,    // not a range in use: nothing changed
    };
    // One empty block of a kind is kept, so that textures coming and going at a block's edge
    // do not allocate a new one each time.
    Given Give(Mem mem, uint64_t at, uint64_t bytes)
    {
        const auto b = std::find_if(blocks.begin(), blocks.end(),
                                    [&](const Block& x) { return x.mem == mem; });
        if (b == blocks.end() || !b->ranges.Give(at, bytes))
            return Given::Refused;
        if (b->ranges.used)
            return Given::Kept;
        const bool spare = std::any_of(blocks.begin(), blocks.end(), [&](const Block& x) {
            return &x != &*b && !x.ranges.used && x.typeIndex == b->typeIndex;
        });
        if (!spare && b->ranges.size == blockBytes)
            return Given::Kept;
        blocks.erase(b);
        return Given::BlockEmpty;
    }
};
