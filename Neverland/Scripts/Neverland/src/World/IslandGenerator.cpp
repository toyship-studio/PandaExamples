#include "World/IslandGenerator.hpp"

#include "World/VoxelWorld.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace nl {

namespace {

    // Integer hashing: the same numbers on every device, whatever the compiler does to floats.
    uint32_t hash(uint32_t x) {
        x ^= x >> 16;
        x *= 0x7feb352dU;
        x ^= x >> 15;
        x *= 0x846ca68bU;
        x ^= x >> 16;
        return x;
    }

    uint32_t hash2(int x, int z, uint32_t seed) {
        return hash(static_cast<uint32_t>(x) * 0x9E3779B1U ^ hash(static_cast<uint32_t>(z) * 0x85EBCA77U ^ seed));
    }

    float unit(uint32_t h) {
        return static_cast<float>(h & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
    }

    float smoothstep(float t) {
        return t * t * (3.f - 2.f * t);
    }

    // Value noise on a lattice of `cell` cells, 0..1.
    float noise(float x, float z, float cell, uint32_t seed) {
        const float fx = x / cell, fz = z / cell;
        const int ix = static_cast<int>(std::floor(fx)), iz = static_cast<int>(std::floor(fz));
        const float tx = smoothstep(fx - static_cast<float>(ix)), tz = smoothstep(fz - static_cast<float>(iz));
        const float a = unit(hash2(ix, iz, seed)), b = unit(hash2(ix + 1, iz, seed));
        const float c = unit(hash2(ix, iz + 1, seed)), d = unit(hash2(ix + 1, iz + 1, seed));
        const float top = a + (b - a) * tx, bottom = c + (d - c) * tx;
        return top + (bottom - top) * tz;
    }

    float fbm(float x, float z, float cell, uint32_t seed, int octaves = 4) {
        float sum = 0.f, amplitude = 1.f, norm = 0.f;
        for (int i = 0; i < octaves; i++) {
            sum += noise(x, z, cell, seed + static_cast<uint32_t>(i) * 101U) * amplitude;
            norm += amplitude;
            amplitude *= 0.5f;
            cell *= 0.5f;
        }
        return sum / norm;
    }

    class Random {
    public:
        explicit Random(uint32_t seed)
            : m_state(seed * 2654435761U + 1U) {}
        uint32_t next() {
            m_state ^= m_state << 13;
            m_state ^= m_state >> 17;
            m_state ^= m_state << 5;
            return m_state;
        }
        float unit() {
            return static_cast<float>(next() & 0xFFFFFF) / static_cast<float>(0xFFFFFF);
        }
        int range(int lo, int hi) { // [lo, hi]
            return lo + static_cast<int>(next() % static_cast<uint32_t>(hi - lo + 1));
        }

    private:
        uint32_t m_state;
    };

    Cell cube(Kind kind) {
        Cell c;
        c.kind = kind;
        c.form = Cell::makeForm(Shape::Cube, Facing::North);
        return c;
    }

    Cell plant(Kind kind) {
        Cell c;
        c.kind = kind;
        c.form = Cell::makeForm(Shape::Cross, Facing::North);
        return c;
    }

    // How an island is laid out. The first islands had a world of 160 cells for themselves; the
    // islands of today are wider, with a wider meadow, in a wider world. A save keeps which of
    // the two its island is (IslandSave), and an island comes back cell for cell: the numbers of
    // a layout never change — a new look is a new layout.
    struct Layout {
        int size;        // the side of the square of the world the island is made in
        float radius;    // of the island
        float meadow;    // the flat middle for the house: how far it reaches…
        float rise;      // …and over how many cells the hills come up around it
        int islets;
        float isletNear, isletSpread; // how far from the middle the islets float
        int pathSteps;
        int trees, treeTries;
        float treesFrom; // nothing tall nearer to the middle than this
        int bushes;
        float bushesFrom;
        int patches;     // of flowers
        float bareGrass; // the tall grass is thin within this of the middle
        float pumpkins;  // how far east of the middle the pumpkin patch lies
        int clouds;
        float cloudNear, cloudSpread;
    };
    constexpr Layout FIRST{160, 52.f, 16.f, 12.f, 6, 66.f, 8.f, 60, 34, 400, 22.f, 26, 19.f, 46, 14.f, 21.f, 16, 30.f, 45.f};
    constexpr Layout WIDE{VoxelWorld::SIZE_X, 72.f, 26.f, 14.f, 8, 88.f, 10.f, 84, 62, 800, 33.f, 46, 30.f, 84, 22.f, 31.f, 26, 40.f, 60.f};

    const Layout &layoutOf(uint8_t shape) {
        return shape == IslandGenerator::SHAPE_FIRST ? FIRST : WIDE;
    }

    // The square of the world an island is made in, in the middle of it. The island is written
    // in the places of its own square — its noise is asked there, its edges end there —, so an
    // island of the first layout is the same island in a wider world, moved to the middle.
    class Plot {
    public:
        Plot(VoxelWorld &world, const Layout &of)
            : layout(of)
            , m_world(world)
            , m_origin((VoxelWorld::SIZE_X - of.size) / 2) {}

        bool inside(int x, int y, int z) const {
            return x >= 0 && z >= 0 && x < layout.size && z < layout.size && y >= 0 && y < VoxelWorld::SIZE_Y;
        }
        Cell get(int x, int y, int z) const { // open air outside
            return inside(x, y, z) ? m_world.at(x + m_origin, y, z + m_origin) : Cell();
        }
        void put(int x, int y, int z, const Cell &cell) {
            if (inside(x, y, z)) { m_world.setGenerated(x + m_origin, y, z + m_origin, cell); }
        }
        int center() const {
            return layout.size / 2;
        }

        const Layout &layout;

    private:
        VoxelWorld &m_world;
        int m_origin;
    };

    struct Island {
        float cx, cz, radius;
        int ground;   // the height of its grass
        float depth;  // how far it hangs below the grass at its middle
        float hills;  // the height of its hills
        uint32_t seed;
    };

    // The height of the grass at (x, z) and how far the rock goes below it; false — no island here.
    bool columnOf(const Island &island, int x, int z, int &top, int &bottom, const Layout *meadow) {
        const float dx = static_cast<float>(x) + 0.5f - island.cx, dz = static_cast<float>(z) + 0.5f - island.cz;
        const float distance = std::sqrt(dx * dx + dz * dz);
        const float angle = std::atan2(dz, dx);
        // A blob, not a circle: the edge breathes with the angle and with the place.
        const float edge = island.radius * (0.86f + 0.14f * noise(std::cos(angle) * 8.f + 50.f, std::sin(angle) * 8.f + 50.f, 3.f, island.seed) +
                                            0.08f * (noise(static_cast<float>(x), static_cast<float>(z), 9.f, island.seed + 7) - 0.5f));
        if (distance >= edge) { return false; }
        const float t = distance / edge; // 0 in the middle, 1 at the edge
        float hill = (fbm(static_cast<float>(x), static_cast<float>(z), 26.f, island.seed + 11) - 0.45f) * 2.f * island.hills;
        // The meadow for the house stays flat; the hills rise around it and fall at the edge.
        if (meadow != nullptr) {
            const float flat = std::clamp((distance - meadow->meadow) / meadow->rise, 0.f, 1.f);
            hill = std::max(hill, 0.f) * flat;
        }
        hill *= 1.f - smoothstep(std::clamp((t - 0.7f) / 0.3f, 0.f, 1.f)) * 0.8f;
        top = island.ground + static_cast<int>(std::round(hill));
        // The underside hangs like a drop of rock, ragged at its tip.
        const float hang = island.depth * std::pow(std::max(0.f, 1.f - t * t), 0.7f) *
                           (0.75f + 0.5f * noise(static_cast<float>(x), static_cast<float>(z), 5.f, island.seed + 23));
        bottom = top - 2 - static_cast<int>(hang);
        return true;
    }

    // `meadow` — the island has the flat middle of this layout (the main island does, an islet not).
    void fillIsland(Plot &plot, const Island &island, const Layout *meadow) {
        const int r = static_cast<int>(island.radius) + 2;
        for (int z = static_cast<int>(island.cz) - r; z <= static_cast<int>(island.cz) + r; z++) {
            for (int x = static_cast<int>(island.cx) - r; x <= static_cast<int>(island.cx) + r; x++) {
                int top = 0, bottom = 0;
                if (!plot.inside(x, 0, z) || !columnOf(island, x, z, top, bottom, meadow)) { continue; }
                for (int y = std::max(1, bottom); y <= top && y < VoxelWorld::SIZE_Y; y++) {
                    Kind kind = Kinds::ISLAND_ROCK;
                    if (y == top) {
                        kind = Kinds::GRASS;
                    } else if (y >= top - 3) {
                        kind = Kinds::DIRT;
                    } else if (noise(static_cast<float>(x), static_cast<float>(y) * 2.f + static_cast<float>(z), 4.f, island.seed + 31) > 0.72f) {
                        kind = Kinds::STONE;
                    }
                    plot.put(x, y, z, cube(kind));
                }
            }
        }
    }

    bool isGrass(const Plot &plot, int x, int y, int z) {
        return plot.inside(x, y, z) && plot.get(x, y, z).kind == Kinds::GRASS && plot.get(x, y + 1, z).isAir();
    }

    int grassTop(const Plot &plot, int x, int z) {
        for (int y = VoxelWorld::SIZE_Y - 2; y > 0; y--) {
            const Kind kind = plot.get(x, y, z).kind;
            if (kind == Kinds::GRASS) { return y; }
            if (kind != Kinds::AIR) { return -1; }
        }
        return -1;
    }

    void blob(Plot &plot, float cx, float cy, float cz, float rx, float ry, float rz, Kind kind, Random &rnd, bool onlyAir = true) {
        for (int y = static_cast<int>(cy - ry) - 1; y <= static_cast<int>(cy + ry) + 1; y++) {
            for (int z = static_cast<int>(cz - rz) - 1; z <= static_cast<int>(cz + rz) + 1; z++) {
                for (int x = static_cast<int>(cx - rx) - 1; x <= static_cast<int>(cx + rx) + 1; x++) {
                    if (!plot.inside(x, y, z)) { continue; }
                    const float dx = (static_cast<float>(x) + 0.5f - cx) / rx, dy = (static_cast<float>(y) + 0.5f - cy) / ry,
                                dz = (static_cast<float>(z) + 0.5f - cz) / rz;
                    const float d = dx * dx + dy * dy + dz * dz;
                    if (d > 1.f || (d > 0.75f && rnd.unit() < 0.35f)) { continue; }
                    const Cell there = plot.get(x, y, z);
                    if (onlyAir && !there.isAir() && Blocks::info(there.kind).replaceable == false) { continue; }
                    plot.put(x, y, z, cube(kind));
                }
            }
        }
    }

    void tree(Plot &plot, int x, int y, int z, Kind leaves, Random &rnd) {
        const int trunk = rnd.range(4, 6);
        for (int i = 1; i <= trunk; i++) { plot.put(x, y + i, z, cube(Kinds::LOG)); }
        const float top = static_cast<float>(y + trunk) + 0.5f;
        const float radius = 2.2f + rnd.unit() * 1.0f;
        blob(plot, static_cast<float>(x) + 0.5f, top + 0.6f, static_cast<float>(z) + 0.5f, radius, radius * 0.85f, radius, leaves, rnd);
        // A second, smaller crown off the middle makes the tree round and less like a ball on a stick.
        const float ox = (rnd.unit() - 0.5f) * 2.4f, oz = (rnd.unit() - 0.5f) * 2.4f;
        blob(plot, static_cast<float>(x) + 0.5f + ox, top - 0.6f, static_cast<float>(z) + 0.5f + oz, radius * 0.75f, radius * 0.6f,
             radius * 0.75f, leaves, rnd);
    }

} // namespace

void IslandGenerator::generate(VoxelWorld &world, uint32_t seed, uint8_t shape) {
    const Layout &L = layoutOf(shape);
    Plot plot(world, L);
    // The middle of the island's own square (the middle of the world, CENTER_X and CENTER_Z).
    const int CX = plot.center(), CZ = plot.center();
    Random rnd(seed);
    // ---- the island and the islets around it
    Island main{static_cast<float>(CX), static_cast<float>(CZ), L.radius, GROUND, 26.f, 5.f, seed};
    fillIsland(plot, main, &L);
    std::vector<Island> islets;
    for (int i = 0; i < L.islets; i++) {
        const float angle = (static_cast<float>(i) + rnd.unit() * 0.6f) / static_cast<float>(L.islets) * 6.2831853f;
        const float distance = L.isletNear + rnd.unit() * L.isletSpread;
        Island islet{static_cast<float>(CX) + std::cos(angle) * distance, static_cast<float>(CZ) + std::sin(angle) * distance,
                     4.f + rnd.unit() * 3.5f, GROUND - 8 + rnd.range(0, 22), 7.f + rnd.unit() * 5.f, 1.5f, seed + 1000U + static_cast<uint32_t>(i)};
        fillIsland(plot, islet, nullptr);
        islets.push_back(islet);
    }

    // ---- paths of stepping stones from the meadow toward the edge
    for (int p = 0; p < 3; p++) {
        float angle = static_cast<float>(p) * 2.1f + rnd.unit();
        float px = static_cast<float>(CX), pz = static_cast<float>(CZ);
        for (int step = 0; step < L.pathSteps; step++) {
            px += std::cos(angle) * 0.9f;
            pz += std::sin(angle) * 0.9f;
            angle += (noise(static_cast<float>(step), static_cast<float>(p) * 13.f, 6.f, seed + 77) - 0.5f) * 0.35f;
            const float fromMiddle = std::hypot(px - static_cast<float>(CX), pz - static_cast<float>(CZ));
            if (fromMiddle < 9.f) { continue; }
            for (int w = -1; w <= 0; w++) {
                const int x = static_cast<int>(px + std::sin(angle) * static_cast<float>(w));
                const int z = static_cast<int>(pz - std::cos(angle) * static_cast<float>(w));
                const int y = grassTop(plot, x, z);
                if (y < 0 || rnd.unit() < 0.15f) { continue; }
                plot.put(x, y, z, cube(Kinds::PATH));
            }
        }
    }

    // ---- trees, kept off the meadow
    const Kind crowns[] = {Kinds::LEAVES, Kinds::LEAVES, Kinds::LEAVES_BLOSSOM, Kinds::LEAVES_AUTUMN};
    std::vector<std::pair<int, int>> trees;
    for (int attempt = 0; attempt < L.treeTries && static_cast<int>(trees.size()) < L.trees; attempt++) {
        const int x = rnd.range(20, L.size - 20), z = rnd.range(20, L.size - 20);
        const float fromMiddle = std::hypot(static_cast<float>(x - CX), static_cast<float>(z - CZ));
        if (fromMiddle < L.treesFrom) { continue; }
        bool crowded = false;
        for (const auto &t : trees) {
            if (std::abs(t.first - x) < 6 && std::abs(t.second - z) < 6) { crowded = true; }
        }
        if (crowded) { continue; }
        const int y = grassTop(plot, x, z);
        if (y < 0 || !isGrass(plot, x, y, z)) { continue; }
        // Trees of a kind grow in groves: the kind follows the place.
        const int grove = static_cast<int>(noise(static_cast<float>(x), static_cast<float>(z), 30.f, seed + 91) * 3.99f);
        tree(plot, x, y, z, crowns[grove], rnd);
        plot.put(x, y, z, cube(Kinds::DIRT));
        trees.push_back({x, z});
    }
    for (const Island &islet : islets) {
        const int x = static_cast<int>(islet.cx), z = static_cast<int>(islet.cz);
        const int y = grassTop(plot, x, z);
        if (y > 0 && islet.radius > 5.5f) { tree(plot, x, y, z, Kinds::LEAVES_BLOSSOM, rnd); }
    }

    // ---- bushes and boulders
    for (int i = 0; i < L.bushes; i++) {
        const int x = rnd.range(24, L.size - 24), z = rnd.range(24, L.size - 24);
        const float fromMiddle = std::hypot(static_cast<float>(x - CX), static_cast<float>(z - CZ));
        if (fromMiddle < L.bushesFrom) { continue; }
        const int y = grassTop(plot, x, z);
        if (y < 0) { continue; }
        if (i % 3 == 0) {
            blob(plot, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 1.2f, static_cast<float>(z) + 0.5f, 1.6f, 1.1f, 1.4f,
                 Kinds::STONE, rnd);
        } else {
            blob(plot, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 1.3f, static_cast<float>(z) + 0.5f, 1.5f, 1.0f, 1.5f,
                 Kinds::HEDGE, rnd);
        }
    }

    // ---- flowers in patches, grass everywhere a little
    const Kind flowers[] = {Kinds::FLOWER_DAISY, Kinds::FLOWER_TULIP, Kinds::FLOWER_SUNNY,
                            Kinds::FLOWER_LAVENDER, Kinds::FLOWER_ROSE, Kinds::FLOWER_BLUEBELL};
    for (int patch = 0; patch < L.patches; patch++) {
        const int cx = rnd.range(18, L.size - 18), cz = rnd.range(18, L.size - 18);
        const Kind kind = flowers[rnd.range(0, 5)];
        const int count = rnd.range(5, 12);
        for (int i = 0; i < count; i++) {
            const int x = cx + rnd.range(-3, 3), z = cz + rnd.range(-3, 3);
            const int y = grassTop(plot, x, z);
            if (y > 0 && isGrass(plot, x, y, z)) { plot.put(x, y + 1, z, plant(kind)); }
        }
    }
    for (int z = 0; z < L.size; z++) {
        for (int x = 0; x < L.size; x++) {
            const float fromMiddle = std::hypot(static_cast<float>(x - CX), static_cast<float>(z - CZ));
            const float density = fromMiddle < L.bareGrass ? 0.02f : 0.11f;
            if (unit(hash2(x, z, seed + 5)) > density * (0.5f + noise(static_cast<float>(x), static_cast<float>(z), 7.f, seed + 3))) {
                continue;
            }
            const int y = grassTop(plot, x, z);
            if (y > 0 && isGrass(plot, x, y, z)) { plot.put(x, y + 1, z, plant(Kinds::TALL_GRASS)); }
        }
    }
    // A little pumpkin patch at the edge of the meadow: something to find.
    for (int i = 0; i < 5; i++) {
        const int x = CX + static_cast<int>(L.pumpkins) + rnd.range(-2, 2), z = CZ - 6 + rnd.range(-2, 2);
        const int y = grassTop(plot, x, z);
        if (y > 0 && isGrass(plot, x, y, z)) { plot.put(x, y + 1, z, cube(Kinds::PUMPKIN)); }
    }

    // ---- clouds below and around: soft, flat, and solid enough to stand on
    for (int i = 0; i < L.clouds; i++) {
        const float angle = rnd.unit() * 6.2831853f;
        const float distance = L.cloudNear + rnd.unit() * L.cloudSpread;
        const float cx = static_cast<float>(CX) + std::cos(angle) * distance;
        const float cz = static_cast<float>(CZ) + std::sin(angle) * distance;
        const float cy = 6.f + rnd.unit() * 12.f;
        const int puffs = rnd.range(3, 5);
        for (int p = 0; p < puffs; p++) {
            blob(plot, cx + (rnd.unit() - 0.5f) * 8.f, cy + rnd.unit() * 1.5f, cz + (rnd.unit() - 0.5f) * 8.f, 3.f + rnd.unit() * 2.5f,
                 1.4f + rnd.unit(), 2.5f + rnd.unit() * 2.f, Kinds::CLOUD, rnd);
        }
    }
}

int IslandGenerator::shift(uint8_t shape) {
    return (VoxelWorld::SIZE_X - layoutOf(shape).size) / 2;
}

float IslandGenerator::meadow(uint8_t shape) {
    return layoutOf(shape).meadow;
}

void IslandGenerator::spawnPoint(const VoxelWorld &world, float &x, float &y, float &z) {
    x = static_cast<float>(CENTER_X) + 0.5f;
    z = static_cast<float>(CENTER_Z) + 4.5f;
    const int top = world.surfaceY(static_cast<int>(x), static_cast<int>(z));
    y = static_cast<float>(top + 1);
}

} // namespace nl
