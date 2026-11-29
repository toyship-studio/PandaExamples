#include "World/StarterPlan.hpp"

#include "World/IslandGenerator.hpp"

namespace nl::Starters {

namespace {
    constexpr int G = IslandGenerator::GROUND;
    constexpr int CX = IslandGenerator::CENTER_X, CZ = IslandGenerator::CENTER_Z;
    constexpr int WALL = 11;                    // how high the walls of the nave stand
    constexpr int SPRING = 7;                   // where its arches and vaults begin
    constexpr int NORTH = CZ - 22, SOUTH = CZ;  // the nave inside, from its first row to its last
    constexpr int BAY = 5;                      // the rows of a bay; an arch stands between two
    constexpr int TOWER = 26;                   // how high the walls of the tower stand
    constexpr int SPAWN = 40;                   // a player appears this far south of the middle of the island

    // A window with a pointed head in a wall that runs north to south, `z` its middle row: glass
    // below, the head open.
    void window(Plan &plan, int x, int z, int sill, int head) {
        using namespace Kinds;
        plan.fill({x, sill, z - 1}, {x, head + 2, z + 1}, AIR);
        plan.figure({x, head, z - 1}, {x, head + 2, z + 1}, STONE_BRICK, Shape::ArchPointed);
        plan.fill({x, sill, z - 1}, {x, head - 1, z + 1}, GLASS, Shape::Panel);
    }

    // A buttress against a wall: masonry in two steps, a pinnacle on it. `out` is the way from
    // the wall, along X.
    void buttress(Plan &plan, int x, int z, int out) {
        using namespace Kinds;
        plan.fill({x, G + 1, z}, {x, G + SPRING, z}, STONE_BRICK);
        plan.fill({x + out, G + 1, z}, {x + out, G + 3, z}, STONE_BRICK);
        plan.put(x + out, G + 4, z, STONE_BRICK, Shape::Slope, out > 0 ? Facing::East : Facing::West);
        plan.fill({x, G + SPRING + 1, z}, {x, G + SPRING + 3, z}, SMOOTH_STONE, Shape::Pinnacle);
    }

    // The nave: four bays under ribbed vaults, an arch on piers between two bays, windows in
    // both walls of every bay, buttresses outside, benches inside.
    void nave(Plan &plan) {
        using namespace Kinds;
        const int X0 = CX - 4, X1 = CX + 4;
        plan.fill({X0, G, NORTH - 1}, {X1, G, SOUTH}, CHECKER_TILES);
        plan.fill({X0 + 1, G + 1, NORTH}, {X1 - 1, G + WALL, SOUTH}, AIR);
        for (int x : {X0, X1}) { plan.fill({x, G + 1, NORTH - 1}, {x, G + WALL, SOUTH}, STONE_BRICK); }
        for (int z = NORTH; z <= SOUTH; z += BAY + 1) {
            plan.figure({X0 + 1, G + SPRING, z}, {X1 - 1, G + WALL, z + BAY - 1}, STONE_BRICK, Shape::VaultRib);
            for (int x : {X0, X1}) { window(plan, x, z + BAY / 2, G + 3, G + SPRING); }
            const int arch = z + BAY;
            const int out = 1;
            buttress(plan, X0 - 1, z - 1, -out);
            buttress(plan, X1 + 1, z - 1, out);
            if (arch > SOUTH) { break; }
            plan.figure({X0 + 1, G + SPRING, arch}, {X1 - 1, G + WALL, arch}, SMOOTH_STONE, Shape::ArchPointed);
            for (int x : {X0 + 1, X1 - 1}) {
                plan.fill({x, G + 1, arch}, {x, G + SPRING - 1, arch}, SMOOTH_STONE, Shape::Pier);
                plan.model(x + (x < CX ? 1 : -1), G + 4, arch, TORCH_WALL, x < CX ? Facing::East : Facing::West);
            }
            plan.put(CX, G + WALL - 2, arch, LANTERN, Shape::Model, Facing::South, 0, true);
        }
        // The roof: a steep gable of shingles from end to end.
        for (int z = NORTH - 1; z <= SOUTH; z++) { plan.figure({X0 - 1, G + WALL + 1, z}, {X1 + 1, G + WALL + 8, z}, SHINGLES, Shape::Gable); }
        for (int z = NORTH + 3; z <= SOUTH - 2; z += 3) {
            for (int x : {CX - 3, CX - 2, CX + 2, CX + 3}) { plan.model(x, G + 1, z, BENCH, Facing::North); }
        }
    }

    // The round end behind the altar: half a ring of wall with three narrow windows under half a
    // dome, open to the nave through a pointed arch.
    void apse(Plan &plan) {
        using namespace Kinds;
        const int X0 = CX - 4, X1 = CX + 4, wall = NORTH - 1;
        plan.fill({X0 + 1, G + 1, wall}, {X1 - 1, G + WALL, wall}, STONE_BRICK);
        plan.fill({X0 + 1, G + 1, wall}, {X1 - 1, G + WALL - 2, wall}, AIR);
        plan.figure({X0 + 1, G + SPRING - 2, wall}, {X1 - 1, G + WALL - 2, wall}, SMOOTH_STONE, Shape::ArchPointed);
        // Its gable closes the roof of the nave over the arch, a cross on its point.
        plan.figure({X0 - 1, G + WALL + 1, wall}, {X1 + 1, G + WALL + 8, wall}, STONE_BRICK, Shape::Gable);
        plan.put(CX, G + WALL + 9, wall, BRASS, Shape::CrossFinial, Facing::South);
        plan.fill({X0, G, wall - 5}, {X1, G, wall - 1}, CHECKER_TILES);
        plan.fill({X0, G + 1, wall - 5}, {X1, G + WALL, wall - 1}, AIR);
        plan.figure({X0, G + 1, wall - 5}, {X1, G + SPRING + 1, wall - 1}, STONE_BRICK, Shape::RoundWall);
        plan.figure({X0, G + SPRING + 2, wall - 5}, {X1, G + SPRING + 5, wall - 1}, SHINGLES, Shape::Dome);
        for (const glm::ivec2 d : {glm::ivec2(0, -5), glm::ivec2(-3, -3), glm::ivec2(3, -3)}) {
            plan.fill({CX + d.x, G + 3, wall + d.y}, {CX + d.x, G + 6, wall + d.y}, GLASS, Shape::Panel);
        }
        // The altar: a table on a step, candles on it, a cross over it.
        plan.fill({CX - 2, G + 1, wall - 3}, {CX + 2, G + 1, wall - 2}, SMOOTH_STONE, Shape::Slab);
        plan.fill({CX - 1, G + 2, wall - 3}, {CX + 1, G + 2, wall - 3}, MARBLE, Shape::Pedestal);
        for (int x : {CX - 1, CX + 1}) { plan.model(x, G + 3, wall - 3, CANDLE); }
        plan.put(CX, G + 3, wall - 3, BRASS, Shape::CrossFinial, Facing::South);
    }

    // The tower before the nave: the door under a pointed arch, a window of stone leaves over
    // it, the bells behind open arches, teeth and pinnacles around the foot of the spire.
    void tower(Plan &plan) {
        using namespace Kinds;
        const int X0 = CX - 4, X1 = CX + 4, Z0 = SOUTH + 1, Z1 = SOUTH + 9;
        plan.fill({X0, G, Z0}, {X1, G, Z1}, CHECKER_TILES);
        for (int y = G + 1; y <= G + TOWER; y++) { plan.rim(X0, Z0, X1, Z1, y, STONE_BRICK); }
        plan.fill({X0 + 1, G + 1, Z0 + 1}, {X1 - 1, G + TOWER, Z1 - 1}, AIR);
        // Into the nave: an arch as wide as the nave is.
        plan.fill({X0 + 1, G + 1, Z0}, {X1 - 1, G + WALL - 2, Z0}, AIR);
        plan.figure({X0 + 1, G + SPRING - 2, Z0}, {X1 - 1, G + WALL - 2, Z0}, SMOOTH_STONE, Shape::ArchPointed);
        // The door, and the window over it.
        plan.fill({CX - 1, G + 1, Z1}, {CX + 1, G + 6, Z1}, AIR);
        plan.figure({CX - 1, G + 4, Z1}, {CX + 1, G + 6, Z1}, SMOOTH_STONE, Shape::ArchPointed);
        plan.fill({CX - 2, G + 9, Z1}, {CX + 2, G + 13, Z1}, SMOOTH_STONE, Shape::Frame);
        plan.fill({CX - 1, G + 10, Z1}, {CX + 1, G + 12, Z1}, STONE, Shape::Quatrefoil);
        // A floor over the porch and one under the bells; the bells look out of every side.
        plan.fill({X0 + 1, G + WALL + 1, Z0 + 1}, {X1 - 1, G + WALL + 1, Z1 - 1}, PLANKS_DARK);
        plan.fill({X0 + 1, G + TOWER - 8, Z0 + 1}, {X1 - 1, G + TOWER - 8, Z1 - 1}, PLANKS_DARK);
        const int bells = G + TOWER - 7, zm = (Z0 + Z1) / 2;
        for (int z : {Z0, Z1}) {
            plan.fill({CX - 1, bells, z}, {CX + 1, bells + 4, z}, AIR);
            plan.figure({CX - 1, bells + 2, z}, {CX + 1, bells + 4, z}, SMOOTH_STONE, Shape::ArchPointed);
        }
        for (int x : {X0, X1}) {
            plan.fill({x, bells, zm - 1}, {x, bells + 4, zm + 1}, AIR);
            plan.figure({x, bells + 2, zm - 1}, {x, bells + 4, zm + 1}, SMOOTH_STONE, Shape::ArchPointed);
        }
        plan.fill({X0 + 1, G + TOWER, Z0 + 1}, {X1 - 1, G + TOWER, Z1 - 1}, STONE_BRICK);
        plan.rim(X0, Z0, X1, Z1, G + TOWER + 1, SMOOTH_STONE, Shape::Battlement);
        for (int x : {X0, X1}) {
            for (int z : {Z0, Z1}) { plan.fill({x, G + TOWER + 1, z}, {x, G + TOWER + 4, z}, SMOOTH_STONE, Shape::Pinnacle); }
        }
        plan.figure({X0 + 1, G + TOWER + 1, Z0 + 1}, {X1 - 1, G + TOWER + 12, Z1 - 1}, SHINGLES, Shape::Tent);
        plan.put(CX, G + TOWER + 13, zm, BRASS, Shape::CrossFinial, Facing::South);
        // Beasts of stone look down from under the teeth.
        plan.model(CX, G + TOWER - 1, Z1 + 1, GARGOYLE, Facing::South);
        plan.model(X0 - 1, G + TOWER - 1, zm, GARGOYLE, Facing::West);
        plan.model(X1 + 1, G + TOWER - 1, zm, GARGOYLE, Facing::East);
        for (int x : {CX - 2, CX + 2}) { plan.model(x, G + 3, Z1 + 1, TORCH_WALL, Facing::South); }
    }
} // namespace

// A chapel of stone: a nave of four bays under ribbed vaults with pointed windows and
// buttresses, a round end behind the altar, and before it a tower with a spire of eight sides.
// A low wall with a gate goes around its yard; a player appears on the path to its door.
void chapel(Plan &plan) {
    using namespace Kinds;
    nave(plan);
    apse(plan);
    tower(plan);
    // The yard: a wall of stone around it with a gate on the path, yews and roses inside.
    const int X0 = CX - 14, X1 = CX + 14, Z0 = NORTH - 12, Z1 = SOUTH + 18;
    plan.rim(X0, Z0, X1, Z1, G + 1, COBBLE, Shape::Fence);
    plan.model(CX, G + 1, Z1, GATE, Facing::South);
    for (int z = SOUTH + 10; z <= CZ + SPAWN + 1; z++) {
        plan.put(CX, G, z, PATH);
        plan.put(CX, G + 1, z, AIR);
    }
    for (int z : {SOUTH + 13, SOUTH - 4, NORTH + 3}) {
        cypress(plan, CX - 10, G + 1, z, 6);
        cypress(plan, CX + 10, G + 1, z, 6);
    }
    for (int x = CX - 12; x <= CX + 12; x += 2) {
        if (std::abs(x - CX) > 2) { plan.put(x, G + 1, Z1 - 1, FLOWER_ROSE, Shape::Cross); }
    }
    for (int x : {CX - 2, CX + 2}) { plan.model(x, G + 1, SOUTH + 12, GARDEN_LAMP); }
}

glm::vec3 chapelSpawn() {
    return glm::vec3(static_cast<float>(CX) + 0.5f, static_cast<float>(G + 1), static_cast<float>(CZ + SPAWN) + 0.5f);
}

} // namespace nl::Starters
