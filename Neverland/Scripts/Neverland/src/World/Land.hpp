#pragma once

#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

#include <array>
#include <cstdint>

namespace nl {

// The land of an island — the ground: its grass, earth, sand and rock — is not a pile of cubes
// where it lies in the open: its top is a skin that runs smoothly from cell to cell. The cells stay what
// they are — a block is put into a cell and taken out of one, the light goes from cell to cell,
// a save keeps cells —; the skin is how the top of the ground is drawn, walked on and pointed at.
//
// The skin moves the corners of the tops up and down, never aside. A corner of the lattice asks
// to be as high as the tops of the columns around it say together (two columns each way, the
// near ones weighing more): the edge of a drop is rounded off, and a lawn stays as flat as its
// cells. The corners over one another — the one at the foot of a step and the one at its top —
// are one point of the skin: they meet where the lower one asks to be, and the step is a slope.
// A corner goes no farther than RISE over its place in the lattice and FALL under it: the skin
// of a cell stays in the cell and in the lower half of the one over it. So two corners always
// meet; of three — the ground a cell higher both ways — the two upper ones do, and a bank of
// half a cell is left under them: the steepest ground shows its earth.
//
// What is built holds the ground: a corner that a block, a thing or the trunk of a tree touches
// stays where the lattice has it. So everything built stands on flat ground and meets it in the
// faces of its cells — a face between a block and the ground is hidden as between two blocks —,
// and nothing has to know the skin but what lies in the open on it: a plant, a body. And the
// ground rises over a corner only where a body has the room to stand higher: under a low
// ceiling the foot of a step stays where the cells have it, and its top comes all the way down.
class Land final {
public:
    static constexpr float RISE = 0.5f;
    static constexpr float FALL = 1.f;
    // How many corners right under a corner, and right over it, can be one point of the skin
    // with it.
    static constexpr int STACK = 2;

    // A cell of the ground: earth of a kind, as a whole block.
    static bool is(const Cell &cell);
    // A cell that holds the corners it touches: anything but the air, the ground and a plant in it.
    static bool holds(const Cell &cell);
    // What a cell is to the skin: ground, something that holds it, something in the way of a
    // body. An edit that leaves this as it was leaves the skin as it was.
    static constexpr uint8_t GROUND = 1, HOLDS = 2, SOLID = 4;
    static uint8_t part(const Cell &cell);

    // The height of the skin at a corner of the lattice — (x, y, z) is the low corner of the cell
    // (x, y, z). It is `y` where the corner is not one of a top of the ground, or is held.
    static float corner(const VoxelWorld &world, int x, int y, int z);

    // The top of a cell of the ground: the heights of its four corners over the floor of the
    // cell, in the order (x, z), (x + 1, z), (x, z + 1), (x + 1, z + 1).
    using Top = std::array<float, 4>;
    // false — the cell has no top of its own: it is not ground, or ground lies on it.
    static bool top(const VoxelWorld &world, int x, int y, int z, Top &top);
    // A top is two triangles, folded along the diagonal whose ends are nearer in height:
    // true — the one from (x, z) to (x + 1, z + 1).
    static bool foldedAlongFirst(const Top &top);
    // The height of a top over a point of its cell (u along X, v along Z, 0..1 each).
    static float topAt(const Top &top, float u, float v);
    // The highest point of a top over a rectangle of its cell.
    static float topOver(const Top &top, float u0, float v0, float u1, float v1);
    // Where a ray meets a top between two distances along it (the ray in the space of the cell);
    // false — nowhere.
    static bool rayTop(const Top &top, glm::vec3 origin, glm::vec3 direction, float from, float to, float &distance);

    // How high a thing stands that stands on the cell (x, y, z), over a point of the world: on
    // the skin where the cell is ground with a top of its own, on the top of the cell otherwise.
    static float standing(const VoxelWorld &world, int x, int y, int z, float pointX, float pointZ);

    // The corners a change of one cell can move, with their heights. Taken before and after an
    // edit that changes what the cell is to the skin (`part`), two of them tell what of the skin
    // did change: the chunks that draw it are meshed again with the cell (VoxelWorld::edit).
    struct Patch {
        static constexpr int WIDE = 4; // along X and Z
        static constexpr int HIGH = 6;
        std::array<float, WIDE * WIDE * HIGH> heights;
    };
    static void patch(const VoxelWorld &world, int x, int y, int z, Patch &out);
    // The box of the corners that differ between two patches of the cell (x, y, z), inclusive;
    // false — none does.
    static bool moved(const Patch &before, const Patch &after, int x, int y, int z, glm::ivec3 &low, glm::ivec3 &high);

    // The corners of a world, remembered while its cells stay as they are: a body asks for the
    // same few of them many times a frame.
    class Memory final {
    public:
        float corner(const VoxelWorld &world, int x, int y, int z);
        bool top(const VoxelWorld &world, int x, int y, int z, Top &top);

    private:
        struct Entry {
            int x = 0, y = -1, z = 0; // y < 0 — nothing is kept here
            float height = 0.f;
        };
        std::array<Entry, 256> m_entries;
        uint32_t m_world = 0;
        uint32_t m_revision = 0;
    };
};

} // namespace nl
