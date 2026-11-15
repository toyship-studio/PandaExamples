#pragma once

#include "World/Models.hpp"
#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <unordered_map>
#include <vector>

namespace nl {

glm::ivec3 facingVector(Facing facing);

// Many cells that stand together without a world, found by their place: what is built on an
// island, for its picture.
using CellMap = std::unordered_map<int64_t, Cell>;
inline int64_t cellKey(glm::ivec3 at) {
    return (static_cast<int64_t>(at.y + 4096) << 40) | (static_cast<int64_t>(at.z + 4096) << 20) | static_cast<int64_t>(at.x + 4096);
}

// The cells around a cell, as the rules of the shapes ask for them: those of the world, those of
// cells that stand together for a picture — a few (Mesher::meshScene) or many, found by their
// place —, or none.
class Around final {
public:
    Around() = default;
    Around(const VoxelWorld &world, glm::ivec3 cell)
        : m_world(&world)
        , m_cell(cell) {}
    Around(const std::vector<CellEdit> &scene, glm::ivec3 cell)
        : m_scene(&scene)
        , m_cell(cell) {}
    Around(const CellMap &map, glm::ivec3 cell)
        : m_map(&map)
        , m_cell(cell) {}

    Cell operator()(glm::ivec3 offset) const {
        const glm::ivec3 at = m_cell + offset;
        if (m_world != nullptr) { return m_world->get(at.x, at.y, at.z); }
        if (m_map != nullptr) {
            const auto found = m_map->find(cellKey(at));
            return found != m_map->end() ? found->second : Cell();
        }
        if (m_scene != nullptr) {
            for (const CellEdit &edit : *m_scene) {
                if (edit.x == at.x && edit.y == at.y && edit.z == at.z) { return edit.cell; }
            }
        }
        return Cell();
    }
    // One cell by itself — the picture of a block on a button: a shape that is made by its
    // neighbours shows how it stands in a row.
    bool alone() const {
        return m_world == nullptr && m_map == nullptr && (m_scene == nullptr || m_scene->size() < 2);
    }
    // The same cells, asked from the cell at `offset`.
    Around at(glm::ivec3 offset) const {
        Around moved = *this;
        moved.m_cell += offset;
        return moved;
    }
    glm::ivec3 cell() const {
        return m_cell;
    }
    const VoxelWorld *world() const {
        return m_world;
    }

private:
    const VoxelWorld *m_world = nullptr;
    const std::vector<CellEdit> *m_scene = nullptr;
    const CellMap *m_map = nullptr;
    glm::ivec3 m_cell{0};
};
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
// own kind of upside down; the moldings — a cornice, a belt — turn the same way, each with its kind.
enum class StairForm : uint8_t { Straight, OuterLeft, OuterRight, InnerLeft, InnerRight };

template<typename At> // At: Cell(glm::ivec3 offset from the cell)
StairForm stairFormOf(const Cell &self, At &&at) {
    const Shape family = self.shape();
    if (family != Shape::Stair && family != Shape::Slope && family != Shape::Cornice && family != Shape::Belt) { return StairForm::Straight; }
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

// A cornice (Shape::Cornice) is steps that come out of the wall behind it: each a band between
// two heights, as deep from the back of the cell as `depth`. They are written as the foot of a
// wall — the deepest at the ground; a cell that is upside down is the cornice under a roof. The
// form is the one of a stair in its place (StairForm): around an outer corner a band is a square
// in that corner, in an inner one it runs along both walls.
struct CorniceBand {
    float y0, y1, depth;
};
inline constexpr CorniceBand CORNICE_BANDS[] = {
    {0.f, 0.20f, 1.f}, {0.20f, 0.34f, 0.84f}, {0.34f, 0.54f, 0.56f}, {0.54f, 0.70f, 0.42f}, {0.70f, 0.82f, 0.30f},
};
// The row of teeth stands on the third band, between these heights, out to this depth.
inline constexpr CorniceBand CORNICE_TEETH = {0.37f, 0.51f, 0.72f};
// A band in the cell facing north (the wall at +Z, the left of one who looks at it from the
// front at +X), for the form.
void bandBoxes(StairForm form, const CorniceBand &band, std::vector<Box> &out);

// A gate that stands in the line of a neighbour on its side `side`: what a fence and a rail run into.
bool gateInLine(const Cell &neighbour, int side);

// A balustrade (Shape::Balustrade) joins the neighbour on its side `side` when that is something a
// rail can end at: another balustrade, a fence, a post, a column, a thin wall, a lattice, a full
// block, a gate in its line.
bool joinsRail(const Cell &neighbour, int side);

template<typename At> // At: Cell(glm::ivec3 offset from the cell)
uint8_t railJoinsOf(At &&at) {
    uint8_t joins = 0;
    for (int side = 0; side < 4; side++) {
        if (joinsRail(at(facingVector(static_cast<Facing>(side))), side)) { joins = static_cast<uint8_t>(joins | (1 << side)); }
    }
    return joins;
}
// A row passes through the cell: joined at two opposite sides and at no other. Such a cell has
// no post of its own.
inline bool railPasses(uint8_t joins) {
    return joins == (WallJoin::EAST | WallJoin::WEST) || joins == (WallJoin::NORTH | WallJoin::SOUTH);
}

// A lattice (Shape::Lattice) joins what a thin wall joins, the same way; one that joins nothing
// stands across the look of the player who put it — a piece of a row, not a lone post.
template<typename At> // At: Cell(glm::ivec3 offset from the cell)
uint8_t latticeJoinsOf(const Cell &self, At &&at) {
    const uint8_t joins = wallJoinsOf(at);
    if (joins != 0) { return joins; }
    return (static_cast<int>(self.facing()) & 1) != 0 ? static_cast<uint8_t>(WallJoin::NORTH | WallJoin::SOUTH) : WallJoin::ROW;
}
// The slats of a lattice: four across the height of a cell and four along its width, so cells in
// a row and one on another make one even grid. Half the side of a slat; the upright ones are a
// little thinner and lie inside the others.
inline constexpr float LATTICE_SLAT = 0.03f;
inline constexpr float LATTICE_UPRIGHT = 0.02f;

// ---- the shapes of architecture

// A column, a pilaster, a pier and a pedestal grow by the cells they are stacked of: where a cell
// of the same shape — for a pilaster and a half column, on the same wall — is over a cell, it has
// no capital; where one is under it, no base.
template<typename At> // At: Cell(glm::ivec3 offset from the cell)
bool stackedOn(const Cell &self, At &&at, int up) {
    const Cell n = at(glm::ivec3(0, up, 0));
    if (n.isAir() || n.shape() != self.shape() || n.engaged() != self.engaged()) { return false; }
    return !(Blocks::shape(self.shape()).onWall || self.engaged()) || n.facing() == self.facing();
}

// An obelisk tapers over the whole pile of its cells: how many of them are under this one, and
// how many the pile has.
template<typename At> // At: Cell(glm::ivec3 offset from the cell)
void pileOf(const Cell &self, At &&at, int &under, int &whole) {
    const auto same = [&](int up) {
        const Cell n = at(glm::ivec3(0, up, 0));
        return !n.isAir() && n.shape() == self.shape();
    };
    under = 0;
    while (under < FIGURE_ROWS && same(-(under + 1))) { under++; }
    int over = 0;
    while (over < FIGURE_ROWS && same(over + 1)) { over++; }
    whole = under + over + 1;
}
// Half the width of an obelisk at a height of its pile, in cells: it narrows to the foot of its
// point — the last half cell — and ends there in a point.
inline constexpr float OBELISK_FOOT = 0.36f, OBELISK_NECK = 0.2f;
inline float obeliskHalf(float height, int whole) {
    const float neck = static_cast<float>(whole) - 0.5f;
    if (height >= neck) { return OBELISK_NECK * std::max(0.f, (static_cast<float>(whole) - height) * 2.f); }
    return OBELISK_FOOT + (OBELISK_NECK - OBELISK_FOOT) * height / neck;
}

// A dressed block — an architrave, a frieze, a pedestal, a rusticated block — shows its bands and
// its joints on the sides that are free. Where a full block or a block of its own shape stands
// next to it, it goes on flush: a row of them is one beam, a wall of them one wall. The bits are
// the sides of the world, as for a thin wall (WallJoin), and two more for what is over and under it.
namespace WallJoin {
    inline constexpr uint8_t ABOVE = 16, BELOW = 32;
} // namespace WallJoin

template<typename At> // At: Cell(glm::ivec3 offset from the cell)
uint8_t dressedJoinsOf(const Cell &self, At &&at) {
    const auto joined = [&](glm::ivec3 offset) {
        const Cell n = at(offset);
        return !n.isAir() && (n.shape() == self.shape() || Blocks::isFullOpaque(n.kind, n.shape()));
    };
    uint8_t joins = 0;
    for (int side = 0; side < 4; side++) {
        if (joined(facingVector(static_cast<Facing>(side)))) { joins = static_cast<uint8_t>(joins | (1 << side)); }
    }
    if (joined(glm::ivec3(0, 1, 0))) { joins |= WallJoin::ABOVE; }
    if (joined(glm::ivec3(0, -1, 0))) { joins |= WallJoin::BELOW; }
    return joins;
}

// The steps of a belt (Shape::Belt), as the bands of a cornice.
inline constexpr float BELT_HEIGHT = 0.25f, BELT_DEPTH = 0.25f;

// How thick a shutter is: the slab it is when it lies, and when it stands at the back of its cell.
inline constexpr float SHUTTER_THICK = 3.f / 16.f;

// How the model of a cell stands in it, in the space of the cell facing north. A thing that was
// opened is swung: a door and a gate around the hinge to the side of the cell, a shutter up
// against the back of the cell — or down, when it lies under the ceiling. A thing that hangs — a
// lantern put against a ceiling, a shutter put high — is lifted until its top is the top of the
// cell.
struct ModelPose {
    Opening open = Opening::None; // swung open this way
    bool high = false;            // the cell is upside down: the thing is up under the ceiling
    float lift = 0.f;
    glm::vec3 point(glm::vec3 p) const;
    glm::vec3 normal(glm::vec3 n) const;
};
ModelPose modelPose(const Cell &cell);

// The boxes of a cell in its own space (0..1): what a ray picks and what a player bumps into, as
// the cells around make it — the corner of a stair, the joins of a thin wall, the piece of an
// arch. A roof is two steps for both: a player walks up a roof like up stairs.
void cellBoxes(const Around &around, const Cell &cell, std::vector<Box> &out);
// The same for a cell of the world.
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
