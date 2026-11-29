#include "World/StarterPlan.hpp"

#include "World/IslandGenerator.hpp"

namespace nl::Starters {

namespace {
    constexpr int G = IslandGenerator::GROUND;
    constexpr int CX = IslandGenerator::CENTER_X, CZ = IslandGenerator::CENTER_Z;
    constexpr int X0 = CX - 8, X1 = CX + 8, Z0 = CZ - 22, Z1 = CZ - 6; // the walls of the house
    constexpr int MZ = (Z0 + Z1) / 2;                                 // its middle row
    constexpr int FLOOR = G + 4;                                      // the floor of the rooms: over a low basement
    constexpr int TOP = FLOOR + 5;                                    // the last row of the walls
    constexpr int SPAWN = 36;                                         // a player appears this far south of the middle of the island

    // A piece that lies on the wall behind it, looking `facing`: the pediment over a window.
    void engaged(Plan &plan, int x, int y, int z, Shape shape, Facing facing) {
        Cell cell;
        cell.kind = Kinds::MARBLE;
        cell.set(shape, facing);
        cell.engage(true);
        plan.put(glm::ivec3(x, y, z), cell);
    }

    // The house: a basement of rough stone, a floor of rooms over it with windows under
    // pediments, a cornice, a flat roof behind a balustrade and a dome over the middle.
    void house(Plan &plan) {
        using namespace Kinds;
        plan.fill({X0, G + 1, Z0}, {X1, FLOOR - 2, Z1}, STONE);
        plan.fill({X0, FLOOR - 1, Z0}, {X1, FLOOR - 1, Z1}, CHECKER_TILES);
        for (int y = G + 1; y < FLOOR; y++) { plan.rim(X0, Z0, X1, Z1, y, STONE_BRICK, Shape::Rustic); }
        for (int y = FLOOR; y <= TOP; y++) { plan.rim(X0, Z0, X1, Z1, y, PLASTER); }
        plan.fill({X0 + 1, FLOOR, Z0 + 1}, {X1 - 1, TOP, Z1 - 1}, AIR);
        plan.rim(X0 - 1, Z0 - 1, X1 + 1, Z1 + 1, TOP, MARBLE, Shape::Cornice, true);
        // Windows: every third cell of a side, a pediment over each — pointed and round by turns.
        for (int i = -6; i <= 6; i += 3) {
            const Shape over = (i / 3) % 2 == 0 ? Shape::Pediment : Shape::PedimentRound;
            for (int side = 0; side < 4; side++) {
                const bool alongX = side < 2;
                const int x = alongX ? CX + i : (side == 2 ? X0 : X1), z = alongX ? (side == 0 ? Z0 : Z1) : MZ + i;
                const Facing looks = side == 0 ? Facing::North : side == 1 ? Facing::South : side == 2 ? Facing::West : Facing::East;
                const glm::ivec3 out = side == 0 ? glm::ivec3(0, 0, -1) : side == 1 ? glm::ivec3(0, 0, 1) : side == 2 ? glm::ivec3(-1, 0, 0) : glm::ivec3(1, 0, 0);
                if (alongX && std::abs(i) < 6) { continue; } // the porches stand there
                plan.model(x, FLOOR + 1, z, WINDOW, looks);
                plan.model(x, FLOOR + 2, z, WINDOW, looks);
                engaged(plan, x + out.x, FLOOR + 3, z + out.z, over, looks);
            }
        }
        // The roof: flat, open under the dome; a balustrade around it, urns on its corners.
        plan.fill({X0, TOP + 1, Z0}, {X1, TOP + 1, Z1}, SMOOTH_STONE);
        plan.rim(X0, Z0, X1, Z1, TOP + 2, MARBLE, Shape::Balustrade);
        for (int x : {X0, X1}) {
            for (int z : {Z0, Z1}) {
                plan.put(x, TOP + 2, z, MARBLE, Shape::Pedestal);
                plan.put(x, TOP + 3, z, MARBLE, Shape::Urn);
            }
        }
        plan.figure({CX - 3, TOP + 1, MZ - 3}, {CX + 3, TOP + 1, MZ + 3}, AIR, Shape::RoundBlock);
        plan.figure({CX - 5, TOP + 3, MZ - 5}, {CX + 5, TOP + 3, MZ + 5}, MARBLE, Shape::RoundCornice, Facing::South, true);
        plan.figure({CX - 4, TOP + 2, MZ - 4}, {CX + 4, TOP + 3, MZ + 4}, PLASTER, Shape::RoundWall);
        plan.figure({CX - 4, TOP + 4, MZ - 4}, {CX + 4, TOP + 7, MZ + 4}, ROOF_TILES, Shape::Dome);
        plan.put(CX, TOP + 8, MZ, BRASS, Shape::Finial);
    }

    // A porch before a door of the house: six columns under a pediment on a floor as high as
    // the rooms, a broad stair down to the garden. `south` — it stands before the south wall.
    void porch(Plan &plan, bool south) {
        using namespace Kinds;
        const int wall = south ? Z1 : Z0, z0 = south ? Z1 + 1 : Z0 - 5, z1 = south ? Z1 + 5 : Z0 - 1;
        plan.fill({CX - 6, G + 1, z0}, {CX + 6, FLOOR - 2, z1}, STONE);
        plan.fill({CX - 6, FLOOR - 1, z0}, {CX + 6, FLOOR - 1, z1}, MARBLE);
        const int beam = hall(plan, CX - 5, z0, CX + 5, z1, FLOOR, 5, Shape::ColumnIonic, false, 3);
        ceiling(plan, CX - 4, z0 + 1, CX + 4, z1 - 1, beam);
        // What the hall put into the wall of the house is wall again.
        plan.fill({CX - 6, FLOOR, wall}, {CX + 6, TOP, wall}, PLASTER);
        plan.fill({CX - 6, TOP + 1, wall}, {CX + 6, TOP + 1, wall}, SMOOTH_STONE);
        plan.model(CX, FLOOR, wall, DOOR_HIGH, south ? Facing::South : Facing::North);
        for (int x : {CX - 3, CX + 3}) {
            plan.model(x, FLOOR + 1, wall, WINDOW, south ? Facing::South : Facing::North);
            plan.model(x, FLOOR + 2, wall, WINDOW, south ? Facing::South : Facing::North);
        }
        if (south) {
            flight(plan, CX - 6, CX + 6, z1, G + 1, FLOOR - G - 1, MARBLE);
        } else {
            // The stair of the garden side goes down to the north: the same flight, turned.
            for (int step = 0; step < FLOOR - G - 1; step++) {
                const int z = z0 - 1 - step, top = FLOOR - 1 - step;
                if (top > G + 1) { plan.fill({CX - 6, G + 1, z}, {CX + 6, top - 1, z}, STONE); }
                plan.fill({CX - 6, top, z}, {CX + 6, top, z}, MARBLE, Shape::Stair, Facing::North);
            }
        }
    }

    // The rooms: a ring of columns under the dome, and what a house is lived in with.
    void rooms(Plan &plan) {
        using namespace Kinds;
        for (const glm::ivec2 d : {glm::ivec2(3, 0), glm::ivec2(-3, 0), glm::ivec2(0, 3), glm::ivec2(0, -3), glm::ivec2(2, 2), glm::ivec2(-2, 2), glm::ivec2(2, -2),
                                   glm::ivec2(-2, -2)}) {
            plan.fill({CX + d.x, FLOOR, MZ + d.y}, {CX + d.x, TOP, MZ + d.y}, MARBLE, Shape::ColumnCorinthian);
        }
        plan.model(CX, FLOOR, MZ, RUG);
        plan.model(X0 + 2, FLOOR, Z0 + 2, PIANO, Facing::East);
        plan.model(X0 + 2, FLOOR, Z0 + 5, STOOL);
        plan.model(X1 - 2, FLOOR, Z0 + 1, FIREPLACE, Facing::South);
        plan.model(X1 - 3, FLOOR, Z0 + 4, SOFA, Facing::North);
        plan.model(X1 - 1, FLOOR, Z0 + 4, ARMCHAIR, Facing::West);
        plan.model(X0 + 1, FLOOR, Z1 - 2, BOOKSHELF, Facing::East);
        plan.model(X0 + 1, FLOOR, Z1 - 3, BOOKSHELF, Facing::East);
        plan.model(X0 + 3, FLOOR, Z1 - 2, DESK, Facing::North);
        plan.model(X0 + 3, FLOOR, Z1 - 3, CHAIR, Facing::South);
        plan.model(X1 - 3, FLOOR, Z1 - 3, TABLE);
        for (const glm::ivec2 d : {glm::ivec2(-1, 0), glm::ivec2(1, 0), glm::ivec2(0, -1), glm::ivec2(0, 1)}) {
            plan.model(X1 - 3 + d.x, FLOOR, Z1 - 3 + d.y, CHAIR, d.x < 0 ? Facing::East : d.x > 0 ? Facing::West : d.y < 0 ? Facing::South : Facing::North);
        }
        for (int x : {X0 + 1, X1 - 1}) {
            plan.model(x, FLOOR, MZ, BIG_PLANT);
            plan.model(x, FLOOR + 2, MZ - 3, PAINTING, x < CX ? Facing::East : Facing::West);
            plan.model(x, FLOOR + 2, MZ + 3, PAINTING, x < CX ? Facing::East : Facing::West);
            plan.model(x, FLOOR, MZ + 1, FLOOR_LAMP);
        }
    }

    // The garden before the house: four beds of flowers inside hedges around a round bed with
    // a statue, cypresses along the walk, statues at the foot of the stair.
    void garden(Plan &plan) {
        using namespace Kinds;
        const int south = Z1 + 9, round = south + 12; // where the stair ends; the middle of the round bed
        for (int z = south; z <= CZ + SPAWN + 1; z++) {
            plan.fill({CX - 1, G, z}, {CX + 1, G, z}, PATH);
            plan.fill({CX - 1, G + 1, z}, {CX + 1, G + 1, z}, AIR);
        }
        plan.fill({CX - 12, G, round - 1}, {CX + 12, G, round + 1}, PATH);
        plan.fill({CX - 12, G + 1, round - 1}, {CX + 12, G + 1, round + 1}, AIR);
        plan.figure({CX - 2, G + 1, round - 2}, {CX + 2, G + 1, round + 2}, MARBLE, Shape::RoundWall);
        plan.put(CX, G + 1, round, GRASS);
        statue(plan, CX, G + 2, round, Facing::South, 1);
        const Kind flowers[4] = {FLOWER_ROSE, FLOWER_TULIP, FLOWER_LAVENDER, FLOWER_SUNNY};
        int bed = 0;
        for (int x0 : {CX - 12, CX + 3}) {
            for (int z0 : {round - 11, round + 3}) {
                plan.rim(x0, z0, x0 + 9, z0 + 8, G + 1, HEDGE);
                for (int z = z0 + 2; z <= z0 + 6; z += 2) {
                    for (int x = x0 + 2; x <= x0 + 7; x++) { plan.put(x, G + 1, z, flowers[bed % 4], Shape::Cross); }
                }
                plan.put(x0 + 4, G + 1, z0 + 4, MARBLE, Shape::Pedestal);
                plan.put(x0 + 4, G + 2, z0 + 4, MARBLE, Shape::Urn);
                bed++;
            }
        }
        for (int z = round + 14; z <= CZ + SPAWN - 2; z += 4) {
            cypress(plan, CX - 3, G + 1, z, 6);
            cypress(plan, CX + 3, G + 1, z, 6);
        }
        for (int x : {CX - 8, CX + 8}) { statue(plan, x, G + 1, south, Facing::South, 2); }
        for (int x : {CX - 3, CX + 3}) { plan.model(x, G + 1, round - 3, BENCH, x < CX ? Facing::East : Facing::West); }
    }
} // namespace

// A villa: a square house over a low basement, windows under pediments, a porch of six columns
// before each of its two doors, a flat roof behind a balustrade and a dome over the round hall
// in its middle; before it a garden of four beds inside hedges. A player appears on the walk.
void villa(Plan &plan) {
    house(plan);
    porch(plan, true);
    porch(plan, false);
    rooms(plan);
    garden(plan);
}

glm::vec3 villaSpawn() {
    return glm::vec3(static_cast<float>(CX) + 0.5f, static_cast<float>(G + 1), static_cast<float>(CZ + SPAWN) + 0.5f);
}

} // namespace nl::Starters
