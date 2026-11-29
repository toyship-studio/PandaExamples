#include "World/StarterPlan.hpp"

#include "World/Figures.hpp"
#include "World/Shapes.hpp"

namespace nl::Starters {

void Plan::put(glm::ivec3 at, const Cell &cell) {
    CellEdit e;
    e.x = static_cast<int16_t>(at.x);
    e.y = static_cast<int16_t>(at.y);
    e.z = static_cast<int16_t>(at.z);
    e.cell = cell;
    const auto [there, fresh] = m_places.try_emplace(cellKey(at), m_edits.size());
    if (fresh) {
        m_edits.push_back(e);
    } else {
        m_edits[there->second] = e;
    }
}

void Plan::put(int x, int y, int z, Kind kind, Shape shape, Facing facing, uint8_t paint, bool flipped) {
    Cell cell;
    cell.kind = kind;
    if (kind != Kinds::AIR) { cell.set(shape, facing, flipped); }
    cell.paint = paint;
    put(glm::ivec3(x, y, z), cell);
}

void Plan::fill(glm::ivec3 lo, glm::ivec3 hi, Kind kind, Shape shape, Facing facing) {
    for (int y = lo.y; y <= hi.y; y++) {
        for (int z = lo.z; z <= hi.z; z++) {
            for (int x = lo.x; x <= hi.x; x++) { put(x, y, z, kind, shape, facing); }
        }
    }
}

void Plan::rim(int x0, int z0, int x1, int z1, int y, Kind kind, Shape shape, bool flipped) {
    for (int x = x0; x <= x1; x++) {
        put(x, y, z0, kind, shape, Facing::North, 0, flipped);
        put(x, y, z1, kind, shape, Facing::South, 0, flipped);
    }
    for (int z = z0 + 1; z < z1; z++) {
        put(x0, y, z, kind, shape, Facing::West, 0, flipped);
        put(x1, y, z, kind, shape, Facing::East, 0, flipped);
    }
}

void Plan::figure(glm::ivec3 lo, glm::ivec3 hi, Kind kind, Shape shape, Facing look, bool flipped) {
    Cell content;
    content.kind = kind;
    content.set(shape, Facing::North);
    std::vector<CellEdit> cells;
    figureCells(content, lo, hi, look, cells);
    for (CellEdit &e : cells) {
        if (flipped && e.cell.shape() == shape) { e.cell.stance |= Cell::FLIPPED; }
        put(glm::ivec3(e.x, e.y, e.z), e.cell);
    }
}

void Plan::model(int x, int y, int z, Kind kind, Facing facing, uint8_t paint) {
    for (Kind part : Blocks::parts(kind)) {
        const glm::ivec3 at = glm::ivec3(x, y, z) + partOffset(part, facing);
        put(at.x, at.y, at.z, part, Shape::Model, facing, paint);
    }
}

std::vector<CellEdit> Plan::take() {
    m_places.clear();
    return std::move(m_edits);
}

int hall(Plan &plan, int x0, int z0, int x1, int z1, int floor, int shaft, Shape order, bool frieze, int rise) {
    using namespace Kinds;
    for (int x = x0; x <= x1; x += 2) {
        for (int z : {z0, z1}) { plan.fill({x, floor, z}, {x, floor + shaft - 1, z}, MARBLE, order); }
    }
    for (int z = z0 + 2; z < z1; z += 2) {
        for (int x : {x0, x1}) { plan.fill({x, floor, z}, {x, floor + shaft - 1, z}, MARBLE, order); }
    }
    const int beam = floor + shaft;
    int y = beam;
    plan.rim(x0, z0, x1, z1, y++, MARBLE, Shape::Architrave);
    if (frieze) { plan.rim(x0, z0, x1, z1, y++, MARBLE, Shape::Frieze); }
    // The cornice lies against a course of plain blocks and comes out over all that is under it.
    plan.rim(x0, z0, x1, z1, y, MARBLE);
    plan.rim(x0 - 1, z0 - 1, x1 + 1, z1 + 1, y++, MARBLE, Shape::Cornice, true);
    // The roof is the gable figure, row by row, between two pediments.
    for (int z = z0; z <= z1; z++) { plan.figure({x0 - 1, y, z}, {x1 + 1, y + rise - 1, z}, ROOF_TILES, Shape::Gable); }
    for (int z : {z0 - 1, z1 + 1}) {
        plan.figure({x0 - 1, y, z}, {x1 + 1, y + rise - 1, z}, MARBLE, Shape::Pediment);
        plan.put((x0 + x1) / 2, y + rise, z, MARBLE, Shape::Acroterion, z < z0 ? Facing::North : Facing::South);
    }
    return beam;
}

void ceiling(Plan &plan, int x0, int z0, int x1, int z1, int y) {
    plan.fill({x0, y, z0}, {x1, y, z1}, Kinds::MARBLE, Shape::Panelled);
    plan.fill({x0, y + 1, z0}, {x1, y + 1, z1}, Kinds::MARBLE);
}

void flight(Plan &plan, int x0, int x1, int north, int y, int rise, Kind kind) {
    for (int step = 0; step < rise; step++) {
        const int z = north + 1 + step, top = y + rise - 1 - step;
        if (top > y) { plan.fill({x0, y, z}, {x1, top - 1, z}, Kinds::STONE); }
        plan.fill({x0, top, z}, {x1, top, z}, kind, Shape::Stair, Facing::South);
    }
}

void statue(Plan &plan, int x, int y, int z, Facing facing, int plinth) {
    plan.fill({x, y, z}, {x, y + plinth - 1, z}, Kinds::MARBLE, Shape::Pedestal);
    plan.model(x, y + plinth, z, Kinds::STATUE, facing);
}

void olive(Plan &plan, int x, int y, int z) {
    using namespace Kinds;
    plan.put(x, y - 1, z, GRASS);
    plan.fill({x, y, z}, {x, y + 1, z}, LOG);
    plan.fill({x - 1, y + 2, z - 1}, {x + 1, y + 2, z + 1}, LEAVES);
    for (const glm::ivec2 d : {glm::ivec2(0, 0), glm::ivec2(1, 0), glm::ivec2(-1, 0), glm::ivec2(0, 1), glm::ivec2(0, -1)}) { plan.put(x + d.x, y + 3, z + d.y, LEAVES); }
}

void cypress(Plan &plan, int x, int y, int z, int height) {
    plan.figure({x, y, z}, {x, y + height - 1, z}, Kinds::HEDGE, Shape::Spire);
}

void theatre(Plan &plan, int x, int south, int ground, int tiers, int floor) {
    using namespace Kinds;
    const int whole = floor + tiers, body = whole + 1;
    for (int tier = 0; tier < tiers; tier++) {
        const int inner = floor + tier, y = ground + tier;
        // The body under the rings that lie higher, hollowed out for this one and what is inside
        // it. It reaches past every ring: a ring stands against it all around, and goes on to it
        // without a gap.
        if (tier + 1 < tiers) { plan.figure({x - body, y, south - body}, {x + body - 1, y, south - 1}, STONE_BRICK, Shape::RoundBlock); }
        plan.fill({x - inner, y, south - inner}, {x + inner - 1, y, south - 1}, AIR);
        plan.figure({x - inner - 1, y, south - inner - 1}, {x + inner, y, south - 1}, MARBLE, Shape::RoundStair);
    }
    // The floor, and the stage before it with a torch at each end.
    plan.fill({x - floor, ground - 1, south - floor}, {x + floor - 1, ground - 1, south - 1}, MARBLE);
    plan.fill({x - body, ground - 1, south}, {x + body - 1, ground - 1, south + 2}, SMOOTH_STONE);
    plan.fill({x - body, ground, south}, {x + body - 1, ground, south + 2}, AIR);
    for (int end : {x - body, x + body - 1}) { plan.model(end, ground, south + 2, TORCH); }
}

} // namespace nl::Starters
