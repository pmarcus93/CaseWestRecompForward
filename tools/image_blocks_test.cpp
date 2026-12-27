// Test for the free lists of the texture memory blocks (runtime/gpu/image_blocks.h).
//
// Why this exists: two images over the same bytes, or a range given back twice, would show in
// the game as one texture drawn with another's pixels, minutes later and with nothing logged.
//
// It checks alignment, that no two live ranges overlap, that a second or wrong Give is refused
// and changes nothing, that neighbours merge back into one range, that padding is not lost, and
// when an empty block is handed back. Then 400,000 random steps against a plain list of what is
// live. Exit 1 = a check failed.
//
// Build and run:  cmake --build <build dir> --target image_blocks_test && <build dir>/image_blocks_test
#include <cstdio>
#include <random>
#include <vector>

#include "../runtime/gpu/image_blocks.h"

static int g_failed = 0;
static size_t g_checks = 0;
#define CHECK(x)                                                         \
    do                                                                   \
    {                                                                    \
        ++g_checks;                                                      \
        if (!(x) && ++g_failed <= 20)                                    \
            printf("FAIL line %d: %s\n", __LINE__, #x);                  \
    } while (0)

// Ascending, apart from each other, inside the block, and adding up to what is not in use.
static bool Sound(const FreeRanges& f)
{
    uint64_t sum = 0, end = 0;
    for (size_t i = 0; i < f.free.size(); ++i)
    {
        const auto& r = f.free[i];
        if (!r.size || (i && r.at <= end) || r.at + r.size > f.size)
            return false;
        end = r.at + r.size;
        sum += r.size;
    }
    return sum + f.used == f.size;
}

static void Ranges()
{
    FreeRanges f(1000);
    uint64_t a = 0, b = 0, c = 0, d = 0;
    CHECK(f.Take(100, 1, a) && a == 0);
    CHECK(f.Take(100, 256, b) && b == 256);            // 156 bytes of padding in front
    CHECK(f.Take(150, 1, c) && c == 100);              // ...which the next image may use
    CHECK(f.used == 350 && Sound(f));
    CHECK(!f.Take(700, 1, d) && Sound(f));             // does not fit
    CHECK(f.Give(b, 100) && Sound(f));
    CHECK(!f.Give(b, 100) && f.used == 250);           // twice
    CHECK(!f.Give(a, 300) && !f.Give(200, 100));       // partly free
    CHECK(!f.Give(990, 20) && !f.Give(2000, 1) && !f.Give(0, 0));   // outside, and nothing
    CHECK(f.used == 250 && Sound(f));
    CHECK(f.Give(a, 100) && f.free.size() == 2);
    CHECK(f.Give(c, 150) && f.free.size() == 1);       // joins both neighbours
    CHECK(f.used == 0 && f.free[0].at == 0 && f.free[0].size == 1000);
    CHECK(f.Take(1000, 1, a) && f.free.empty() && f.Give(a, 1000) && Sound(f));
}

static void Blocks()
{
    using Pool = ImageBlocks<int>;
    using Given = Pool::Given;
    Pool p(1000);
    int m = 0;
    uint64_t at = 0;
    CHECK(!p.Take(0, 10, 1, m, at));
    p.Add(0, 1, 1000);
    CHECK(p.Take(0, 1000, 1, m, at) && m == 1);
    CHECK(!p.Take(1, 10, 1, m, at));                   // another memory type
    p.Add(0, 2, 1000);
    CHECK(p.Take(0, 10, 1, m, at) && m == 2);
    p.Add(0, 3, 5000);                                 // an image bigger than a block
    CHECK(p.Take(0, 5000, 1, m, at) && m == 3);

    CHECK(p.Give(3, 0, 5000) == Given::BlockEmpty);    // never kept as the spare
    CHECK(p.Give(3, 0, 5000) == Given::Refused);       // its block is gone
    CHECK(p.Give(2, 0, 10) == Given::Kept);            // the one spare
    CHECK(p.Give(2, 0, 10) == Given::Refused);
    CHECK(p.Give(1, 0, 1000) == Given::BlockEmpty);    // a second empty one
    CHECK(p.blocks.size() == 1 && p.blocks[0].mem == 2);
    p.Add(1, 4, 1000);
    CHECK(p.Take(1, 10, 1, m, at) && m == 4);
    CHECK(p.Give(4, 0, 10) == Given::Kept);            // the first spare of its own type
}

static void Random()
{
    struct Live { int mem; uint64_t at, bytes; };
    std::mt19937_64 rng(1);
    ImageBlocks<int> p(1 << 16);
    std::vector<Live> live;
    int nextMem = 1;
    for (int step = 0; step < 400000; ++step)
    {
        // Filling and draining in turn, so blocks run empty as well as full.
        const bool take = live.empty() || rng() % 100 < (step / 5000 % 2 ? 40u : 60u);
        if (take)
        {
            const uint64_t bytes = 1 + rng() % 6000, align = uint64_t(1) << rng() % 12;
            Live n{ 0, 0, bytes };
            if (!p.Take(0, bytes, align, n.mem, n.at))
            {
                p.Add(0, nextMem++, p.blockBytes);
                CHECK(p.Take(0, bytes, align, n.mem, n.at));
            }
            CHECK(n.at % align == 0 && n.at + bytes <= p.blockBytes);
            bool apart = true;
            for (const Live& o : live)
                apart &= o.mem != n.mem || n.at + bytes <= o.at || o.at + o.bytes <= n.at;
            CHECK(apart);
            live.push_back(n);
        }
        else
        {
            const size_t i = rng() % live.size();
            const Live o = live[i];
            live[i] = live.back();
            live.pop_back();
            CHECK(p.Give(o.mem, o.at, o.bytes) != ImageBlocks<int>::Given::Refused);
            CHECK(p.Give(o.mem, o.at, o.bytes) == ImageBlocks<int>::Given::Refused);
        }
        int empty = 0;
        uint64_t used = 0, want = 0;
        bool sound = true;
        for (const auto& b : p.blocks)
        {
            sound &= Sound(b.ranges);
            empty += !b.ranges.used;
            used += b.ranges.used;
        }
        for (const Live& o : live)
            want += o.bytes;
        CHECK(sound && empty <= 1 && used == want);
    }
    while (!live.empty())
    {
        CHECK(p.Give(live.back().mem, live.back().at, live.back().bytes) !=
              ImageBlocks<int>::Given::Refused);
        live.pop_back();
    }
    CHECK(p.blocks.size() == 1 && p.blocks[0].ranges.free.size() == 1);
}

int main()
{
    Ranges();
    Blocks();
    Random();
    printf("image_blocks_test: %zu checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
