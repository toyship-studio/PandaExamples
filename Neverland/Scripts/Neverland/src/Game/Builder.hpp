#pragma once

#include "World/Shapes.hpp"
#include "World/VoxelWorld.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

class Player;

enum class Tool : uint8_t { Build = 0, Erase = 1, Paint = 2 };

// What a hand holds: a kind, the shape it is placed in and the paint. Which way a block looks is
// not held: it follows from where the player stands and what was touched, as players are used to
// (Builder::placement).
struct Brush {
    Kind kind = Kinds::PLASTER;
    Shape shape = Shape::Cube;
    uint8_t paint = 0;
    bool operator==(const Brush &other) const = default;
};

// The building tools of a player: place, erase, paint, pick, use (a door, a lamp) — each a step
// of the player's own history, which Undo walks back. A step is one or more cell edits: a bed and
// a door are two cells, an arch of roses three (Blocks::parts).
class Builder final {
public:
    explicit Builder(VoxelWorld &world)
        : m_world(world) {}

    // The cell a placement at this hit would fill, and its content; false — nothing goes there.
    // How the block is turned is the rule every player of block games knows:
    //   - a stair and a roof rise away from the player: one walks up them the way one looks;
    //   - a slab, a stair, a roof and a shutter hang from above when put against a ceiling or on
    //     the upper half of a side, and stand on the floor otherwise; a lantern put against a
    //     ceiling hangs from it;
    //   - a slab put onto a slab of its kind makes the full block;
    //   - furniture looks at the player; a door and a thin wall stand across the look;
    //   - what hangs on a wall (a painting, a shelf, a ladder, a vine) has its back on the side
    //     of the block it was put on; a torch put there leans out of the wall, a chain runs out
    //     of it, a shutter stands open against it.
    // Corners of stairs and roofs are not placed: they turn by themselves (World/Shapes.hpp).
    bool placement(const RayHit &hit, const Player &player, const Brush &brush, glm::ivec3 &cell, Cell &content) const;
    bool build(const RayHit &hit, const Player &player, const Brush &brush);
    bool erase(const RayHit &hit);
    bool paint(const RayHit &hit, uint8_t paint);
    // Takes the kind, the shape and the paint of the cell into the brush.
    bool pick(const RayHit &hit, Brush &brush) const;
    // Opens a door, a gate or a shutter, switches a lamp, puts out a flame; false — the cell has
    // nothing to use.
    bool use(const RayHit &hit);
    static bool usable(const Cell &cell);

    // An area: the box between two corners, built of the brush, cleared or painted at once — one
    // step of the history. A corner is what a tap names: the cell a placement would fill (to
    // build) or the cell itself (to erase or paint).
    static constexpr int MAX_AREA = 4096;
    bool areaCorner(const RayHit &hit, Tool tool, glm::ivec3 &corner) const;
    static int areaSize(glm::ivec3 a, glm::ivec3 b);
    bool buildArea(glm::ivec3 a, glm::ivec3 b, const Player &player, const Brush &brush);
    bool eraseArea(glm::ivec3 a, glm::ivec3 b);
    bool paintArea(glm::ivec3 a, glm::ivec3 b, uint8_t paint);

    bool undo();
    bool canUndo() const {
        return !m_history.empty();
    }

    // The shapes a kind may take, in the order of the shape picker.
    static std::vector<Shape> shapesOf(Kind kind);
    static Shape defaultShape(Kind kind);
    // The shape a kind is placed in when this one is asked for: the shape itself, or the kind's
    // own when it does not take it (a corner kept in the hands of an island built before: corners
    // turn by themselves now; a cornice of roof tiles: the shapes of architecture are for the
    // materials they suit).
    static Shape fitShape(Kind kind, Shape shape);
    // A thing of several cells that stands with only its first one — an arch of roses of an
    // island built when it was one cell high — takes its other cells where they are free. The
    // number of cells it took.
    static int completeThings(VoxelWorld &world);

private:
    struct Change {
        glm::ivec3 cell;
        Cell before;
        Cell after;
    };
    using Step = std::vector<Change>;
    bool apply(Step step); // false — no cell changed
    // A block may be put into the cell: it is empty, or holds what gives way — grass, a flower.
    bool givesWay(glm::ivec3 cell) const;
    // The cells of the thing a cell belongs to, the cell itself first.
    void partners(glm::ivec3 cell, const Cell &content, std::vector<glm::ivec3> &out) const;

    VoxelWorld &m_world;
    std::vector<Step> m_history;
};

Facing facingFromYaw(float yaw); // the facing that looks at a player turned by yaw

} // namespace nl
