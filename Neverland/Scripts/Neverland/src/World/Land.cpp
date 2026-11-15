#include "World/Land.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

namespace {

    // How much a column weighs at a corner, by where it lies along an axis: the two next to the
    // corner three times the two beyond them.
    constexpr int WEIGHTS[4] = {1, 3, 3, 1};
    constexpr float WEIGHT_SUM = 64.f;

    template<typename Corner> // Corner: float(int x, int y, int z)
    bool topOf(const VoxelWorld &world, int x, int y, int z, Land::Top &top, Corner &&corner) {
        if (!Land::is(world.get(x, y, z)) || Land::is(world.get(x, y + 1, z))) { return false; }
        const float floor = static_cast<float>(y);
        top = {corner(x, y + 1, z) - floor, corner(x + 1, y + 1, z) - floor, corner(x, y + 1, z + 1) - floor,
               corner(x + 1, y + 1, z + 1) - floor};
        return true;
    }

    // A corner of the skin: a top of the ground has it, and nothing holds it.
    template<typename Part> // Part: uint8_t(int x, int y, int z) — Land::part of a cell
    bool ofSkinBy(Part &&part, int x, int y, int z) {
        // The cells around the corner: four under it, four over it.
        bool top = false;
        for (int dz = -1; dz <= 0; dz++) {
            for (int dx = -1; dx <= 0; dx++) {
                const uint8_t under = part(x + dx, y - 1, z + dz), over = part(x + dx, y, z + dz);
                if (((under | over) & Land::HOLDS) != 0) { return false; }
                top = top || ((under & Land::GROUND) != 0 && (over & Land::GROUND) == 0);
            }
        }
        return top;
    }

    bool ofSkin(const VoxelWorld &world, int x, int y, int z) {
        return ofSkinBy([&world](int cx, int cy, int cz) { return Land::part(world.get(cx, cy, cz)); }, x, y, z);
    }

    // Where a corner of the skin asks to be, by what the columns around it say: one whose top is
    // at this height says "here", one whose top is a cell higher "higher", one that drops — to a
    // top a cell lower, or into the open — "lower". A wall of the ground and anything built say
    // "here": the ground does not pile up against a wall, and a house does not shape the lawn
    // around it.
    float asked(const VoxelWorld &world, int x, int y, int z) {
        int sum = 0;
        for (int j = 0; j < 4; j++) {
            for (int i = 0; i < 4; i++) {
                const int cx = x - 2 + i, cz = z - 2 + j;
                const Cell under = world.get(cx, y - 1, cz);
                int says = 0;
                if (Land::is(under)) {
                    if (Land::is(world.get(cx, y, cz)) && !Land::is(world.get(cx, y + 1, cz))) { says = 1; }
                } else if (!Land::holds(under)) {
                    says = -1;
                }
                sum += says * WEIGHTS[i] * WEIGHTS[j];
            }
        }
        return static_cast<float>(y) + static_cast<float>(sum) / WEIGHT_SUM;
    }

    // How far over its place in the lattice a corner of the skin may go: RISE where a body that
    // stands on the tops around it has the room to stand that much higher — three clear cells
    // over each of them —, nothing under a lower ceiling.
    float room(const VoxelWorld &world, int x, int y, int z) {
        for (int dz = -1; dz <= 0; dz++) {
            for (int dx = -1; dx <= 0; dx++) {
                if (!Land::is(world.get(x + dx, y - 1, z + dz)) || Land::is(world.get(x + dx, y, z + dz))) { continue; }
                if (VoxelWorld::isSolid(world.get(x + dx, y + 1, z + dz)) || VoxelWorld::isSolid(world.get(x + dx, y + 2, z + dz))) {
                    return 0.f;
                }
            }
        }
        return Land::RISE;
    }

} // namespace

bool Land::is(const Cell &cell) {
    if (cell.shape() != Shape::Cube) { return false; }
    switch (cell.kind) {
        case Kinds::GRASS:
        case Kinds::DIRT:
        case Kinds::SAND:
        case Kinds::PATH:
        case Kinds::ISLAND_ROCK: return true;
        default: return false;
    }
}

bool Land::holds(const Cell &cell) {
    return !cell.isAir() && cell.shape() != Shape::Cross && !is(cell);
}

uint8_t Land::part(const Cell &cell) {
    if (cell.isAir()) { return 0; }
    return static_cast<uint8_t>((is(cell) ? GROUND : holds(cell) ? HOLDS : 0) | (VoxelWorld::isSolid(cell) ? SOLID : 0));
}

float Land::corner(const VoxelWorld &world, int x, int y, int z) {
    const float lattice = static_cast<float>(y);
    if (!ofSkin(world, x, y, z)) { return lattice; }
    // The corners of the skin over one another — the foot of a step, and its top — are one
    // point of it.
    int lowest = y, highest = y;
    while (lowest > y - STACK && ofSkin(world, x, lowest - 1, z)) { lowest--; }
    while (highest < y + STACK && ofSkin(world, x, highest + 1, z)) { highest++; }
    // The point lies where the lowest of them asks to be: no higher than that one may go, and
    // no lower than the highest of them can come down — where the two argue, it is the lowest
    // that stays behind, under a bank.
    const float rise = room(world, x, lowest, z);
    const float least = static_cast<float>(highest) - FALL;
    const float most = std::max(least, static_cast<float>(lowest) + rise);
    const float point = std::clamp(asked(world, x, lowest, z), least, most);
    return std::min(point, lattice + (y == lowest ? rise : 0.f));
}

bool Land::top(const VoxelWorld &world, int x, int y, int z, Top &top) {
    return topOf(world, x, y, z, top, [&](int cx, int cy, int cz) { return corner(world, cx, cy, cz); });
}

bool Land::foldedAlongFirst(const Top &top) {
    return std::abs(top[0] - top[3]) <= std::abs(top[1] - top[2]);
}

float Land::topAt(const Top &t, float u, float v) {
    if (foldedAlongFirst(t)) {
        // The triangle on the side of (x + 1, z), and the one on the side of (x, z + 1).
        return u >= v ? t[0] + (t[1] - t[0]) * u + (t[3] - t[1]) * v : t[0] + (t[3] - t[2]) * u + (t[2] - t[0]) * v;
    }
    // The triangle of (x, z), and the one of (x + 1, z + 1).
    return u + v <= 1.f ? t[0] + (t[1] - t[0]) * u + (t[2] - t[0]) * v : t[3] + (t[2] - t[3]) * (1.f - u) + (t[1] - t[3]) * (1.f - v);
}

float Land::topOver(const Top &t, float u0, float v0, float u1, float v1) {
    float high = std::max(std::max(topAt(t, u0, v0), topAt(t, u1, v0)), std::max(topAt(t, u0, v1), topAt(t, u1, v1)));
    // The fold may be a ridge: where it crosses the rectangle, it is highest at an end of the crossing.
    if (foldedAlongFirst(t)) {
        const float a = std::max(u0, v0), b = std::min(u1, v1);
        if (a < b) { high = std::max(high, std::max(topAt(t, a, a), topAt(t, b, b))); }
    } else {
        const float a = std::max(u0, 1.f - v1), b = std::min(u1, 1.f - v0);
        if (a < b) { high = std::max(high, std::max(topAt(t, a, 1.f - a), topAt(t, b, 1.f - b))); }
    }
    return high;
}

bool Land::rayTop(const Top &t, glm::vec3 origin, glm::vec3 direction, float from, float to, float &distance) {
    constexpr float EDGE = 1e-4f;
    // A triangle of the top is a piece of the plane base + alongX · u + alongZ · v.
    struct Piece {
        float base, alongX, alongZ;
        bool first; // which side of the fold it lies on
    };
    const bool diagonal = foldedAlongFirst(t);
    const Piece pieces[2] = {diagonal ? Piece{t[0], t[1] - t[0], t[3] - t[1], true} : Piece{t[0], t[1] - t[0], t[2] - t[0], true},
                             diagonal ? Piece{t[0], t[3] - t[2], t[2] - t[0], false}
                                      : Piece{t[1] + t[2] - t[3], t[3] - t[2], t[3] - t[1], false}};
    bool found = false;
    for (const Piece &piece : pieces) {
        const float slope = direction.y - piece.alongX * direction.x - piece.alongZ * direction.z;
        if (std::abs(slope) < 1e-7f) { continue; }
        const float at = (piece.base + piece.alongX * origin.x + piece.alongZ * origin.z - origin.y) / slope;
        if (at < from - EDGE || at > to + EDGE || (found && at >= distance)) { continue; }
        const float u = origin.x + direction.x * at, v = origin.z + direction.z * at;
        if (u < -EDGE || u > 1.f + EDGE || v < -EDGE || v > 1.f + EDGE) { continue; }
        const float side = diagonal ? u - v : 1.f - u - v; // ≥ 0 on the first piece
        if (piece.first ? side < -EDGE : side > EDGE) { continue; }
        distance = at;
        found = true;
    }
    return found;
}

float Land::standing(const VoxelWorld &world, int x, int y, int z, float pointX, float pointZ) {
    Top t;
    if (!top(world, x, y, z, t)) { return static_cast<float>(y + 1); }
    return static_cast<float>(y) +
           topAt(t, std::clamp(pointX - static_cast<float>(x), 0.f, 1.f), std::clamp(pointZ - static_cast<float>(z), 0.f, 1.f));
}

// A corner reads the cells of the columns two each way from it, from the third cell under it
// to the third over it (the corners STACK under it and over it, and what they read): a cell is
// read by the corners from one before it to two after it along X and Z, and from two under it
// to three over it.
void Land::patch(const VoxelWorld &world, int x, int y, int z, Patch &out) {
    // Most of these corners are not of the skin — they lie in the air, or in the earth —, and
    // they share the cells around them: what the cells are is read once, and only a corner of
    // the skin is asked for its height.
    constexpr int AROUND = Patch::WIDE + 1, LEVELS = Patch::HIGH + 1;
    std::array<uint8_t, AROUND * AROUND * LEVELS> parts;
    uint8_t met = 0;
    size_t i = 0;
    for (int dy = 0; dy < LEVELS; dy++) {
        for (int dz = 0; dz < AROUND; dz++) {
            for (int dx = 0; dx < AROUND; dx++) {
                parts[i] = part(world.get(x - 2 + dx, y - 3 + dy, z - 2 + dz));
                met |= parts[i++];
            }
        }
    }
    const bool ground = (met & GROUND) != 0; // no ground around — a wall that goes up, a roof — and no skin
    const auto read = [&](int cx, int cy, int cz) {
        return parts[static_cast<size_t>(((cy - (y - 3)) * AROUND + (cz - (z - 2))) * AROUND + (cx - (x - 2)))];
    };
    i = 0;
    for (int dy = 0; dy < Patch::HIGH; dy++) {
        for (int dz = 0; dz < Patch::WIDE; dz++) {
            for (int dx = 0; dx < Patch::WIDE; dx++) {
                const int cx = x - 1 + dx, cy = y - 2 + dy, cz = z - 1 + dz;
                out.heights[i++] = ground && ofSkinBy(read, cx, cy, cz) ? corner(world, cx, cy, cz) : static_cast<float>(cy);
            }
        }
    }
}

bool Land::moved(const Patch &before, const Patch &after, int x, int y, int z, glm::ivec3 &low, glm::ivec3 &high) {
    bool any = false;
    size_t i = 0;
    for (int dy = 0; dy < Patch::HIGH; dy++) {
        for (int dz = 0; dz < Patch::WIDE; dz++) {
            for (int dx = 0; dx < Patch::WIDE; dx++, i++) {
                if (before.heights[i] == after.heights[i]) { continue; }
                const glm::ivec3 at(x - 1 + dx, y - 2 + dy, z - 1 + dz);
                low = any ? glm::min(low, at) : at;
                high = any ? glm::max(high, at) : at;
                any = true;
            }
        }
    }
    return any;
}

float Land::Memory::corner(const VoxelWorld &world, int x, int y, int z) {
    if (y < 0) { return Land::corner(world, x, y, z); }
    if (m_world != world.id() || m_revision != world.revision()) {
        m_world = world.id();
        m_revision = world.revision();
        for (Entry &entry : m_entries) { entry.y = -1; }
    }
    const uint32_t hash = static_cast<uint32_t>(x) * 73856093U ^ static_cast<uint32_t>(y) * 19349663U ^ static_cast<uint32_t>(z) * 83492791U;
    Entry &entry = m_entries[(hash ^ (hash >> 11)) % m_entries.size()];
    if (entry.x != x || entry.y != y || entry.z != z) {
        entry.x = x;
        entry.y = y;
        entry.z = z;
        entry.height = Land::corner(world, x, y, z);
    }
    return entry.height;
}

bool Land::Memory::top(const VoxelWorld &world, int x, int y, int z, Top &top) {
    return topOf(world, x, y, z, top, [&](int cx, int cy, int cz) { return corner(world, cx, cy, cz); });
}

} // namespace nl
