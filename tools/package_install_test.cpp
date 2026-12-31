// Checks runtime/host/package_install.cpp: which file the launcher takes as the game, and
// what a copy leaves behind when it does not finish.
//
// WHY THIS EXISTS. Both halves fail silently in a player's hands: another game's package
// used to be accepted and unpacked, and half a copy was found on the next start as if it
// were whole. The packages here are made up, so no game data is needed: most are only a
// header and a size, and one holds a small container with one file, which the real unpack
// (host/stfs_extract.cpp) reads whole and cut short.
//
// Build: the CMake target package_install_test. Exit 1 if any prediction failed.
// Under Wine set LC_ALL=C.UTF-8. In the C locale Wine cannot make the folder with a name in
// other alphabets, and the test ends there with exit 3.

#include "package_install.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

namespace fs = std::filesystem;
using namespace PackageInstall;

static int g_fail = 0;
static void Check(bool ok, const char* what)
{
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what);
    g_fail += !ok;
}

static fs::path Make(const fs::path& p, const char* magic, uint32_t title, uint32_t type,
                     size_t size = 9u << 20)
{
    fs::create_directories(p.parent_path());
    std::vector<char> b(size, 7);
    for (int i = 0; i < 4; ++i)
    {
        b[size_t(i)] = magic[i];
        b[size_t(0x360 + i)] = char(title >> (24 - 8 * i));
        b[size_t(0x344 + i)] = char(type >> (24 - 8 * i));
    }
    std::ofstream(p, std::ios::binary).write(b.data(), std::streamsize(size));
    return p;
}

// Gives a made-up package the smallest container the unpack reads: a header of one 4 KB
// block, one hash table, one directory block, and default.xex in three data blocks. Its
// bytes are the 7s Make filled the file with.
static constexpr uint32_t kXexBytes = 3 * 0x1000 - 100;
static void Fill(const fs::path& p)
{
    std::vector<char> b(0x3000, 0);
    std::ifstream(p, std::ios::binary).read(b.data(), 0x1000);
    auto put = [&](size_t at, std::initializer_list<int> v) {
        for (int x : v)
            b[at++] = char(x);
    };
    put(0x340, { 0, 0, 0x10, 0 });                       // header size
    put(0x379, { 0x24, 0, 1, 1, 0, 0, 0, 0 });           // read-only, 1 directory block, at 0
    put(0x3A9, { 0, 0, 0, 0 });                          // volume type: STFS
    put(0x411, { 0, 'T', 0, 0 });                        // display name
    const int next[] = { 0xFFFFFF, 2, 3, 0xFFFFFF };     // block 0 directory, 1 to 3 the file
    for (int i = 0; i < 4; ++i)
        put(0x1000 + size_t(i) * 0x18 + 0x14, { 0, next[i] >> 16, next[i] >> 8, next[i] });
    const char name[] = "default.xex";
    std::memcpy(&b[0x2000], name, sizeof name - 1);
    put(0x2000 + 40, { int(sizeof name - 1), 3, 0, 0, 3, 0, 0, 1, 0, 0, 0xFF, 0xFF,
                       0, 0, kXexBytes >> 8, kXexBytes & 0xFF });
    std::fstream(p, std::ios::binary | std::ios::in | std::ios::out)
        .write(b.data(), std::streamsize(b.size()));
}

int main()
{
    const fs::path root = fs::temp_directory_path() / "cw_package_install_test";
    fs::remove_all(root);
    const fs::path hash = "3A98C69E";
    const fs::path good = Make(root / "usb/Content/0000000000000000/58410B00/000D0000" / hash,
                               "LIVE", 0x58410B00, 0x000D0000);
    const fs::path update = Make(root / "usb/Content/0000000000000000/58410B00/000B0000/TU",
                                 "LIVE", 0x58410B00, 0x000B0000);
    const fs::path other = Make(root / "other/4D5307E6/000D0000/X", "LIVE", 0x4D5307E6, 0x000D0000);
    const fs::path zero = Make(root / "zero/58410A8D/000D0000/X", "LIVE", 0x58410A8D, 0x000D0000);
    const fs::path stub = root / "short";
    std::ofstream(stub, std::ios::binary) << "LIVE, and nothing else";
    const fs::path wav = Make(root / "other/sound.wav", "RIFF", 0, 0);
    const fs::path pkgs = root / "assets/package", game = root / "assets/game";

    std::printf("Which file\n");
    fs::path p;
    Check(Find(good, p) == Problem::None && p == good, "the package itself");
    Check(Find(root / "usb", p) == Problem::None && p == good, "a folder around it, past its update");
    Check(Find(other, p) == Problem::OtherGame, "another game is refused as another game");
    Check(Find(zero, p) == Problem::OtherGame, "so is Dead Rising 2: Case Zero");
    Check(Find(root / "zero", p) == Problem::NotInFolder, "and a folder holding only that");
    Check(Find(stub, p) == Problem::NotAPackage, "a file that ends inside its header");
    Check(Find(update, p) == Problem::OtherGame, "so is Case West's title update");
    Check(Find(wav, p) == Problem::NotAPackage, "a file that is no package");
    Check(Find(root / "other", p) == Problem::NotInFolder, "a folder without it");
    Check(Find(root / "nothing", p) == Problem::Unreadable, "a path that is not there");
    const fs::path odd = Make(root / fs::path(u8"игра Ação") / fs::path(u8"パッケージ"), "CON ",
                              0x58410B00, 0x000D0000);
    Check(Find(odd.parent_path(), p) == Problem::None && p == odd, "names in any alphabet");

    std::printf("Copying\n");
    std::string err;
    fs::path copied;
    uint64_t last = 0;
    int steps = 0;
    Check(CopyIn(good, pkgs, copied, err, [&](uint64_t d, uint64_t t) {
              steps += d > last && t == 9u << 20;
              last = d;
          }) && steps == 3 && last == 9u << 20, "the bar moves: 9 MB in three steps");
    Check(copied == pkgs / "dropped" / hash && fs::file_size(copied) == fs::file_size(good) &&
          !fs::exists(copied.string() + kPartSuffix), "the copy has its name and no leftovers");
    Check(CopyIn(copied, pkgs, p, err) && p == copied, "one already in place is not copied");
    Check(CopyIn(good, pkgs, copied, err), "installing twice replaces it");
    Check(CopyIn(odd, pkgs, copied, err) && copied.filename() == "CaseWest",
          "an unprintable name is replaced");
    Make(root / "stopped/3A98C69E.part", "LIVE", 0x58410B00, 0x000D0000);
    Check(Find(root / "stopped", p) == Problem::NotInFolder, "half a copy is not a package");
    fs::create_directories(pkgs / "dropped" / "blocked.part");   // a folder where the copy goes
    const fs::path blocked = Make(root / "blocked", "LIVE", 0x58410B00, 0x000D0000);
    err.clear();
    const bool wrote = CopyIn(blocked, pkgs, copied, err);
    Check(!wrote && !err.empty() && !fs::exists(pkgs / "dropped" / "blocked"),
          ("a copy that cannot be written says why: " + err).c_str());

    std::printf("Installing\n");
    fs::remove_all(pkgs);
    Fill(good);
    int copying = 0, unpacking = 0;
    const Progress count = [&](bool copy, uint64_t, uint64_t) { ++(copy ? copying : unpacking); };
    Check(Install(root / "usb", pkgs, game, err, count) == Problem::None &&
          fs::exists(pkgs / "dropped" / hash), "the copy is kept, so it can be unpacked again");
    std::string got;
    {   // closed before the folder is removed below: Windows removes no open file
        std::ifstream xex(game / "default.xex", std::ios::binary);
        got.assign(std::istreambuf_iterator<char>(xex), {});
    }
    Check(got == std::string(kXexBytes, 7), "default.xex came out whole");
    Check(copying == 3 && unpacking == 1, "both halves report progress");

    // Cut in the middle of default.xex, as a download or a copy that stopped leaves it.
    fs::remove_all(pkgs);
    fs::remove_all(game);
    fs::resize_file(good, 0x4800);
    err.clear();
    Check(Install(good, pkgs, game, err, count) == Problem::InstallFailed &&
          !fs::exists(pkgs / "dropped" / hash) && fs::exists(good),
          "a package cut short: our copy goes, theirs stays");
    Check(!err.empty() && !fs::exists(game / "default.xex"),
          ("and no game is left behind. Reason: " + err).c_str());

    Check(err.rfind("the package is cut short", 0) == 0, "the reason comes first");

    // The game's folder cannot be written: a folder stands where default.xex goes.
    Fill(Make(good, "LIVE", 0x58410B00, 0x000D0000));
    fs::create_directories(game / "default.xex");
    Check(Install(good, pkgs, game, err, count) == Problem::InstallFailed &&
          err.find(": cannot write") != std::string::npos,
          ("a game that cannot be written says why: " + err.substr(0, 54)).c_str());
    fs::remove_all(game);

    // Refused before anything is written.
    Check(Install(zero, pkgs, game, err, count) == Problem::OtherGame &&
          !fs::exists(pkgs / "dropped" / "X") && !fs::exists(game / "default.xex"),
          "Case Zero's package: nothing is copied or unpacked");

    fs::remove_all(root);
    std::printf("%s (%d failed)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
