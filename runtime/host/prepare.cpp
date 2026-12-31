// See prepare.h.
#include "prepare.h"

#include "../gpu/shader_prebuild.h"
#include "../kernel/content.h"
#include "first_run.h"
#include "host_paths.h"
#include "overlay_gen.h"
#include "package_install.h"
#include "settings.h"
#include "stfs_extract.h"

#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <string>

#if defined(_WIN32)
#include <windows.h>
// As in host_paths.cpp: win_compat.h's #undef of far/near breaks the COM headers.
#undef FAR
#define FAR
#undef NEAR
#define NEAR
#include <shellapi.h> // CommandLineToArgvW
#endif

namespace fs = std::filesystem;

namespace
{
constexpr const char* kGameArg = "--game=";

// Where each step starts on the bar. Measured on an M4 Pro, 2026-12-30, a whole first setup of
// 7.8 s: the unpack ended at 3.5 s, the shaders at 7.6 s and the menus at 7.8 s.
constexpr float kShadersAt = 0.30f, kMenusAt = 0.95f;

void Progress(float at, const char* text)
{
    std::printf("progress %.3f %s\n", at, text);
    std::fflush(stdout); // stdout is a pipe here, which the CRT buffers in full
}

// The reason goes LAST on both streams together: a player is shown the end of the output.
int Fail(const std::string& why)
{
    std::fflush(stderr);
    std::printf("%s\n", why.c_str());
    std::fflush(stdout);
    return 1;
}

// `wrong-input game <why>` sends the player back to the file they picked.
int WrongFile(const char* why) { return Fail(std::string("wrong-input game ") + why); }

// The --game argument as a path. On Windows argv is in the ANSI code page, which cannot
// hold every folder name, so the wide command line is read instead.
bool ParseArgs(int argc, char** argv, fs::path& given)
{
#if defined(_WIN32)
    int n = 0;
    wchar_t** wide = CommandLineToArgvW(GetCommandLineW(), &n);
    bool ok = wide != nullptr;
    for (int i = 1; i < n && ok; ++i)
    {
        const std::wstring a = wide[i];
        if (a.rfind(L"--game=", 0) == 0)
            given = a.substr(std::strlen(kGameArg));
        else
            ok = a == L"--prepare";
    }
    if (wide)
        LocalFree(wide);
    (void)argc, (void)argv;
    return ok;
#else
    for (int i = 1; i < argc; ++i)
    {
        if (std::strncmp(argv[i], kGameArg, std::strlen(kGameArg)) == 0)
            given = argv[i] + std::strlen(kGameArg);
        else if (std::strcmp(argv[i], "--prepare") != 0)
            return false;
    }
    return true;
#endif
}
} // namespace

namespace Prepare
{
int Run(int argc, char** argv)
{
    fs::path given;
    if (!ParseArgs(argc, argv, given))
    {
        std::fprintf(stderr, "usage: cw_runtime --prepare [--game=<package or folder>]\n");
        return 2;
    }
    HostPaths::Report();
    std::error_code ec;
    bool worked = false;

    // 1. The game. default.xex is written last (host/stfs_extract.h), so it being there means
    // an earlier unpack finished.
    if (!fs::is_regular_file(HostPaths::GameXex(), ec))
    {
        if (given.empty())
            return Fail("The game is not unpacked yet. Choose your Dead Rising 2: Case West "
                        "package, then set it up again.");
        fs::path package;
        switch (PackageInstall::Find(given, package))
        {
        case PackageInstall::Problem::None:
            break;
        case PackageInstall::Problem::OtherGame:
            return WrongFile("This is an Xbox 360 package, but of another game or of an update. "
                             "Choose the one for Dead Rising 2: Case West.");
        case PackageInstall::Problem::NotInFolder:
            return WrongFile("There is no Dead Rising 2: Case West package in this folder.");
        default:
            return WrongFile("This is not an Xbox 360 package. Dead Rising 2: Case West is one "
                             "file of about 1.2 GB with no extension.");
        }
        Progress(0.f, "Unpacking the game");
        std::string err;
        int shown = 0; // a line per percent, not one per file
        if (!StfsExtract::Extract(package, HostPaths::Game(), err,
                [&](uint64_t done, uint64_t total) {
                    const float f = total ? float(double(done) / double(total)) : 1.f;
                    if (int(f * 100) == shown)
                        return;
                    shown = int(f * 100);
                    char text[64];
                    std::snprintf(text, sizeof text, "Unpacking the game (%u of %u MB)",
                                  unsigned(done >> 20), unsigned(total >> 20));
                    Progress(f * kShadersAt, text);
                }))
            return Fail("The game could not be unpacked: " + err);
        worked = true;
    }

    // 2. The shaders. As at boot, a shader that does not translate is not fatal: the renderer
    // tries again when the game asks for it. An empty cache is, and step 4 finds that.
    if (ShaderPrebuild::WantedAtBoot(HostPaths::ShaderCache(), HostPaths::VsRecipes()))
    {
        Progress(kShadersAt, "Preparing shaders");
        const fs::path banks = HostPaths::Game() / "data" / "shaders";
        int shown = 0;
        ShaderPrebuild::BuildFromDisc(banks / "deadrisingepilogue-ps.big", HostPaths::ShaderCache(),
            [&](unsigned done, size_t total) {
                const float f = total ? float(done) / float(total) : 1.f;
                if (int(f * 20) == shown)
                    return;
                shown = int(f * 20);
                Progress(kShadersAt + f * (kMenusAt - kShadersAt), "Preparing shaders");
            },
            banks / "deadrisingepilogue-vs.big", HostPaths::VsRecipes());
        worked = true;
    }

    // 3. The menus and button prompts. Also not fatal at boot: the game then shows its own.
    if (OverlayGen::WantedAtBoot())
    {
        Progress(kMenusAt, "Preparing menus and button prompts");
        std::string err;
        if (!OverlayGen::Generate({}, err))
            std::fprintf(stderr, "[overlay] FAILED: %s. The game's own menus and prompts will "
                                 "be used\n", err.c_str());
        worked = true;
    }

    // 4. The question the boot asks.
    const std::string xex = HostPaths::GameXex().string();
    if (const FirstRun::Status s = FirstRun::Check(xex); s != FirstRun::Status::Ready)
        return Fail(s == FirstRun::Status::NoShaderCache
                        ? "The game's shaders could not be prepared. The lines above say why."
                        : "The game could not be set up. The lines above say why.");

    // 5. The settings file, with the defaults of this start (Settings_UseLauncherDefaults), so
    // that a launcher's settings page shows what the game will really use.
    ContentSetRootFromGameDir(HostPaths::Game().string());
    const fs::path settings = ContentSettingsDir() / "cw_settings.txt";
    if (!fs::exists(settings, ec))
    {
        Settings_Load(settings.string());
        Settings_Save();
    }

    Progress(1.f, worked ? "Ready to play" : "Already built");
    return 0;
}
} // namespace Prepare
