// Checks what the performance panel draws (runtime/host/pacing_graph.cpp), without a window.
//
// WHY THIS EXISTS. The panel is a plain block of pixels drawn by the CPU, so it can be read
// back here: every reading is on it, one this machine cannot give says N/A, and nothing is
// cut off at the edge with the longest numbers.
//
// Build: the CMake target perf_panel_test. Exit 1 if any prediction failed. `--dump DIR` also
// writes the pictures as PPM files.

#include "pacing_graph.h"
#include "perf_stats.h"
#include "settings.h"
#include "ui_font.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

// The readings and the setting, as this test sets them.
static PerfStats::Snapshot g_stats;
PerfStats::Snapshot PerfStats::Read() { return g_stats; }
static bool g_setting = false;
bool Settings_PerfPanel() { return g_setting; }
void Settings_SetPerfPanel(bool on) { g_setting = on; }

static int g_fail = 0;
static void Check(bool ok, const std::string& what)
{
    std::printf("  %s %s\n", ok ? "ok  " : "FAIL", what.c_str());
    g_fail += !ok;
}

struct Image
{
    int w, h, scale;
    std::vector<uint8_t> px;
    const uint8_t* At(int x, int y) const { return &px[(size_t(y) * scale * w + size_t(x) * scale) * 4]; }
};

// Whether these words are on the picture, letter by letter, in the font it is drawn with.
static bool Has(const Image& im, const std::string& s)
{
    const int lw = im.w / im.scale, lh = im.h / im.scale;
    for (int y = 0; y + 7 <= lh; ++y)
        for (int x = 0; x + int(s.size()) * 6 - 1 <= lw; ++x)
        {
            bool same = true;
            for (size_t i = 0; i < s.size() && same; ++i)
            {
                const char* bits = UiGlyph(s[i]);
                for (int p = 0; bits && p < 35 && same; ++p)
                {
                    const uint8_t* c = im.At(x + int(i) * 6 + p % 5, y + p / 5);
                    const bool lit = c[0] > 100 || c[1] > 100 || c[2] > 100;   // only text is bright
                    same = lit == (bits[p] == '1');
                }
            }
            if (same)
                return true;
        }
    return false;
}

static std::string g_dump;

static Image Draw(const char* name, int scale, bool bgra, PacingGraph::Info info = {})
{
    Image im;
    im.scale = scale;
    im.w = PacingGraph::LogicalW(info.wide) * scale;
    im.h = PacingGraph::LogicalH(info.wide) * scale;
    im.px.assign(size_t(im.w) * im.h * 4 + 64, 0xCD);   // 64 bytes past the end must stay
    info.refreshHz = 120.0;
    info.capFps = 30;
    PacingGraph::Render(im.px.data(), im.w, im.h, scale, bgra, info);
    bool past = false;
    for (int i = 0; i < 64; ++i)
        past |= im.px[size_t(im.w) * im.h * 4 + i] != 0xCD;
    Check(!past, std::string(name) + ": nothing is written past the picture");
    if (!g_dump.empty())
    {
        std::ofstream o(std::filesystem::path(g_dump) / (std::string(name) + ".ppm"), std::ios::binary);
        o << "P6\n" << im.w << " " << im.h << "\n255\n";
        for (int i = 0; i < im.w * im.h; ++i)
            for (int c = 0; c < 3; ++c)
                o.put(char(im.px[size_t(i) * 4 + (bgra ? 2 - c : c)]));
    }
    return im;
}

int main(int argc, char** argv)
{
    if (argc > 2 && std::string(argv[1]) == "--dump")
        std::filesystem::create_directories(g_dump = argv[2]);
    for (int i = 0; i < 300; ++i)
        PacingGraph::AddSample(i % 40 ? 33.3 : 50.0, PacingGraph::Source::Cpu);

    Check(Has(Draw("measuring", 1, false), "MEASURING..."), "before the first second it says so");

    // The longest numbers each reading can have.
    PerfStats::Snapshot s;
    s.ready = true;
    s.frameMs = 33.3;
    s.ms[PerfStats::GameMain] = 12.3;
    s.ms[PerfStats::GameDraw] = 4.5;
    s.ms[PerfStats::Commands] = 6.7;
    s.ms[PerfStats::Renderer] = 133.7;
    s.ms[PerfStats::Gpu] = 48.9;
    s.cpuPercent = 100.0;
    s.cores = 128;
    s.memoryMb = 12.3 * 1024;
    s.heat = "critical";
    s.lowPower = true;
    s.panelMs = 10.5;
    g_stats = s;
    PacingGraph::Info info;
    for (int variant = 0; variant < 8; ++variant)
    {
        const int scale = variant & 1 ? 2 : 1;
        info.wide = variant & 2;
        info.opacity = variant & 4 ? 50 : 100;
        const std::string name = std::string("full") + (info.wide ? "_wide" : "") +
                                 (scale == 2 ? "_2x" : "") + (info.opacity < 100 ? "_50" : "");
        std::printf("%s\n", name.c_str());
        const Image im = Draw(name.c_str(), scale, scale == 2, info);
        Check(Has(im, "CPU 100% OF 128 CORES  GPU 100%  MEM 12.3 GB"), "the whole machine on one line");
        Check(Has(im, "GAME LOGIC") && Has(im, " 12.3 MS") && Has(im, "RENDERER") &&
                  Has(im, "133.7 MS") && Has(im, " 48.9 MS"),
              "each part and its time");
        Check(Has(im, "HEAT CRITICAL  LOW POWER ON  THIS PANEL 10.5 MS"), "the last line is whole");
        Check(!Has(im, "N/A"), "and nothing is missing");
        // Only the background fades: its corner has the opacity asked for, and the brightest
        // dot of the text is solid.
        const uint8_t back = uint8_t(info.opacity * 255 / 100);
        bool textSolid = true;
        for (size_t i = 0; i < size_t(im.w) * im.h; ++i)
            textSolid &= im.px[i * 4 + 1] < 200 || im.px[i * 4 + 3] == 255;
        Check(im.At(0, 0)[3] == back && textSolid, "the background is as solid as asked, the text always");
    }

    info = {};
    g_stats = PerfStats::Snapshot{};
    g_stats.ready = true;
    g_stats.frameMs = 33.3;
    g_stats.panelMs = 0.2;
    for (double& ms : g_stats.ms)
        ms = -1.0;
    const Image none = Draw("none", 1, false, info);
    Check(Has(none, "CPU N/A  GPU N/A  MEM N/A") && Has(none, "HEAT N/A") && Has(none, "    N/A"),
          "what cannot be measured says N/A");
    Check(!Has(none, "0.0 MS") && !Has(none, "-1.0"), "and shows no number");
    g_stats = s;

    // F6 and the settings row are one switch.
    Check(!PacingGraph::Visible(), "it starts hidden");
    PacingGraph::Toggle();
    Check(PacingGraph::Visible() && g_setting, "F6 shows it and saves that");
    g_setting = false;
    Check(!PacingGraph::Visible(), "the row hides it");

    std::printf("%s (%d failed)\n", g_fail ? "FAIL" : "PASS", g_fail);
    return g_fail ? 1 : 0;
}
