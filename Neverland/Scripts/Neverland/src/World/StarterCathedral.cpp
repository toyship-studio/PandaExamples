#include "World/StarterPlan.hpp"

#include "World/IslandGenerator.hpp"

namespace nl::Starters {

namespace {
    constexpr int G = IslandGenerator::GROUND;
    constexpr int CX = IslandGenerator::CENTER_X, CZ = IslandGenerator::CENTER_Z;
    constexpr int X0 = CX - 7, X1 = CX + 7, Z0 = CZ - 16, Z1 = CZ - 2; // the walls of the church
    constexpr int WALL = 10;                                          // how high they stand
    constexpr int ROOF = G + WALL + 1;                                // the roof the drums stand on
    constexpr int SPAWN = 34;                                         // a player appears this far south of the middle of the island

    // A head of the church: an onion of gold with a cross on it, a cell wider all around than
    // what carries it — a drum with narrow windows `half` cells from its middle to its side, or,
    // when `half` is nothing, a thin neck. Two onions must not touch: cells of one shape that
    // touch are one figure, and five heads grown together are a heap of blocks.
    void head(Plan &plan, int x, int z, int half, int drum) {
        using namespace Kinds;
        if (half > 0) {
            plan.figure({x - half, ROOF + 1, z - half}, {x + half, ROOF + drum, z + half}, PLASTER, Shape::RoundWall);
            for (const glm::ivec2 d : {glm::ivec2(half, 0), glm::ivec2(-half, 0), glm::ivec2(0, half), glm::ivec2(0, -half)}) {
                plan.fill({x + d.x, ROOF + 2, z + d.y}, {x + d.x, ROOF + drum - 1, z + d.y}, GLASS, Shape::Panel);
            }
        } else {
            plan.fill({x, ROOF + 1, z}, {x, ROOF + drum, z}, PLASTER, Shape::Column);
        }
        const int onion = 2 * half + 4;
        plan.figure({x - half - 1, ROOF + drum + 1, z - half - 1}, {x + half + 1, ROOF + drum + onion, z + half + 1}, BRASS, Shape::DomeOnion);
        plan.put(x, ROOF + drum + onion + 1, z, BRASS, Shape::CrossFinial, Facing::South);
    }

    // A side of the church that runs west to east at `z`, `out` the way out of it: flat columns
    // on the wall, a cornice over them, and three gables on the wall — a keel, a round one, a keel.
    void front(Plan &plan, int z, int out) {
        using namespace Kinds;
        const Facing looks = out > 0 ? Facing::South : Facing::North;
        for (int x : {X0, X0 + 5, X1 - 5, X1}) { plan.fill({x, G + 1, z + out}, {x, G + WALL - 1, z + out}, PLASTER, Shape::Pilaster, looks); }
        plan.figure({X0, ROOF, z}, {X0 + 4, ROOF + 2, z}, PLASTER, Shape::GableKeel);
        plan.figure({X0 + 5, ROOF, z}, {X1 - 5, ROOF + 2, z}, PLASTER, Shape::GableRound);
        plan.figure({X1 - 4, ROOF, z}, {X1, ROOF + 2, z}, PLASTER, Shape::GableKeel);
        for (int x : {X0 + 2, X1 - 2}) { plan.fill({x, G + 5, z}, {x, G + 7, z}, GLASS, Shape::Panel); }
    }

    // The same for a side that runs north to south at `x`.
    void flank(Plan &plan, int x, int out) {
        using namespace Kinds;
        const Facing looks = out > 0 ? Facing::East : Facing::West;
        for (int z : {Z0, Z0 + 5, Z1 - 5, Z1}) { plan.fill({x + out, G + 1, z}, {x + out, G + WALL - 1, z}, PLASTER, Shape::Pilaster, looks); }
        plan.figure({x, ROOF, Z0}, {x, ROOF + 2, Z0 + 4}, PLASTER, Shape::GableKeel);
        plan.figure({x, ROOF, Z0 + 5}, {x, ROOF + 2, Z1 - 5}, PLASTER, Shape::GableRound);
        plan.figure({x, ROOF, Z1 - 4}, {x, ROOF + 2, Z1}, PLASTER, Shape::GableKeel);
        for (int z : {Z0 + 2, (Z0 + Z1) / 2, Z1 - 2}) { plan.fill({x, G + 5, z}, {x, G + 7, z}, GLASS, Shape::Panel); }
    }

    // The church: a white cube whose every side ends in three gables, five heads of gold over
    // it, three round ends behind the altar and a porch on bellied columns before the door.
    void church(Plan &plan) {
        using namespace Kinds;
        plan.fill({X0, G, Z0}, {X1, G, Z1}, CHECKER_TILES);
        for (int y = G + 1; y <= G + WALL; y++) { plan.rim(X0, Z0, X1, Z1, y, PLASTER); }
        plan.fill({X0 + 1, G + 1, Z0 + 1}, {X1 - 1, G + WALL, Z1 - 1}, AIR);
        plan.rim(X0 - 1, Z0 - 1, X1 + 1, Z1 + 1, G + WALL, PLASTER, Shape::Cornice, true);
        front(plan, Z1, 1);
        front(plan, Z0, -1);
        flank(plan, X0, -1);
        flank(plan, X1, 1);
        // The roof, open under the great drum: its windows light the church.
        const int mx = CX, mz = (Z0 + Z1) / 2;
        plan.fill({X0 + 1, ROOF, Z0 + 1}, {X1 - 1, ROOF, Z1 - 1}, SMOOTH_STONE);
        plan.fill({mx - 1, ROOF, mz - 1}, {mx + 1, ROOF, mz + 1}, AIR);
        head(plan, mx, mz, 2, 5);
        for (int x : {X0 + 2, X1 - 2}) {
            for (int z : {Z0 + 2, Z1 - 2}) { head(plan, x, z, 0, 3); }
        }
        // Four pillars under the great drum, the screen of pictures before the altar, candles.
        for (int x : {mx - 3, mx + 3}) {
            for (int z : {mz - 3, mz + 3}) { plan.fill({x, G + 1, z}, {x, G + WALL, z}, PLASTER, Shape::Pier); }
        }
        const int screen = Z0 + 4;
        plan.fill({X0 + 1, G + 1, screen}, {X1 - 1, G + 5, screen}, PLANKS_DARK);
        plan.fill({mx, G + 1, screen}, {mx, G + 3, screen}, AIR);
        for (int x = X0 + 2; x <= X1 - 2; x += 2) {
            if (x != mx) { plan.model(x, G + 3, screen + 1, PAINTING, Facing::South); }
        }
        for (int x : {mx - 2, mx + 2}) {
            plan.put(x, G + 1, screen + 2, BRASS, Shape::Pedestal);
            plan.model(x, G + 2, screen + 2, CANDLE);
        }
        plan.put(mx, G + WALL - 2, mz, LANTERN, Shape::Model, Facing::South, 0, true);
        plan.fill({mx, G + WALL - 1, mz}, {mx, G + WALL, mz}, METAL, Shape::Post);
        // The round ends behind the altar.
        for (const glm::ivec2 apse : {glm::ivec2(mx, 2), glm::ivec2(mx - 5, 1), glm::ivec2(mx + 5, 1)}) {
            const int half = apse.y, deep = half + 1;
            plan.fill({apse.x - half + 1, G + 1, Z0}, {apse.x + half - 1, G + 6, Z0}, AIR);
            plan.fill({apse.x - half, G, Z0 - deep}, {apse.x + half, G, Z0 - 1}, CHECKER_TILES);
            plan.figure({apse.x - half, G + 1, Z0 - deep}, {apse.x + half, G + 7, Z0 - 1}, PLASTER, Shape::RoundWall);
            plan.figure({apse.x - half, G + 8, Z0 - deep}, {apse.x + half, G + 8 + half - 1, Z0 - 1}, BRASS, Shape::Dome);
        }
        // The door under a keel arch, and the porch: bellied columns under a tent, steps before it.
        plan.fill({mx - 1, G + 1, Z1}, {mx + 1, G + 6, Z1}, AIR);
        plan.figure({mx - 1, G + 4, Z1}, {mx + 1, G + 6, Z1}, PLASTER, Shape::ArchKeel);
        plan.fill({mx - 2, G + 1, Z1 + 1}, {mx + 2, G + 1, Z1 + 4}, SMOOTH_STONE);
        plan.fill({mx - 2, G + 1, Z1 + 5}, {mx + 2, G + 1, Z1 + 5}, SMOOTH_STONE, Shape::Stair, Facing::South);
        for (int x : {mx - 2, mx + 2}) {
            for (int z : {Z1 + 1, Z1 + 4}) { plan.fill({x, G + 2, z}, {x, G + 4, z}, BRICK_WHITE, Shape::ColumnBulb); }
        }
        plan.fill({mx - 2, G + 5, Z1 + 1}, {mx + 2, G + 5, Z1 + 4}, PLASTER);
        plan.figure({mx - 2, G + 6, Z1 + 1}, {mx + 2, G + 9, Z1 + 5}, ROOF_LIGHT, Shape::Tent);
    }

    // The bell tower beside the church: the bells behind keel arches, a tent of white stone
    // over them and a small head of gold on its point.
    void belfry(Plan &plan) {
        using namespace Kinds;
        const int BX0 = CX - 17, BX1 = CX - 13, BZ0 = CZ - 4, BZ1 = CZ, top = G + 12;
        const int bx = (BX0 + BX1) / 2, bz = (BZ0 + BZ1) / 2;
        for (int y = G + 1; y <= top; y++) { plan.rim(BX0, BZ0, BX1, BZ1, y, PLASTER); }
        plan.fill({BX0 + 1, G + 1, BZ0 + 1}, {BX1 - 1, top, BZ1 - 1}, AIR);
        plan.fill({bx, G + 1, BZ1}, {bx, G + 3, BZ1}, AIR);
        plan.fill({BX0 + 1, G + 7, BZ0 + 1}, {BX1 - 1, G + 7, BZ1 - 1}, PLANKS_DARK);
        for (int z : {BZ0, BZ1}) {
            plan.fill({bx - 1, G + 8, z}, {bx + 1, top - 1, z}, AIR);
            plan.figure({bx - 1, top - 2, z}, {bx + 1, top - 1, z}, PLASTER, Shape::ArchKeel);
        }
        for (int x : {BX0, BX1}) {
            plan.fill({x, G + 8, bz - 1}, {x, top - 1, bz + 1}, AIR);
            plan.figure({x, top - 2, bz - 1}, {x, top - 1, bz + 1}, PLASTER, Shape::ArchKeel);
        }
        plan.rim(BX0 - 1, BZ0 - 1, BX1 + 1, BZ1 + 1, top, PLASTER, Shape::Cornice, true);
        plan.figure({BX0, top + 1, BZ0}, {BX1, top + 8, BZ1}, BRICK_WHITE, Shape::Tent);
        plan.figure({bx - 1, top + 9, bz - 1}, {bx + 1, top + 11, bz + 1}, BRASS, Shape::DomeOnion);
        plan.put(bx, top + 12, bz, BRASS, Shape::CrossFinial, Facing::South);
    }
} // namespace

// A white church with five heads of gold: every side of it ends in three gables, round ends
// stand behind its altar and a porch on bellied columns before its door; a bell tower under a
// tent beside it. A fence with a gate goes around the yard; a player appears on the path.
void cathedral(Plan &plan) {
    using namespace Kinds;
    church(plan);
    belfry(plan);
    const int FX0 = CX - 22, FX1 = CX + 14, FZ0 = Z0 - 10, FZ1 = Z1 + 16;
    plan.rim(FX0, FZ0, FX1, FZ1, G + 1, PLANKS_WHITE, Shape::Fence);
    plan.model(CX, G + 1, FZ1, GATE, Facing::South);
    for (int z = Z1 + 6; z <= CZ + SPAWN + 1; z++) {
        plan.put(CX, G, z, PATH);
        plan.put(CX, G + 1, z, AIR);
    }
    for (int x : {CX - 3, CX + 3}) {
        plan.model(x, G + 1, Z1 + 9, GARDEN_LAMP);
        plan.model(x, G + 1, Z1 + 12, BENCH, x < CX ? Facing::East : Facing::West);
    }
    const Kind flowers[3] = {FLOWER_DAISY, FLOWER_SUNNY, FLOWER_BLUEBELL};
    for (int x = FX0 + 2; x <= FX1 - 2; x += 2) {
        if (std::abs(x - CX) > 2) { plan.put(x, G + 1, FZ1 - 1, flowers[(x - FX0) / 2 % 3], Shape::Cross); }
    }
}

glm::vec3 cathedralSpawn() {
    return glm::vec3(static_cast<float>(CX) + 0.5f, static_cast<float>(G + 1), static_cast<float>(CZ + SPAWN) + 0.5f);
}

} // namespace nl::Starters
