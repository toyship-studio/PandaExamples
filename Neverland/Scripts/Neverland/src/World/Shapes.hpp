#pragma once

#include "World/Models.hpp"
#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

glm::ivec3 facingVector(Facing facing);
// Where a cell of a thing of several cells (Blocks::parts) stands from the first cell of the
// thing turned to `facing`: up by its partY, behind it by its partZ.
glm::ivec3 partOffset(Kind kind, Facing facing);

// How a stair or a roof stands among its neighbours. It is not kept in the cell: it follows from
// the cells around, every time it is asked for — so a corner turns when the third stair comes and
// turns back when one goes, by itself.
//
// The rule is the one players know. A stair has a low side (its front) and a high side. When the
// stair behind its high side stands across it, this one becomes an OUTER corner: only the quarter
// between the two high sides stays high. When the stair before its low side stands across it,
// this one becomes an INNER corner: its high half and a quarter more. Left and right are seen
// walking up the stair. A corner is not made where the cell on its other side continues this
// stair straight: a row stays a row. Stairs turn with stairs and roofs with roofs, each with its
// own kind of upside down.
enum class StairForm : uint8_t { Straight, OuterLeft, OuterRight, InnerLeft, InnerRight };

template<typename At> // At: Cell(glm::ivec3 offset from the cell)
StairForm stairFormOf(const Cell &self, At &&at) {
    const Shape family = self.shape();
    if (family != Shape::Stair && family != Shape::Slope) { return StairForm::Straight; }
    // The direction of the high side of a cell, as a facing: against its front.
    const auto high = [](const Cell &c) { return (static_cast<int>(c.facing()) + 2) & 3; };
    const auto kin = [&](const Cell &c) { return !c.isAir() && c.shape() == family && c.flipped() == self.flipped(); };
    const auto step = [](int direction) { return facingVector(static_cast<Facing>(direction & 3)); };
    const int h = high(self);
    const int left = (h + 3) & 3; // a quarter turn counter-clockwise seen from above
    // The cell on that side does not carry this very stair on.
    const auto free = [&](int direction) {
        const Cell n = at(step(direction));
        return !(kin(n) && high(n) == h);
    };
    const Cell behind = at(step(h));
    if (kin(behind)) {
        const int d = high(behind);
        if (((d ^ h) & 1) != 0 && free(d + 2)) { return d == left ? StairForm::OuterLeft : StairForm::OuterRight; }
    }
    const Cell before = at(step(h + 2));
    if (kin(before)) {
        const int d = high(before);
        if (((d ^ h) & 1) != 0 && free(d)) { return d == left ? StairForm::InnerLeft : StairForm::InnerRight; }
    }
    return StairForm::Straight;
}

StairForm stairForm(const VoxelWorld &world, int x, int y, int z, const Cell &cell);

// How a thin wall (Shape::Panel) stands among its neighbours: the way a fence does, at its full
// height. A pillar in the middle of the cell, and a wall from it toward every neighbour it
// joins: another thin wall, a fence, a post, a full block, a window or a door that stands in its
// line. Like the corners of stairs it is not kept in the cell and follows from the cells around:
// a row is a wall, two rows meet in a corner or cross, a wall alone is a pillar. It does not
// turn: the bits are the sides of the world — 1 north (−Z), 2 east (+X), 4 south (+Z), 8 west (−X).
namespace WallJoin {
    inline constexpr uint8_t NORTH = 1, EAST = 2, SOUTH = 4, WEST = 8;
    inline constexpr uint8_t ROW = EAST | WEST; // a wall with no world around it: the picture of the shape
} // namespace WallJoin

// A thin wall joins the neighbour on its side `side` (0 north, 1 east, 2 south, 3 west).
bool joinsWall(const Cell &neighbour, int side);

template<typename At> // At: Cell(glm::ivec3 offset from the cell)
uint8_t wallJoinsOf(At &&at) {
    uint8_t joins = 0;
    for (int side = 0; side < 4; side++) {
        if (joinsWall(at(facingVector(static_cast<Facing>(side))), side)) { joins = static_cast<uint8_t>(joins | (1 << side)); }
    }
    return joins;
}

// The boxes of a thin wall with these joins, in the space of its cell: what is drawn, picked and
// bumped into.
void wallBoxes(uint8_t joins, std::vector<Box> &out);

// An open door: its slab swung around the hinge to the side of the cell (cell space, the door
// facing north).
glm::vec3 doorOpened(glm::vec3 point);
glm::vec3 doorOpenedNormal(glm::vec3 normal);

// The boxes of a cell in its own space (0..1): what a ray picks and what a player bumps into.
// A roof is two steps for both — a player walks up a roof like up stairs. `form` and `joins` are
// what the neighbours make of a stair, a roof and a thin wall.
void cellBoxes(const Cell &cell, std::vector<Box> &out, StairForm form = StairForm::Straight, uint8_t joins = WallJoin::ROW);
// The same for a cell of the world, with the form its neighbours give it.
void cellBoxesAt(const VoxelWorld &world, int x, int y, int z, std::vector<Box> &out);

struct RayHit {
    glm::ivec3 cell{0};
    glm::ivec3 normal{0}; // the side of the cell the ray came through: where a new block goes
    glm::vec3 point{0.f};
    float distance = 0.f;
};

// The first cell along the ray within `maxDistance` whose boxes the ray meets. Plants are picked
// too (`plants` false skips them: a placement looks through grass).
bool raycast(const VoxelWorld &world, glm::vec3 origin, glm::vec3 direction, float maxDistance, RayHit &hit, bool plants = true);

} // namespace nl
