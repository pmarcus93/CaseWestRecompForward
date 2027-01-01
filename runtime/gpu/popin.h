#pragma once
// WHICH OBJECTS POP IN. CW_VK_POPIN=<dir> follows every mesh of the scene from frame to frame and
// reports the ones that start being drawn in the middle of a shot, with a picture of before and after.
//
// WHY. "A box popped into a cutscene" cannot be acted on: a player sees it for an instant, and the
// causes need opposite fixes. So each report names the one that its evidence fits:
//
//   renderer   the title drew it and WE left it out, while its pipeline was being built
//   swap       another mesh left the same place in the same frame: a detail level changed
//   side       it starts at or beyond the edge of the title's own 16:9 view, on a wider screen
//   middle     it starts inside that view: the title's draw distance or streaming, or a real entrance
//
// WHAT IT CANNOT TELL. Something that comes out from behind a wall, and a prop that a script puts
// there, are also "middle". The list is a list of candidates, and the picture decides.
//
// A camera cut changes everything at once, so a new shot is a new baseline. An object that is drawn
// for a few frames only (a particle, a muzzle flash) is dropped.
//
// Tracker has no Vulkan and no guest memory in it: tools/popin_test.cpp checks it.
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace Popin
{
enum class Cause : uint8_t { Renderer, Swap, Side, Middle };
const char* CauseName(Cause c);

// How far the box can be trusted. Approx: a skinned mesh or a batch, placed by its first matrix.
enum class Place : uint8_t { None, Approx, Exact };

// One draw. The box is in the picture's own coordinates: -1..1 both ways, y up.
struct Sight
{
    uint64_t mesh = 0;
    uint64_t vs = 0, ps = 0;
    uint32_t indexCount = 0;
    float x0 = 0, y0 = 0, x1 = 0, y1 = 0;
    Place place = Place::None;
    bool skipped = false;       // we did not draw it
};

struct Camera
{
    float eye[3] = {}, forward[3] = {};
    float zoom = 0;
    bool known = false;
};

struct Event
{
    uint64_t frame = 0;
    uint32_t shotAge = 0;       // frames since the last cut
    uint32_t skippedFrames = 0; // Renderer only
    Cause cause = Cause::Middle;
    Sight sight;
    float area = -1;            // share of the picture, 0..1; -1 = not placed
    bool again = false;         // this mesh was already on screen earlier in the shot
};

class Tracker
{
public:
    void See(const Sight& s) { m_now.push_back(s); }
    // `innerX`: where the title's 16:9 view ends in the picture, 1 when the picture is 16:9.
    void EndFrame(uint64_t frame, const Camera& camera, float innerX, std::vector<Event>& out);
    uint64_t Cuts() const { return m_cuts; }

private:
    struct Mesh
    {
        uint64_t lastDrawn = 0;
        uint64_t shotSeen = 0;          // the shot it was last drawn in
        uint32_t skipped = 0;           // frames in a row that we left it out
        std::vector<Sight> boxes;       // of the last frame it was drawn in
    };
    struct Pending
    {
        Event e;
        uint32_t seen = 0, frames = 0;
    };
    std::vector<Sight> m_now;
    std::unordered_map<uint64_t, Mesh> m_meshes;
    std::vector<Pending> m_pending;
    Camera m_camera;
    uint64_t m_shot = 1, m_shotStart = 0, m_cuts = 0;
    bool m_any = false;
};

// The instrument around it. Everything but NoteFile runs on the thread that makes the renderer calls.
bool Armed();
void See(const Sight& s);
void EndFrame(uint64_t frame, const Camera& camera, float innerX, int flow, bool cutscene);
// A finished picture, 4 bytes a pixel. Frames arrive a little after their EndFrame.
void Pixels(uint64_t frame, const uint8_t* px, uint32_t w, uint32_t h);
// The last cutscene file the title opened names the scene in the report. Any thread.
void NoteFile(const std::string& guestPath);
}   // namespace Popin
