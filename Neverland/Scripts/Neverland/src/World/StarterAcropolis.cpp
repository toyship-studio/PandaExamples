#include "World/StarterPlan.hpp"

#include "World/IslandGenerator.hpp"

namespace nl::Starters {

namespace {
    constexpr int G = IslandGenerator::GROUND;
    constexpr int CX = IslandGenerator::CENTER_X, CZ = IslandGenerator::CENTER_Z;
    constexpr int TX0 = CX - 32, TX1 = CX + 32, TZ0 = CZ - 52, TZ1 = CZ + 18; // the terrace
    constexpr int T = G + 4; // its paving
    constexpr int F = T + 1; // what stands on it
    constexpr int GX0 = CX - 22, GX1 = CX - 12; // the gate: its columns, west to east
    constexpr int WAY = (GX0 + GX1) / 2;        // the middle of the way through it
    constexpr int SPAWN = 54;                   // a player appears this far south of the middle of the island

    // The temple: a platform with two rings of steps, a hall of columns on it — eight across,
    // seventeen along —; inside the hall a porch of six columns at each end and a room with two
    // rows of columns, its door to the south and a statue at its far end.
    void temple(Plan &plan) {
        using namespace Kinds;
        const int PX0 = CX + 4, PX1 = CX + 18;  // the colonnade, west to east
        const int PZ0 = CZ - 46, PZ1 = CZ - 14; // north to south
        plan.fill({PX0, F, PZ0}, {PX1, F + 1, PZ1}, MARBLE);
        plan.rim(PX0 - 2, PZ0 - 2, PX1 + 2, PZ1 + 2, F, MARBLE, Shape::Stair);
        plan.rim(PX0 - 1, PZ0 - 1, PX1 + 1, PZ1 + 1, F, MARBLE);
        plan.rim(PX0 - 1, PZ0 - 1, PX1 + 1, PZ1 + 1, F + 1, MARBLE, Shape::Stair);
        const int base = F + 2;
        const int beam = hall(plan, PX0, PZ0, PX1, PZ1, base, 7, Shape::ColumnDoric, true, 4);
        ceiling(plan, PX0 + 1, PZ0 + 1, PX1 - 1, PZ1 - 1, beam);
        const int RX0 = PX0 + 2, RX1 = PX1 - 2, RZ0 = PZ0 + 4, RZ1 = PZ1 - 4;
        for (int y = base; y < beam; y++) { plan.rim(RX0, RZ0, RX1, RZ1, y, MARBLE); }
        for (int x = RX0; x <= RX1; x += 2) {
            for (int z : {RZ0 - 2, RZ1 + 2}) { plan.fill({x, base, z}, {x, beam - 1, z}, MARBLE, Shape::ColumnDoric); }
        }
        const int door = (RX0 + RX1) / 2;
        plan.fill({door - 2, base, RZ1}, {door + 2, base + 5, RZ1}, MARBLE, Shape::Frame);
        plan.fill({door - 1, base, RZ1}, {door + 1, base + 4, RZ1}, AIR);
        for (int z = RZ0 + 3; z <= RZ1 - 3; z += 3) {
            for (int x : {RX0 + 3, RX1 - 3}) { plan.fill({x, base, z}, {x, beam - 1, z}, MARBLE, Shape::ColumnIonic); }
        }
        statue(plan, door, base, RZ0 + 3, Facing::South, 2);
        for (int z = RZ0 + 4; z < RZ1; z += 6) {
            plan.model(RX0 + 1, base + 3, z, TORCH_WALL, Facing::East);
            plan.model(RX1 - 1, base + 3, z, TORCH_WALL, Facing::West);
        }
        for (int x : {door - 3, door + 3}) { plan.model(x, base + 3, RZ1 + 1, TORCH_WALL, Facing::South); }

        // The altar before its door: a table on a step, a fire on it; a statue to each side of
        // the front, and the way of marble from the steps to the altar.
        const int AZ = CZ - 6;
        plan.fill({door - 2, F, AZ - 1}, {door + 2, F, AZ + 1}, MARBLE);
        plan.rim(door - 3, AZ - 2, door + 3, AZ + 2, F, MARBLE, Shape::Stair);
        plan.fill({door - 1, F + 1, AZ}, {door + 1, F + 1, AZ}, MARBLE, Shape::Pedestal);
        plan.model(door, F + 2, AZ, TORCH);
        for (int x : {door - 1, door + 1}) { plan.put(x, F + 2, AZ, BRASS, Shape::Urn); }
        statue(plan, PX0 - 1, F, PZ1 + 5, Facing::South, 2);
        statue(plan, PX1 + 1, F, PZ1 + 5, Facing::South, 2);
        plan.fill({door - 1, T, PZ1 + 3}, {door + 1, T, AZ - 3}, MARBLE);
        plan.fill({WAY - 1, T, AZ - 1}, {door - 4, T, AZ + 1}, MARBLE);
    }

    // The gate at the south edge: a stair up the rock between two cheeks, and a hall of columns
    // over the top of it; the way of marble north from it.
    void gate(Plan &plan) {
        using namespace Kinds;
        const int GZ0 = CZ + 11, GZ1 = CZ + 17;
        flight(plan, GX0 - 1, GX1 + 1, TZ1, G + 1, T - G, MARBLE);
        plan.fill({GX0 - 1, T, TZ1}, {GX1 + 1, T, TZ1}, MARBLE);
        for (int x : {GX0 - 2, GX1 + 2}) {
            plan.fill({x, G + 1, TZ1 + 1}, {x, T, TZ1 + 2}, MARBLE);
            plan.fill({x, G + 1, TZ1 + 3}, {x, G + 2, TZ1 + 4}, MARBLE);
            plan.put(x, F, TZ1 + 2, MARBLE, Shape::Urn);
            plan.model(x, G + 3, TZ1 + 4, STATUE, Facing::South);
            plan.model(x, G + 1, TZ1 + 6, TORCH);
        }
        const int lintel = hall(plan, GX0, GZ0, GX1, GZ1, F, 5, Shape::ColumnDoric, true, 3);
        ceiling(plan, GX0 + 1, GZ0 + 1, GX1 - 1, GZ1 - 1, lintel);
        plan.fill({WAY - 1, T, CZ - 7}, {WAY + 1, T, TZ1 - 1}, MARBLE);
        // A tall statue beside the way looks at who comes through the gate.
        statue(plan, WAY + 8, F, CZ + 3, Facing::South, 3);
    }

    // The round temple: steps around a floor, twelve columns, a ring of wall with a cornice,
    // and a dome over them — who stands inside looks up into it; a statue in its middle.
    void rotunda(Plan &plan) {
        using namespace Kinds;
        const int OX = CX - 18, OZ = CZ - 14;
        // The floor first and the steps after: a cell both would take is a step, and a step goes
        // on to the floor behind it.
        plan.figure({OX - 5, F, OZ - 5}, {OX + 5, F, OZ + 5}, MARBLE, Shape::RoundBlock);
        plan.figure({OX - 6, F, OZ - 6}, {OX + 6, F, OZ + 6}, MARBLE, Shape::RoundStair);
        // Twelve places five cells from the middle: the sides of a triangle of three, four and five.
        for (const glm::ivec2 d : {glm::ivec2(5, 0), glm::ivec2(4, 3), glm::ivec2(3, 4), glm::ivec2(0, 5), glm::ivec2(-3, 4), glm::ivec2(-4, 3), glm::ivec2(-5, 0),
                                   glm::ivec2(-4, -3), glm::ivec2(-3, -4), glm::ivec2(0, -5), glm::ivec2(3, -4), glm::ivec2(4, -3)}) {
            plan.fill({OX + d.x, F + 1, OZ + d.y}, {OX + d.x, F + 6, OZ + d.y}, MARBLE, Shape::ColumnCorinthian);
        }
        // The cornice first and the wall after: a cell both would take is a piece of the wall,
        // which draws the cornice around it — the columns carry the wall, not a gap.
        plan.figure({OX - 6, F + 8, OZ - 6}, {OX + 6, F + 8, OZ + 6}, MARBLE, Shape::RoundCornice, Facing::South, true);
        plan.figure({OX - 5, F + 7, OZ - 5}, {OX + 5, F + 8, OZ + 5}, MARBLE, Shape::RoundWall);
        plan.figure({OX - 5, F + 9, OZ - 5}, {OX + 5, F + 13, OZ + 5}, MARBLE, Shape::Dome);
        plan.put(OX, F + 14, OZ, BRASS, Shape::Finial);
        statue(plan, OX, F + 1, OZ, Facing::South, 2);
    }

    // The shrine in the north-west corner: a room with a porch of columns on its east front,
    // and on its south side the porch whose roof six maidens of stone carry. The olive tree
    // stands beside it.
    void shrine(Plan &plan) {
        using namespace Kinds;
        const int EX0 = CX - 29, EX1 = CX - 21, EZ0 = CZ - 47, EZ1 = CZ - 39;
        const int porch = EX1 + 3; // the columns of the east front
        for (int y = F; y <= F + 4; y++) { plan.rim(EX0, EZ0, EX1, EZ1, y, MARBLE); }
        for (int z = EZ0; z <= EZ1; z += 2) { plan.fill({porch, F, z}, {porch, F + 4, z}, MARBLE, Shape::ColumnIonic); }
        plan.fill({EX1, F, (EZ0 + EZ1) / 2}, {EX1, F + 2, (EZ0 + EZ1) / 2}, AIR);
        plan.rim(EX0, EZ0, porch, EZ1, F + 5, MARBLE, Shape::Architrave);
        ceiling(plan, EX0 + 1, EZ0 + 1, porch - 1, EZ1 - 1, F + 5);
        plan.rim(EX0, EZ0, porch, EZ1, F + 6, MARBLE);
        plan.rim(EX0 - 1, EZ0 - 1, porch + 1, EZ1 + 1, F + 6, MARBLE, Shape::Cornice, true);
        // Its ridge runs west to east: the pediment looks over the columns.
        for (int x = EX0; x <= porch; x++) { plan.figure({x, F + 7, EZ0 - 1}, {x, F + 9, EZ1 + 1}, ROOF_TILES, Shape::Gable); }
        for (int x : {EX0 - 1, porch + 1}) {
            plan.figure({x, F + 7, EZ0 - 1}, {x, F + 9, EZ1 + 1}, MARBLE, Shape::Pediment);
            plan.put(x, F + 10, (EZ0 + EZ1) / 2, MARBLE, Shape::Acroterion, x < EX0 ? Facing::West : Facing::East);
        }
        plan.model(EX0 + 1, F + 2, (EZ0 + EZ1) / 2, TORCH_WALL, Facing::East);
        // The porch of the maidens: four in front and one behind each end, on a low wall.
        const int front = EZ1 + 3, west = EX0, east = EX0 + 6;
        plan.fill({west, F, front}, {east, F, front}, MARBLE);
        for (int x : {west, east}) { plan.fill({x, F, EZ1 + 1}, {x, F, front - 1}, MARBLE); }
        for (int x = west; x <= east; x += 2) { plan.model(x, F + 1, front, CARYATID, Facing::South); }
        for (int x : {west, east}) { plan.model(x, F + 1, EZ1 + 1, CARYATID, x == west ? Facing::West : Facing::East); }
        plan.fill({west, F + 3, EZ1 + 1}, {east, F + 3, front}, MARBLE, Shape::Architrave);
        olive(plan, EX1 + 1, F, EZ1 + 6);
    }

    // The long hall along the west edge: a wall, a row of columns before it and a flat roof
    // over the walk between them; benches against the wall.
    void stoa(Plan &plan) {
        using namespace Kinds;
        const int wall = TX0 + 1, row = TX0 + 5, SZ0 = CZ - 28, SZ1 = CZ + 6;
        plan.fill({wall, F, SZ0}, {wall, F + 3, SZ1}, MARBLE);
        for (int z = SZ0; z <= SZ1; z += 2) { plan.fill({row, F, z}, {row, F + 3, z}, MARBLE, Shape::ColumnDoric); }
        plan.fill({wall, F + 4, SZ0}, {row, F + 4, SZ1}, MARBLE, Shape::Architrave);
        plan.rim(wall - 1, SZ0 - 1, row + 1, SZ1 + 1, F + 4, MARBLE, Shape::Cornice, true);
        for (int z = SZ0 + 3; z < SZ1; z += 6) {
            plan.model(wall + 1, F, z, BENCH, Facing::East);
            plan.model(wall + 1, F + 2, z + 3, TORCH_WALL, Facing::East);
        }
    }

    // The court between the gate and the temple: busts along the way of marble, a round bench
    // with a statue before it, olive trees, and a garden along the east edge of the rock —
    // cypresses in a bed of flowers.
    void court(Plan &plan) {
        using namespace Kinds;
        for (int x = CX - 9; x <= CX + 3; x += 6) {
            plan.put(x, F, CZ - 9, MARBLE, Shape::Pedestal);
            plan.model(x, F + 1, CZ - 9, BUST, Facing::South);
        }
        // The bench: half a ring of two steps, open to the west.
        plan.figure({CX + 21, F, CZ + 1}, {CX + 24, F, CZ + 8}, MARBLE, Shape::RoundStair, Facing::West);
        statue(plan, CX + 17, F, CZ + 4, Facing::East, 1);
        olive(plan, CX + 12, F, CZ + 12);
        olive(plan, CX + 4, F, CZ + 13);
        olive(plan, CX - 2, F, CZ + 9);
        plan.model(CX + 8, F, CZ + 13, BENCH, Facing::North);
        const Kind flowers[4] = {FLOWER_ROSE, FLOWER_LAVENDER, FLOWER_DAISY, FLOWER_TULIP};
        for (int z = CZ - 12; z <= CZ + 15; z++) {
            for (int x = TX1 - 4; x <= TX1 - 2; x++) {
                plan.put(x, T, z, GRASS);
                if ((x + z) % 2 == 0 && x != TX1 - 3) { plan.put(x, F, z, flowers[(z - CZ + 12) / 2 % 4], Shape::Cross); }
            }
            if ((z - CZ + 12) % 4 == 1) { cypress(plan, TX1 - 3, F, z, 5); }
        }
    }
} // namespace

// The acropolis. A terrace of masonry over the meadow — the rock —, reached by a stair through
// a gate of columns; on it a temple with a colonnade around and a statue inside, an altar before
// its door, a round temple under a dome, a shrine whose porch is carried by maidens of stone, a
// long hall of columns, olive trees; a theatre against the foot of the rock. A player appears on
// the path to the stair, between cypresses.
void acropolis(Plan &plan) {
    using namespace Kinds;
    // The rock: four cells of masonry, paved on top and solid all through — a hollow under the
    // paving would be drawn from inside, by nobody seen.
    plan.fill({TX0, G + 1, TZ0}, {TX1, T - 1, TZ1}, STONE);
    plan.fill({TX0, T, TZ0}, {TX1, T, TZ1}, SMOOTH_STONE);
    for (int y = G + 1; y <= T; y++) { plan.rim(TX0, TZ0, TX1, TZ1, y, STONE_BRICK, Shape::Rustic); }

    temple(plan);
    gate(plan);
    rotunda(plan);
    shrine(plan);
    stoa(plan);

    court(plan);
    for (int x : {TX0, TX1}) {
        plan.put(x, F, TZ1, MARBLE, Shape::Pedestal);
        plan.put(x, F + 1, TZ1, MARBLE, Shape::Urn);
    }

    // At the foot of the rock: the theatre against it east of the stair, and the path from
    // where a player appears, cypresses along it.
    theatre(plan, CX + 12, TZ1 + 11, G + 1, 5, 4);
    for (int z = TZ1 + 5; z <= CZ + SPAWN + 1; z++) {
        plan.fill({WAY - 1, G, z}, {WAY + 1, G, z}, PATH);
        plan.fill({WAY - 1, G + 1, z}, {WAY + 1, G + 1, z}, AIR);
    }
    for (int z = TZ1 + 9; z <= CZ + SPAWN - 2; z += 5) {
        cypress(plan, WAY - 4, G + 1, z, 6);
        cypress(plan, WAY + 4, G + 1, z, 6);
    }
}

glm::vec3 acropolisSpawn() {
    return glm::vec3(static_cast<float>(WAY) + 0.5f, static_cast<float>(G + 1), static_cast<float>(CZ + SPAWN) + 0.5f);
}

} // namespace nl::Starters
