// The persistent-settings store. See settings.h for why it exists and the
// env-wins rule its consumers enforce.

#include "settings.h"
#include "settings_menu.h"
#include "ui_strings.h"

#include <iterator>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <tuple>
#include <utility>

namespace
{

struct State
{
    // THE STEAM DECK VARIANT (v1.0.2-steamdeck, CW_DECK=ON). Every Deck model — LCD
    // and OLED — has a 1280x800 panel, so that is the shipped default here rather than
    // the desktop build's 1280x720 windowed one, and the window is fullscreen-desktop
    // because a Deck has no desktop to be a window on. 1280x800 is exactly the narrowest
    // aspect Settings_ValidInternalRes admits (w*10 >= h*16), so it is a rung the panel
    // and the launcher ladder already offer on this hardware, not a new special case.
    //
    // These are DEFAULTS, not pins. The moment the in-game options screen writes
    // cw_settings.txt that file wins, exactly as on a desktop build — a player who
    // wants 720p to buy frame rate still gets it, and keeps it.
#ifdef CW_DECK_DEFAULTS
    CzDisplayMode displayMode = CzDisplayMode::Borderless;
    uint32_t resW = 1280, resH = 800;   // the INTERNAL resolution (primary since rev 3)
#else
    CzDisplayMode displayMode = CzDisplayMode::Windowed;
    uint32_t resW = 1280, resH = 720;   // the INTERNAL resolution (primary since rev 3)
#endif
    uint32_t renderScale = 1;           // legacy mirror, kept in sync for old readers
    bool vsync = false;         // false = MAILBOX (the part-54 default), true = FIFO
    int shadowTier = 2;         // the title rendered at full shadow resolution until now
    int msaa = 2;               // EDRAM sample count: 0 = off (single-sample), 2, 4.
                                // The part-93 default is 2x. Applies at the NEXT
                                // LAUNCH (the persistent EDRAM is one image and every
                                // pipeline states its count); CW_VK_MSAA wins (part 108).
    int fpsCap = 0;             // 0 = OFF, i.e. the part-54 500-ceiling that never binds
    int fov = 0;                // degrees of fov adjustment, -10..+30; 0 = OG (part 61)
    int aspect = 0;             // 0 = 16:9 (the title's own), 1 = 21:9 (part 60 wide mode)
    int rtShadows = 0;          // 0 = none (default), 1/2/3 = RT LOW/MED/HIGH.
                                // Non-zero REPLACES the raster cascade (part 64,
                                // operator's spec).
    // ZOMBIE DETAIL, in tenths: 5..50 step 5 (Case Zero's operator's spec, 2026-10-08). The crowd
    // LOD scale; the title's own is 1.0 (cpu/crowd_lod.cpp), and since 2026-12-29 that is the
    // default on every platform. It was 2.0 on the desktop, which is twice the close-model
    // zombies and twice their draws. A saved setting wins over the default.
    int crowdLodX10 = 10;
    // SHADOW BIAS, in hundredths: 25..100 step 25 (Case Zero b6bf4fe, 2026-10-10). The scale on the title's
    // per-cascade shadow depth bias; 100 is the title's own. 25 everywhere, the Deck
    // included: it changes one multiply per constant copy and costs nothing.
    int shadowBiasX100 = 25;
    // METALFX: 0 off, 1 on. No platform but the Mac has the row. OFF BY DEFAULT: filling a 5120x2880 screen on
    // an M4 Pro takes 2.3 to 3 ms of every frame, whatever the resolution, and at 2560x1440 that
    // is what a crowd at 72 fps has to spare. A saved setting is kept.
    int metalfx = 0;
    int mouseSens = 5;          // 1..10, the panel's MOUSE SENS row.
                                // (mouse_cam retired 2026-09-05: the mouse camera
                                //  is always on, so there is no longer a toggle to
                                //  store — see window.cpp's wantRel.)
    bool quickCamera = false;   // the stick camera at any frame rate as quick as at 60 fps
    int language = 1;           // Xbox console-language ID (1=en 2=ja 4=fr 5=es
                                // 6=it 7=ko — the six PROSE banks the disc carries;
                                // str_id/str_lg are not languages). Read ONCE at
                                // boot by the two HLE sites (A1: one
                                // ExGetXConfigSetting(3,9)), so the pre-boot
                                // launcher is its home (part 11, from CZ part 99).
    CzPadLayout padLayout = CzPadLayout::Auto;
    CzPerfPanel perfPanel = CzPerfPanel::Off;
    CzPanelCorner perfPanelCorner = CzPanelCorner::BottomLeft;   // top left is the health bar
    bool perfPanelWide = true;
    int perfPanelOpacity = 100;
    bool metalHud = false;      // macOS: Apple's own overlay
    // Every field, for the live panel's unsaved values (SaveLocked). A new one goes here too.
    auto All()
    {
        return std::tie(displayMode, resW, resH, renderScale, vsync, shadowTier,
                        msaa, fpsCap, fov, aspect, rtShadows, crowdLodX10,
                        shadowBiasX100, metalfx, mouseSens, quickCamera, language, padLayout,
                        perfPanel, perfPanelCorner, perfPanelWide, perfPanelOpacity,
                        metalHud);
    }
};

// The frame cap: 0 (OFF) or 20..500 fps. The menu offers the caps this screen's refresh
// divides (host/refresh_caps.h), and a saved value is snapped to the nearest of them when the
// game runs (gpu/vd.cpp), so the file may hold any whole number in the range.
bool ValidFpsCap(long v)
{
    return v == 0 || (v >= 20 && v <= 500);
}

// What a fresh install has. Settings_UseLauncherDefaults replaces it.
State g_fresh;

// Every Steam Deck model names itself in its firmware tables. SteamDeck=1 is Steam's own
// variable, for a system that hides those.
bool OnSteamDeck()
{
    if (const char* e = getenv("SteamDeck"); e && !strcmp(e, "1"))
        return true;
    char name[32] = {};
    if (FILE* f = fopen("/sys/devices/virtual/dmi/id/product_name", "r"))
    {
        if (!fgets(name, sizeof name, f))
            name[0] = 0;
        fclose(f);
    }
    name[strcspn(name, "\r\n")] = 0;
    return !strcmp(name, "Jupiter") || !strcmp(name, "Galileo");   // LCD, OLED
}

std::mutex g_mutex;
State g_state;
int g_bootLanguage = g_state.language;   // Settings_BootLanguage
std::string g_path;

// -1 = nothing pending. Written by Settings_SetDisplayMode from whichever guest
// thread runs the menu verb, consumed by the window thread's loop.
std::atomic<int> g_pendingDisplayMode{ -1 };

// VALUES THAT ARE IN FORCE BUT NOT IN THE FILE (Settings_Unsaved, settings.h). Once the live
// panel has set one, the file has contents of its own, `g_file`, and an ordinary save adds to
// it only what changed since the save before: the player's F6 must not carry the panel's
// values to disk with it. A run that never uses the panel never sets `g_split`.
bool g_split = false;
State g_file, g_last;
thread_local int t_unsaved = 0;

template <size_t... I>
void TakeChanges(State& to, State& from, State& since, std::index_sequence<I...>)
{
    auto t = to.All(), f = from.All(), s = since.All();
    ((std::get<I>(f) != std::get<I>(s) ? void(std::get<I>(t) = std::get<I>(f)) : void()), ...);
}

void SaveLocked()
{
    if (g_split)
    {
        if (!t_unsaved)
            TakeChanges(g_file, g_state, g_last,
                        std::make_index_sequence<std::tuple_size_v<decltype(g_file.All())>>{});
        g_last = g_state;
    }
    if (t_unsaved || g_path.empty())
        return;
    FILE* f = fopen(g_path.c_str(), "w");
    if (!f)
    {
        // Loudly: a menu whose changes silently do not survive a restart is the
        // gamma slider all over again.
        fprintf(stderr, "[settings] COULD NOT WRITE %s — changes will not survive "
                        "a restart\n", g_path.c_str());
        return;
    }
    const State& now = g_split ? g_file : g_state;
    fprintf(f,
            "# Dead Rising 2: Case West recomp — graphics settings.\n"
            "# Written by the in-game PC Settings screen; safe to edit by hand.\n"
            "# Env vars (CW_VK_RES, CW_VK_SWAPCHAIN_FIFO, ...) always win over this file.\n"
            "display_mode=%d\n"     // 0 windowed, 1 borderless, 2 fullscreen
            "res_w=%u\n"            // internal render resolution (primary)
            "res_h=%u\n"
            "render_scale=%u\n"     // legacy mirror: round(res_h/720), for old builds
            "vsync=%d\n"
            "shadow_tier=%d\n"     // 0 low, 1 medium, 2 high
            "msaa=%d\n"            // 0 off, 2, 4 — next launch; CW_VK_MSAA wins
            "fps_cap=%d\n"         // 0 = off, else 20..500, snapped to the screen's refresh/n
            "fov=%d\n"             // field-of-view adjustment in degrees, -10..+30, 0 = OG
            "aspect=%d\n"          // 0 = 16:9, 1 = 21:9 (applies at next launch)
            "rt_shadows=%d\n"     // 0 = OG, 1 = RT LOW (needs a ray-query device)
            "crowd_lod_x10=%d\n"  // ZOMBIE DETAIL in tenths: 5..50 step 5, 10 = 1.0
            "shadow_bias_x100=%d\n" // SHADOW BIAS in hundredths: 25..100 step 25, 100 = OG
            "metalfx=%d\n"        // macOS: 0 off, 1 on; CW_VK_METALFX wins
            "mouse_sens=%d\n"     // 1..10
            "quick_camera=%d\n"   // 1 = the stick camera follows as quickly as at 60 fps
            "language=%d\n"       // Xbox ID: 1=en 2=ja 4=fr 5=es 6=it 7=ko
            "controller_layout=%d\n" // 0 auto, 1 Xbox, 2 PlayStation, 3 Nintendo
            "perf_panel=%d\n"       // (F6) 0 off, 2 frame rate, 3 and its graph, 1 and all readings
            "perf_panel_corner=%d\n" // 0 top left, 1 top right, 2 bottom left, 3 bottom right
            "perf_panel_wide=%d\n"   // 1 = the readings beside the graph, 0 = under it
            "perf_panel_opacity=%d\n" // its background: 50, 70 or 100 percent
            "metal_hud=%d\n",      // macOS: 1 = Apple's Metal overlay
            int(now.displayMode), now.resW, now.resH, now.renderScale,
            now.vsync ? 1 : 0, now.shadowTier, now.msaa, now.fpsCap,
            now.fov, now.aspect, now.rtShadows, now.crowdLodX10,
            now.shadowBiasX100, now.metalfx,
            now.mouseSens, now.quickCamera ? 1 : 0,
            now.language, int(now.padLayout), int(now.perfPanel),
            int(now.perfPanelCorner), now.perfPanelWide ? 1 : 0,
            now.perfPanelOpacity, now.metalHud ? 1 : 0);
    fclose(f);
}

} // namespace

void Settings_Load(const std::string& path)
{
    // CW_TEST_PANEL=1 — open the settings panel immediately, headlessly: the
    // presentation repro for "the row shows 720p at open while the store says
    // otherwise". Display-only; no input needed.
    if (getenv("CW_TEST_PANEL"))
        Settings_SetOverlayVisible(true);
    std::lock_guard<std::mutex> lock(g_mutex);
    g_split = false;
    // CW_SETTINGS_FILE=path: read AND write this file instead of the player's. A
    // measurement arm: A/B runs need fixed settings (VSync, MSAA, detail), and
    // editing the player's own file for them and restoring it after is how a
    // crashed run leaves someone playing on bench settings.
    const char* other = getenv("CW_SETTINGS_FILE");
    g_path = other && *other ? other : path;
    if (other && *other)
        fprintf(stderr, "[settings] CW_SETTINGS_FILE: using %s instead of %s\n",
                g_path.c_str(), path.c_str());
    FILE* f = fopen(g_path.c_str(), "r");
    if (!f)
    {
        // Printed FROM the defaults rather than as a fixed string: this line said
        // "windowed, 1280x720" whatever the build's defaults actually were, and a
        // variant build (CW_DECK) would have had it stating the wrong resolution on
        // the one run where the player has nothing else to read.
        // Four entries for a three-value enum: the index is masked, so the unused
        // slot is what keeps a future fourth mode from reading off the end here.
        static const char* const kModeName[4] = { "windowed", "borderless fullscreen",
                                                  "fullscreen", "?" };
        fprintf(stderr, "[settings] no %s yet — using defaults (%s, %ux%u, vsync %s, "
                        "msaa %d, fps cap %d, shadow %s)\n", g_path.c_str(),
                kModeName[int(g_state.displayMode) & 3], g_state.resW, g_state.resH,
                g_state.vsync ? "on" : "off", g_state.msaa, g_state.fpsCap,
                g_state.shadowTier == 2 ? "high" : g_state.shadowTier == 1 ? "medium"
                                                                          : "low");
        return;
    }
    char line[256];
    bool sawResWH = false;
    uint32_t legacyScale = 0;
    int legacyAspect = -1;
    while (fgets(line, sizeof(line), f))
    {
        if (line[0] == '#')
            continue;
        char* eq = strchr(line, '=');
        if (!eq)
            continue;
        *eq = 0;
        const char* key = line;
        const long v = strtol(eq + 1, nullptr, 10);
        if (!strcmp(key, "display_mode") && v >= 0 && v <= 2)
            g_state.displayMode = CzDisplayMode(v < Settings_DisplayModeCount() ? v : 1);
        else if (!strcmp(key, "res_w") && v > 0)
        {
            g_state.resW = uint32_t(v);
            sawResWH = true;
        }
        else if (!strcmp(key, "res_h") && v > 0)
        {
            g_state.resH = uint32_t(v);
            sawResWH = true;
        }
        else if (!strcmp(key, "render_scale") && v >= 1 && v <= 4)
            legacyScale = uint32_t(v);
        else if (!strcmp(key, "vsync"))
            g_state.vsync = v != 0;
        else if (!strcmp(key, "metalfx") && v >= 0 && v <= 4)
            // 2..4 were Case Zero's QUALITY / BALANCED / PERFORMANCE presets, which it
            // removed: such a file loads as ON, at the saved resolution.
            g_state.metalfx = v != 0;
        else if (!strcmp(key, "shadow_tier") && v >= 0 && v <= 2)
            g_state.shadowTier = int(v);
        else if (!strcmp(key, "msaa"))
        {
            // 0/1 both mean single-sample (the renderer's own spelling of the
            // control arm accepts either); anything else is refused loudly to the
            // 2x default, never silently to 1x — the same rule CW_VK_MSAA has.
            if (v == 0 || v == 1)
                g_state.msaa = 0;
            else if (v == 2 || v == 4)
                g_state.msaa = int(v);
            else
                fprintf(stderr, "[settings] msaa=%ld is not 0/2/4 — using 2x\n", v);
        }
        else if (!strcmp(key, "rt_shadows") && v >= 0 && v <= 1)
            g_state.rtShadows = int(v);
        // mouse_cam: retired key (the mouse camera is always on now); an old file
        // carrying it parses as an ignored unknown, the contract every retired key
        // gets — no branch, so it falls through to the trailing "unknown key".
        else if (!strcmp(key, "mouse_sens") && v >= 1 && v <= 10)
            g_state.mouseSens = int(v);
        else if (!strcmp(key, "quick_camera"))
            g_state.quickCamera = v != 0;
        else if (!strcmp(key, "controller_layout") && v >= 0 && v <= 3)
            g_state.padLayout = CzPadLayout(v);
        else if (!strcmp(key, "perf_panel"))
            g_state.perfPanel = v >= 0 && v <= 3 ? CzPerfPanel(v) : CzPerfPanel::Full;
        else if (!strcmp(key, "perf_panel_corner") && v >= 0 && v <= 3)
            g_state.perfPanelCorner = CzPanelCorner(v);
        else if (!strcmp(key, "perf_panel_wide"))
            g_state.perfPanelWide = v != 0;
        else if (!strcmp(key, "metal_hud"))
            g_state.metalHud = v != 0;
        else if (!strcmp(key, "perf_panel_opacity"))
        {
            // Another value could be shown but not stepped to, so it is refused.
            if (std::find(std::begin(kPerfPanelOpacity), std::end(kPerfPanelOpacity), v) !=
                std::end(kPerfPanelOpacity))
                g_state.perfPanelOpacity = int(v);
            else
                fprintf(stderr, "[settings] perf_panel_opacity=%ld is not 50, 70 or 100 — "
                                "keeping %d\n", v, g_state.perfPanelOpacity);
        }
        else if (!strcmp(key, "language"))
        {
            // Only the six IDs whose banks the disc carries. 3 (de) and 8 (zh)
            // exist as Xbox IDs but have no str_*.bcs here — clamp loudly rather
            // than hand the guest a language it will fall back from silently.
            if (v == 1 || v == 2 || (v >= 4 && v <= 7))
                g_state.language = int(v);
            else
                fprintf(stderr, "[settings] language=%ld is not one the disc ships "
                                "(1/2/4/5/6/7) — using ENGLISH\n", v);
        }
        else if (!strcmp(key, "aspect") && v >= 0 && v <= 1)
            legacyAspect = int(v);
        else if (!strcmp(key, "fps_cap"))
        {
            if (ValidFpsCap(v))
                g_state.fpsCap = int(v);
            else
                fprintf(stderr, "[settings] fps_cap=%ld is not 0 or 20..500 — using "
                                "OFF\n", v);
        }
        else if (!strcmp(key, "crowd_lod_x10"))
        {
            // Clamped AND snapped to the 0.5 step, loudly: a hand-edited value the panel could
            // never show is a value it could never step away from.
            if (v >= 5 && v <= 50)
                g_state.crowdLodX10 = int(v - (v % 5));
            else
                fprintf(stderr, "[settings] crowd_lod_x10=%ld is outside 5..50 — "
                                "keeping %d\n", v, g_state.crowdLodX10);
        }
        else if (!strcmp(key, "shadow_bias_x100"))
        {
            if (v >= 25 && v <= 100)
                g_state.shadowBiasX100 = int(v - (v % 25));
            else
                fprintf(stderr, "[settings] shadow_bias_x100=%ld is outside 25..100 — "
                                "keeping %d\n", v, g_state.shadowBiasX100);
        }
        else if (!strcmp(key, "fov"))
        {
            if (v >= -10 && v <= 30)
                g_state.fov = int(v);
            else
                fprintf(stderr, "[settings] fov=%ld is outside -10..+30 — "
                                "using OG (0)\n", v);
        }
        // Unknown keys: ignored on purpose — see the header comment.
    }
    fclose(f);
    // A file from before revision 3 has no res_w/res_h: convert its scale+aspect
    // pair. The wide width uses the exact-21:9 42/32 factor the old build meant —
    // the display-derived width takes over the next time the menu writes.
    if (!sawResWH && legacyScale)
    {
        g_state.resH = 720 * legacyScale;
        g_state.resW = legacyAspect == 1 ? (1280 * legacyScale * 42) / 32
                                         : 1280 * legacyScale;
        fprintf(stderr, "[settings] legacy render_scale=%u aspect=%d converted to "
                        "%ux%u\n", legacyScale, legacyAspect < 0 ? 0 : legacyAspect,
                g_state.resW, g_state.resH);
    }
    if (!Settings_ValidInternalRes(g_state.resW, g_state.resH))
    {
        fprintf(stderr, "[settings] res %ux%u is not one this renderer can produce — "
                        "using 1280x720\n", g_state.resW, g_state.resH);
        g_state.resW = 1280;
        g_state.resH = 720;
    }
    // Keep the legacy mirrors coherent for old readers of the struct.
    g_state.renderScale = (g_state.resH + 360) / 720;
    if (g_state.renderScale < 1) g_state.renderScale = 1;
    if (g_state.renderScale > 4) g_state.renderScale = 4;
    g_state.aspect = uint64_t(g_state.resW) * 9 > uint64_t(g_state.resH) * 16 ? 1 : 0;
    g_bootLanguage = g_state.language;
    fprintf(stderr, "[settings] %s: display_mode=%d res=%ux%u vsync=%d "
                    "shadow_tier=%d msaa=%d fps_cap=%d fov=%d\n", g_path.c_str(),
            int(g_state.displayMode), g_state.resW, g_state.resH,
            g_state.vsync ? 1 : 0, g_state.shadowTier, g_state.msaa, g_state.fpsCap,
            g_state.fov);
}

void Settings_Save()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    SaveLocked();
}

Settings_Unsaved::Settings_Unsaved()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!g_split)
    {
        g_split = true;
        g_file = g_last = g_state;
    }
    ++t_unsaved;
}
Settings_Unsaved::~Settings_Unsaved() { --t_unsaved; }

bool Settings_HasUnsaved()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_split && g_state.All() != g_file.All();
}

void Settings_KeepUnsaved()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_file = g_last = g_state;
    SaveLocked();
}

void Settings_DropUnsaved()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (g_split)
        g_state = g_last = g_file;
}

std::string Settings_Path()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_path;
}

CzDisplayMode Settings_DisplayMode()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.displayMode;
}

uint32_t Settings_RenderScale()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.renderScale;
}

bool Settings_VSync()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.vsync;
}

int Settings_ShadowTier()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.shadowTier;
}

// The panel's single SHADOW row (imported with Case Zero's parked six-rung form).
// 0..2 are the raster tiers; 3..5 select RT LOW/MEDIUM/HIGH — unreachable here
// while the RT stubs hold VkRenderer_RtAvailable() false, kept so the row survives
// future three-way merges. The raster tier is REMEMBERED while an RT value is
// selected, so stepping back down the row returns the quality the player had.
int Settings_ShadowRow()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.rtShadows ? 2 + g_state.rtShadows : g_state.shadowTier;
}

void Settings_SetShadowRow(int row)
{
    if (row < 0 || row > 5)
        return;
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        if (row < 3)
        {
            g_state.rtShadows = 0;
            g_state.shadowTier = row;
        }
        else
            g_state.rtShadows = row - 2;
        SaveLocked();
    }
}

int Settings_FpsCap()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.fpsCap;
}

int Settings_Aspect()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.aspect;
}

int Settings_Fov()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.fov;
}

void Settings_SetFov(int deg)
{
    if (deg < -10 || deg > 30)
        return;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.fov = deg;
    SaveLocked();
    // Applied LIVE: the renderer re-reads the value once per frame (the shadow-tier
    // pattern) in FovHalfRadThisFrame, vk_renderer.cpp.
}

int Settings_MouseSens()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.mouseSens;
}

void Settings_SetMouseSens(int s)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.mouseSens = s < 1 ? 1 : (s > 10 ? 10 : s);
    SaveLocked();
}

bool Settings_QuickCamera()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.quickCamera;
}

void Settings_SetQuickCamera(bool on)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.quickCamera = on;
    SaveLocked();
}

int Settings_Language()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.language;
}

int Settings_EffectiveLanguage()
{
    static const int lang = [] {
        if (const char* env = getenv("CW_LANGUAGE"))
        {
            const long v = strtol(env, nullptr, 10);
            if (v >= 1 && v <= 8)
                return int(v);
            // The complaint is the kernel's to print (it says the same thing once);
            // here the file's value simply stands.
        }
        return Settings_Language();
    }();
    return lang;
}

void Settings_SetLanguage(int id)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.language = (id == 1 || id == 2 || (id >= 4 && id <= 7)) ? id : 1;
    SaveLocked();
}

CzPerfPanel Settings_PerfPanel()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.perfPanel;
}

void Settings_SetPerfPanel(CzPerfPanel shown)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.perfPanel = shown;
    SaveLocked();
}

CzPanelCorner Settings_PerfPanelCorner()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.perfPanelCorner;
}

void Settings_SetPerfPanelCorner(CzPanelCorner corner)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.perfPanelCorner = corner;
    SaveLocked();
}

bool Settings_PerfPanelWide()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.perfPanelWide;
}

void Settings_SetPerfPanelWide(bool wide)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.perfPanelWide = wide;
    SaveLocked();
}

int Settings_PerfPanelOpacity()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.perfPanelOpacity;
}

void Settings_SetPerfPanelOpacity(int percent)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.perfPanelOpacity = percent;
    SaveLocked();
}

bool Settings_MetalFx()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.metalfx != 0;
}

int Settings_MetalFxMode()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.metalfx;
}

void Settings_SetMetalFxMode(int mode)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.metalfx = mode <= 0 ? 0 : 1;
    SaveLocked();
}

bool Settings_MetalHud()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.metalHud;
}

void Settings_SetMetalHud(bool on)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.metalHud = on;
    SaveLocked();
}

CzPadLayout Settings_PadLayout()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.padLayout;
}

void Settings_SetPadLayout(CzPadLayout layout)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.padLayout = layout;
    SaveLocked();
}

const char* Settings_PadLayoutName(CzPadLayout layout)
{
    switch (layout)
    {
        case CzPadLayout::Xbox:        return "XBOX";
        case CzPadLayout::PlayStation: return "PLAYSTATION";
        case CzPadLayout::Nintendo:    return "NINTENDO";
        default:                       return "AUTO";
    }
}

int Settings_BootLanguage()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_bootLanguage;
}

CzSettingsDefaults Settings_Defaults()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    const State& d = g_fresh;
    return { d.displayMode, d.resW, d.resH, d.vsync, d.shadowTier, d.msaa, d.fpsCap, d.fov,
             d.crowdLodX10, d.shadowBiasX100, d.metalfx, d.mouseSens, d.quickCamera, d.language,
             d.padLayout, d.perfPanel, d.perfPanelCorner, d.perfPanelWide,
             d.perfPanelOpacity, d.metalHud };
}

const uint32_t kStandardRes[][2] = {
    { 1280, 720 },  { 1280, 800 },  { 1600, 900 },  { 1440, 900 },
    { 1680, 1050 }, { 1920, 1080 }, { 2560, 1080 }, { 1920, 1200 },
    { 2560, 1440 }, { 3440, 1440 }, { 2560, 1600 }, { 3840, 1600 },
    { 3200, 1800 }, { 3840, 2160 },
};
const int kStandardResCount = int(sizeof(kStandardRes) / sizeof(kStandardRes[0]));

void Settings_FitInternalRes(uint32_t& w, uint32_t& h, uint32_t screenW, uint32_t screenH)
{
    if (!screenW || !screenH || (w <= screenW && h <= screenH))
        return;
    w = 1280;
    h = 720;
}

// See settings.h for the rule. The caps: 2880 tall / 6880 wide is 4x the title's
// frame in each direction, the same ceiling the integer path had. The floor on the
// aspect is 16:10 since part 108 (the Steam Deck's 1280x800; narrow mode in
// gpu/vk_renderer.cpp) — 4:3 and 5:4 would put the UI in a 75-80% band and stay refused.
bool Settings_ValidInternalRes(uint32_t w, uint32_t h)
{
    return h >= 720 && h <= 2880 && (w & 1) == 0 && w >= 1280 && w <= 6880 &&
           uint64_t(w) * 10 >= uint64_t(h) * 16;
}

void Settings_InternalRes(uint32_t& w, uint32_t& h)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    w = g_state.resW;
    h = g_state.resH;
}

void Settings_SetInternalRes(uint32_t w, uint32_t h)
{
    if (!Settings_ValidInternalRes(w, h))
        return;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.resW = w;
    g_state.resH = h;
    g_state.renderScale = std::min(4u, std::max(1u, (h + 360) / 720));
    g_state.aspect = uint64_t(w) * 9 > uint64_t(h) * 16 ? 1 : 0;
    SaveLocked();
}

int Settings_DisplayModeCount()
{
#if defined(__APPLE__)
    return 2;
#else
    return 3;
#endif
}

const char* Settings_DisplayModeName(CzDisplayMode m)
{
    switch (m)
    {
        case CzDisplayMode::Windowed:   return UiText(UiStr::Window);
#if defined(__APPLE__)
        case CzDisplayMode::Borderless: return UiText(UiStr::Fullscreen);
#else
        case CzDisplayMode::Borderless: return UiText(UiStr::Borderless);
#endif
        case CzDisplayMode::Fullscreen: return UiText(UiStr::Fullscreen);
    }
    return UiText(UiStr::Window);
}

void Settings_SetDisplayMode(CzDisplayMode m)
{
    if (int(m) >= Settings_DisplayModeCount())
        m = CzDisplayMode::Borderless;   // macOS: see Settings_DisplayModeCount
    {
        std::lock_guard<std::mutex> lock(g_mutex);
        g_state.displayMode = m;
        SaveLocked();
    }
    g_pendingDisplayMode.store(int(m), std::memory_order_release);
}

void Settings_SetRenderScale(uint32_t s)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (s < 1 || s > 4)
        return;
    g_state.renderScale = s;
    // Legacy path (the parked guest-screen arm): keep the primary in step.
    g_state.resH = 720 * s;
    g_state.resW = g_state.aspect ? (1280 * s * 42) / 32 : 1280 * s;
    SaveLocked();
    // Live apply happens through VkRenderer_RequestRenderScale, called by whoever
    // changed the setting — the renderer swaps its scale-dependent resources at
    // the next frame boundary (part 60).
}

void Settings_SetVSync(bool on)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.vsync = on;
    SaveLocked();
}

void Settings_UseLauncherDefaults()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    State d;
    // macOS has one full screen, stored as Borderless (Settings_DisplayModeCount).
    d.displayMode = Settings_DisplayModeCount() > 2 ? CzDisplayMode::Fullscreen
                                                    : CzDisplayMode::Borderless;
    d.resW = 1920;
    d.resH = 1080;
    d.fpsCap = 60;
    d.vsync = true;
    d.msaa = 0;
    d.shadowBiasX100 = 100;
    // One Linux download serves the Deck too there, so its panel and its GPU are known only
    // at run time. The same two values as the Deck build's.
    const bool deck = OnSteamDeck();
    if (deck)
    {
        d.displayMode = CzDisplayMode::Borderless;
        d.resH = 800;
        d.resW = 1280;
        d.crowdLodX10 = 10;
    }
    g_fresh = d;
    g_state = d;
    fprintf(stderr, "[settings] RecompLauncher defaults, for a %s\n",
            deck ? "Steam Deck" : "PC or Mac");
}

int Settings_Msaa()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.msaa;
}

void Settings_SetMsaa(int n)
{
    if (n != 0 && n != 2 && n != 4)
        return;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.msaa = n;
    SaveLocked();
}

void Settings_SetShadowTier(int tier)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (tier < 0 || tier > 2)
        return;
    g_state.shadowTier = tier;
    SaveLocked();
}

void Settings_SetAspect(int aspect)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (aspect < 0 || aspect > 1)
        return;
    g_state.aspect = aspect;
    SaveLocked();
    // Applies at the NEXT LAUNCH: the wide mode reshapes every render-pipeline
    // surface, and the renderer latches it once at boot (WideMode in
    // vk_renderer.cpp) the way the render scale is latched.
}

void Settings_SetFpsCap(int fps)
{
    std::lock_guard<std::mutex> lock(g_mutex);
    if (!ValidFpsCap(fps))
        return;
    g_state.fpsCap = fps;
    SaveLocked();
    // Live apply goes through Vd_SetFpsCapLive, called by the panel handler that
    // changed the setting — the store stays appliance-free like every other row.
}

int Settings_ConsumePendingDisplayMode()
{
    return g_pendingDisplayMode.exchange(-1, std::memory_order_acq_rel);
}

namespace
{
std::atomic<bool> g_overlayVisible{ false };
}

bool Settings_OverlayVisible()
{
    return g_overlayVisible.load(std::memory_order_acquire);
}

void Settings_SetOverlayVisible(bool on)
{
    // Opening or closing the panel starts it over: on the tabs, with no unapplied
    // resolution. The row must never come up showing one from a previous visit, and
    // leaving without applying means "keep what I have" (part 91, the operator's spec).
    SettingsMenu::ResetPanel();
    g_overlayVisible.store(on, std::memory_order_release);
}

int Settings_CrowdLodX10()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.crowdLodX10;
}

void Settings_SetCrowdLodX10(int tenths)
{
    if (tenths < 5)
        tenths = 5;
    if (tenths > 50)
        tenths = 50;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.crowdLodX10 = tenths - (tenths % 5);
    SaveLocked();
    // Applied LIVE: the crowd renderer looks the scale up every frame (crowd_lod.cpp).
}

int Settings_ShadowBiasX100()
{
    std::lock_guard<std::mutex> lock(g_mutex);
    return g_state.shadowBiasX100;
}

void Settings_SetShadowBiasX100(int hundredths)
{
    if (hundredths < 25)
        hundredths = 25;
    if (hundredths > 100)
        hundredths = 100;
    std::lock_guard<std::mutex> lock(g_mutex);
    g_state.shadowBiasX100 = hundredths - (hundredths % 25);
    SaveLocked();
    // Applied LIVE: the renderer re-reads it once a frame (vk_renderer.cpp).
}
