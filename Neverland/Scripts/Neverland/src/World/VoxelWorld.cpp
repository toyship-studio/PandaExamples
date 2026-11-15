#include "World/VoxelWorld.hpp"

#include "World/Figures.hpp"
#include "World/Land.hpp"

#include <algorithm>
#include <deque>

namespace nl {

namespace {
    uint32_t worlds = 0; // the worlds made so far: each has its number
    // How far an edit can change the light: a level a cell from the brightest.
    constexpr int REACH = VoxelWorld::LIGHT_FULL;

    // What a cell does to the light that passes: nothing, takes a little (a crown), stops it.
    int opacityOf(const Cell &cell) {
        if (!VoxelWorld::isSkyClear(cell)) { return 2; }
        return !cell.isAir() && Blocks::info(cell.kind).pass == Pass::Cutout && cell.shape() == Shape::Cube ? 1 : 0;
    }

    struct Node {
        int16_t x, y, z;
    };
    constexpr int OFFSETS[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 0, 1}, {0, 0, -1}, {0, -1, 0}, {0, 1, 0}};
} // namespace

VoxelWorld::VoxelWorld()
    : m_id(++worlds)
    , m_cells(static_cast<size_t>(SIZE_X) * SIZE_Y * SIZE_Z)
    , m_dirty(static_cast<size_t>(CHUNKS_X) * CHUNKS_Y * CHUNKS_Z, 1) {}

bool VoxelWorld::isSkyClear(const Cell &cell) {
    if (cell.isAir()) { return true; }
    const BlockInfo &info = Blocks::info(cell.kind);
    if (cell.shape() == Shape::Model) { return info.clear; }
    // A roof, a floor and a wall keep the sky out of a house; thin things do not (ShapeInfo::clear).
    return Blocks::shape(cell.shape()).clear || info.pass == Pass::Glass;
}

bool VoxelWorld::isSolid(const Cell &cell) {
    if (cell.isAir()) { return false; }
    const BlockInfo &info = Blocks::info(cell.kind);
    if (!info.solid) { return false; }
    switch (cell.shape()) {
        case Shape::Cross:
        case Shape::Carpet: return false;
        case Shape::Model: return !(info.opening != Opening::None && cell.toggled()); // an open door lets one through
        default: return true;
    }
}

uint8_t VoxelWorld::glowOf(const Cell &cell) {
    if (cell.isAir()) { return 0; }
    const uint8_t glow = Blocks::info(cell.kind).glow;
    // A lamp that was switched off is dark; a crystal has no switch.
    return glow != 0 && cell.shape() == Shape::Model && cell.toggled() ? 0 : glow;
}

bool VoxelWorld::edit(int x, int y, int z, const Cell &cell) {
    if (!inside(x, y, z)) { return false; }
    Cell &target = m_cells[index(x, y, z)];
    if (target.sameContent(cell)) { return false; }
    const Cell before = target;
    // A piece of a figure of many cells: a cell more or less changes every piece of its group —
    // of the group it leaves and of the one it joins (World/Figures.hpp). Their boxes are meshed
    // again at once, with the cells around them that look at them: the rings over and under a
    // ring of round stairs.
    glm::ivec3 lo(0), hi(0);
    const auto markGroup = [&] {
        if (figureBoxAt(*this, x, y, z, lo, hi)) { markUrgentBox(lo.x - 2, lo.y - 1, lo.z - 2, hi.x + 2, hi.y + 1, hi.z + 2); }
    };
    markGroup();
    // The skin of the ground around (World/Land.hpp) is looked at before and after an edit that
    // changes what the cell is to it.
    const bool shapesSkin = Land::part(before) != Land::part(cell);
    Land::Patch skin;
    if (shapesSkin) { Land::patch(*this, x, y, z, skin); }
    target.kind = cell.kind;
    target.shapeId = cell.shapeId;
    target.stance = cell.stance;
    target.paint = cell.paint;
    m_revision++;
    m_edits[key(x, y, z)] = {m_editOrder++, target};
    markDirtyAround(x, y, z, true);
    markGroup();
    // Where a corner of the skin moved, the cells that are drawn with the corner — and the ones
    // next to them, lit by its slope — are meshed again at once: a chunk that knows beside one
    // that does not would show the sky between them.
    if (shapesSkin) {
        Land::Patch moved;
        Land::patch(*this, x, y, z, moved);
        if (Land::moved(skin, moved, x, y, z, lo, hi)) { markUrgentBox(lo.x - 2, lo.y - 3, lo.z - 2, hi.x + 1, hi.y + 1, hi.z + 1); }
    }
    // What tapers over its pile — an obelisk — changes up and down the pile.
    const auto piled = [](const Cell &c) { return !c.isAir() && Blocks::shape(c.shape()).spans && Blocks::shape(c.shape()).figure == FigureKind::None; };
    if (piled(before) || piled(target)) { markDirtyFigure(x, y, z); }
    // The light follows only an edit that changes what the light meets: a cell painted, a chair
    // put on the floor or a door opened leave it as it is.
    const bool sky = opacityOf(before) != opacityOf(target);
    const bool lamp = sky || glowOf(before) != glowOf(target);
    if (sky || lamp) {
        const int p[3] = {x, y, z};
        for (int a = 0; a < 3; a++) {
            m_lightMin[a] = m_lightDirty ? std::min(m_lightMin[a], p[a]) : p[a];
            m_lightMax[a] = m_lightDirty ? std::max(m_lightMax[a], p[a]) : p[a];
        }
        if (sky) {
            // The sky of the column changes from the cell down to what stops the light under it.
            int low = y;
            while (low > 0 && opacityOf(m_cells[index(x, low - 1, z)]) != 2) { low--; }
            m_skyLow = m_skyDirty ? std::min(m_skyLow, low) : low;
        }
        m_lightDirty = true;
        m_skyDirty = m_skyDirty || sky;
        m_lampDirty = m_lampDirty || lamp;
    }
    if (onEdit) { onEdit(x, y, z, before, target); }
    return true;
}

std::vector<CellEdit> VoxelWorld::edits() const {
    std::vector<std::pair<uint32_t, CellEdit>> ordered;
    ordered.reserve(m_edits.size());
    for (const auto &[k, entry] : m_edits) {
        CellEdit e;
        e.x = static_cast<int16_t>(k & 0xFFFF);
        e.z = static_cast<int16_t>((k >> 16) & 0xFFFF);
        e.y = static_cast<int16_t>((k >> 32) & 0xFFFF);
        e.cell = entry.second;
        ordered.push_back({entry.first, e});
    }
    std::sort(ordered.begin(), ordered.end(), [](const auto &a, const auto &b) { return a.first < b.first; });
    std::vector<CellEdit> out;
    out.reserve(ordered.size());
    for (auto &entry : ordered) { out.push_back(entry.second); }
    return out;
}

void VoxelWorld::restore(const std::vector<CellEdit> &edits) {
    for (const CellEdit &e : edits) {
        if (!inside(e.x, e.y, e.z)) { continue; }
        Cell &target = m_cells[index(e.x, e.y, e.z)];
        target.kind = e.cell.kind;
        target.shapeId = e.cell.shapeId;
        target.stance = e.cell.stance;
        target.paint = e.cell.paint;
        m_edits[key(e.x, e.y, e.z)] = {m_editOrder++, target};
    }
    m_revision++;
    markAllDirty();
}

void VoxelWorld::markDirtyAround(int x, int y, int z, bool urgent) {
    // A cell on the edge of its chunk changes the faces and the shading of the chunk next to it.
    for (int dy = -1; dy <= 1; dy++) {
        for (int dz = -1; dz <= 1; dz++) {
            for (int dx = -1; dx <= 1; dx++) {
                if (x + dx < 0 || y + dy < 0 || z + dz < 0) { continue; }
                const int cx = (x + dx) / CHUNK, cy = (y + dy) / CHUNK, cz = (z + dz) / CHUNK;
                if (cx >= CHUNKS_X || cy >= CHUNKS_Y || cz >= CHUNKS_Z) { continue; }
                const int chunk = chunkIndex(cx, cy, cz);
                if (urgent && m_dirty[chunk] != 2) {
                    m_dirty[chunk] = 2;
                    m_urgent.push_back(chunk);
                } else if (m_dirty[chunk] == 0) {
                    m_dirty[chunk] = 1;
                }
            }
        }
    }
}

void VoxelWorld::markDirtyFigure(int x, int y, int z) {
    markUrgentBox(x, y - FIGURE_ROWS, z, x, y + FIGURE_ROWS, z);
}

void VoxelWorld::markUrgentBox(int x0, int y0, int z0, int x1, int y1, int z1) {
    for (int cy = std::max(0, y0) / CHUNK; cy <= std::min(SIZE_Y - 1, y1) / CHUNK; cy++) {
        for (int cz = std::max(0, z0) / CHUNK; cz <= std::min(SIZE_Z - 1, z1) / CHUNK; cz++) {
            for (int cx = std::max(0, x0) / CHUNK; cx <= std::min(SIZE_X - 1, x1) / CHUNK; cx++) {
                const int chunk = chunkIndex(cx, cy, cz);
                if (m_dirty[static_cast<size_t>(chunk)] != 2) {
                    m_dirty[static_cast<size_t>(chunk)] = 2;
                    m_urgent.push_back(chunk);
                }
            }
        }
    }
}

void VoxelWorld::markDirtyBox(int x0, int y0, int z0, int x1, int y1, int z1) {
    // A cell lights the faces of the cells next to it: a cell more on every side.
    for (int cy = std::max(0, y0 - 1) / CHUNK; cy <= std::min(SIZE_Y - 1, y1 + 1) / CHUNK; cy++) {
        for (int cz = std::max(0, z0 - 1) / CHUNK; cz <= std::min(SIZE_Z - 1, z1 + 1) / CHUNK; cz++) {
            for (int cx = std::max(0, x0 - 1) / CHUNK; cx <= std::min(SIZE_X - 1, x1 + 1) / CHUNK; cx++) {
                uint8_t &dirty = m_dirty[chunkIndex(cx, cy, cz)];
                if (dirty == 0) { dirty = 1; }
            }
        }
    }
}

bool VoxelWorld::takeDirtyChunk(int &cx, int &cy, int &cz, bool urgentOnly) {
    const auto take = [&](size_t i) {
        m_dirty[i] = 0;
        cx = static_cast<int>(i % CHUNKS_X);
        cz = static_cast<int>((i / CHUNKS_X) % CHUNKS_Z);
        cy = static_cast<int>(i / (CHUNKS_X * CHUNKS_Z));
    };
    while (!m_urgent.empty()) {
        const int chunk = m_urgent.back();
        m_urgent.pop_back();
        if (m_dirty[static_cast<size_t>(chunk)] == 0) { continue; }
        take(static_cast<size_t>(chunk));
        return true;
    }
    if (urgentOnly) { return false; }
    // The nearest to the focus: the light that changed around the player is seen to settle from
    // where the player stands outward.
    const int fx = m_focus[0] / CHUNK, fy = m_focus[1] / CHUNK, fz = m_focus[2] / CHUNK;
    size_t best = m_dirty.size();
    int bestDistance = 0;
    for (size_t i = 0; i < m_dirty.size(); i++) {
        if (!m_dirty[i]) { continue; }
        const int dx = static_cast<int>(i % CHUNKS_X) - fx, dz = static_cast<int>((i / CHUNKS_X) % CHUNKS_Z) - fz,
                  dy = static_cast<int>(i / (CHUNKS_X * CHUNKS_Z)) - fy;
        const int distance = dx * dx + dy * dy + dz * dz;
        if (best == m_dirty.size() || distance < bestDistance) {
            best = i;
            bestDistance = distance;
        }
    }
    if (best == m_dirty.size()) { return false; }
    take(best);
    return true;
}

void VoxelWorld::markAllDirty() {
    std::fill(m_dirty.begin(), m_dirty.end(), 1);
    m_urgent.clear();
}

int VoxelWorld::surfaceY(int x, int z) const {
    for (int y = SIZE_Y - 1; y >= 0; y--) {
        if (isSolid(get(x, y, z))) { return y; }
    }
    return -1;
}

void VoxelWorld::lightAll() {
    skyRegion(0, 0, 0, SIZE_X - 1, SIZE_Y - 1, SIZE_Z - 1);
    lampRegion(0, 0, 0, SIZE_X - 1, SIZE_Y - 1, SIZE_Z - 1);
    m_lightDirty = m_skyDirty = m_lampDirty = false;
}

void VoxelWorld::updateLight() {
    if (!m_lightDirty) { return; }
    // The box the edits can reach: a level a cell, so the full light fades within REACH cells.
    const int x0 = std::max(0, m_lightMin[0] - REACH), x1 = std::min(SIZE_X - 1, m_lightMax[0] + REACH);
    const int z0 = std::max(0, m_lightMin[2] - REACH), z1 = std::min(SIZE_Z - 1, m_lightMax[2] + REACH);
    // The sky goes down an edited column as far as it is open, and from there as far as it does
    // aside. A lamp reaches as far up and down as it does aside.
    const bool sky = m_skyDirty;
    const bool lamp = m_lampDirty;
    const int lampY0 = std::max(0, m_lightMin[1] - REACH), lampY1 = std::min(SIZE_Y - 1, m_lightMax[1] + REACH);
    const int y0 = sky ? std::max(0, std::min(m_skyLow, m_lightMin[1]) - REACH) : lampY0, y1 = lampY1;
    m_lightDirty = m_skyDirty = m_lampDirty = false;

    // The light as it was: only the chunks whose light did change are meshed again.
    const int sx = x1 - x0 + 1, sy = y1 - y0 + 1, sz = z1 - z0 + 1;
    m_before.resize(static_cast<size_t>(sx) * sy * sz);
    size_t i = 0;
    for (int y = y0; y <= y1; y++) {
        for (int z = z0; z <= z1; z++) {
            const Cell *row = &m_cells[index(x0, y, z)];
            for (int x = 0; x < sx; x++) { m_before[i++] = static_cast<uint8_t>(row[x].sky << 4 | row[x].lamp); }
        }
    }
    if (sky) { skyRegion(x0, y0, z0, x1, y1, z1); }
    if (lamp) { lampRegion(x0, lampY0, z0, x1, lampY1, z1); }

    int mn[3] = {SIZE_X, SIZE_Y, SIZE_Z}, mx[3] = {-1, -1, -1};
    i = 0;
    for (int y = y0; y <= y1; y++) {
        for (int z = z0; z <= z1; z++) {
            const Cell *row = &m_cells[index(x0, y, z)];
            for (int x = 0; x < sx; x++) {
                if (m_before[i++] == static_cast<uint8_t>(row[x].sky << 4 | row[x].lamp)) { continue; }
                mn[0] = std::min(mn[0], x0 + x);
                mx[0] = std::max(mx[0], x0 + x);
                mn[1] = std::min(mn[1], y);
                mx[1] = std::max(mx[1], y);
                mn[2] = std::min(mn[2], z);
                mx[2] = std::max(mx[2], z);
            }
        }
    }
    if (mx[0] >= 0) { markDirtyBox(mn[0], mn[1], mn[2], mx[0], mx[1], mx[2]); }
}

// The sky light of a box: down every column the full light goes until something keeps it out
// (leaves let a part of it through), then it spreads sideways, down and up, one level less per
// cell, into the room under a roof and into a cave. The cells around the box keep their light and
// give it to the cells of the box next to them.
void VoxelWorld::skyRegion(int x0, int y0, int z0, int x1, int y1, int z1) {
    std::deque<Node> queue;
    // The roof of every column of the box: the highest cell the full light does not reach. Over
    // the roofs the air is all in full light — most of a world is —, and nothing spreads there.
    const int sx = x1 - x0 + 1, sz = z1 - z0 + 1;
    m_roofs.assign(static_cast<size_t>(sx) * sz, static_cast<int16_t>(y0 - 1));
    for (int z = z0; z <= z1; z++) {
        for (int x = x0; x <= x1; x++) {
            // What of the sky comes down to the top of the box, through the cells over it.
            int light = SKY_FULL;
            for (int y = SIZE_Y - 1; y > y1 && light > 0; y--) {
                const int opacity = opacityOf(m_cells[index(x, y, z)]);
                if (opacity == 2) {
                    light = 0;
                } else if (opacity == 1) {
                    light = std::max(0, light - 2);
                }
            }
            int16_t &roof = m_roofs[static_cast<size_t>(z - z0) * sx + (x - x0)];
            if (light < SKY_FULL) { roof = static_cast<int16_t>(y1); }
            for (int y = y1; y >= y0; y--) {
                Cell &cell = m_cells[index(x, y, z)];
                const int opacity = opacityOf(cell);
                if (opacity == 2) {
                    light = 0;
                } else if (opacity == 1) {
                    light = std::max(0, light - 2);
                }
                cell.sky = static_cast<uint8_t>(light);
                if (light < SKY_FULL && roof < y) { roof = static_cast<int16_t>(y); }
            }
        }
    }
    // The roof of a column of the box; a column around the box is not known: as high as the box.
    const auto roofOf = [&](int x, int z) {
        return x < x0 || x > x1 || z < z0 || z > z1 ? y1 : static_cast<int>(m_roofs[static_cast<size_t>(z - z0) * sx + (x - x0)]);
    };
    // Seeds: every lit cell that has a darker clear neighbour, inside the box or around it.
    const auto seed = [&](int x, int y, int z) { queue.push_back({static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(z)}); };
    for (int z = std::max(0, z0 - 1); z <= std::min(SIZE_Z - 1, z1 + 1); z++) {
        for (int x = std::max(0, x0 - 1); x <= std::min(SIZE_X - 1, x1 + 1); x++) {
            const bool aside = x < x0 || x > x1 || z < z0 || z > z1;
            // Over this height the cell and all around it are in full light: nothing to spread.
            const int open = aside ? y1 : std::max({roofOf(x, z) + 1, roofOf(x - 1, z), roofOf(x + 1, z), roofOf(x, z - 1), roofOf(x, z + 1)});
            for (int y = std::max(0, y0 - 1); y <= std::min(SIZE_Y - 1, y1 + 1); y++) {
                const Cell &cell = m_cells[index(x, y, z)];
                if (cell.sky <= 1) { continue; }
                const bool border = aside || y < y0 || y > y1;
                if (border) {
                    seed(x, y, z);
                    continue;
                }
                if (y > open) { continue; }
                // Inside the box only the cells at the edge of the light spread: the lit air
                // next to something darker.
                for (const auto &o : OFFSETS) {
                    const int nx = x + o[0], ny = y + o[1], nz = z + o[2];
                    if (!inside(nx, ny, nz)) { continue; }
                    const Cell &n = m_cells[index(nx, ny, nz)];
                    if (n.sky + 1 < cell.sky && isSkyClear(n)) {
                        seed(x, y, z);
                        break;
                    }
                }
            }
        }
    }
    while (!queue.empty()) {
        const Node node = queue.front();
        queue.pop_front();
        const uint8_t light = m_cells[index(node.x, node.y, node.z)].sky;
        if (light <= 1) { continue; }
        for (const auto &o : OFFSETS) {
            const int nx = node.x + o[0], ny = node.y + o[1], nz = node.z + o[2];
            if (nx < x0 || nx > x1 || nz < z0 || nz > z1 || ny < y0 || ny > y1) { continue; }
            Cell &n = m_cells[index(nx, ny, nz)];
            if (!isSkyClear(n) || n.sky + 1 >= light) { continue; }
            n.sky = static_cast<uint8_t>(light - 1);
            queue.push_back({static_cast<int16_t>(nx), static_cast<int16_t>(ny), static_cast<int16_t>(nz)});
        }
    }
}

// The light of the lamps in a box: every lamp in it starts from its own level, the cells around
// the box give what they hold (they are out of the reach of what changed), and the light goes
// from cell to cell through whatever is clear, a level less each step.
void VoxelWorld::lampRegion(int x0, int y0, int z0, int x1, int y1, int z1) {
    std::deque<Node> queue;
    for (int y = y0; y <= y1; y++) {
        for (int z = z0; z <= z1; z++) {
            Cell *row = &m_cells[index(x0, y, z)];
            for (int x = x0; x <= x1; x++) {
                Cell &cell = row[x - x0];
                const uint8_t glow = cell.kind == Kinds::AIR ? 0 : glowOf(cell);
                cell.lamp = glow;
                if (glow > 1) { queue.push_back({static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(z)}); }
            }
        }
    }
    // The shell of cells just outside the box.
    const auto shell = [&](int x, int y, int z) {
        if (inside(x, y, z) && m_cells[index(x, y, z)].lamp > 1) {
            queue.push_back({static_cast<int16_t>(x), static_cast<int16_t>(y), static_cast<int16_t>(z)});
        }
    };
    for (int y = y0; y <= y1; y++) {
        for (int z = z0; z <= z1; z++) {
            shell(x0 - 1, y, z);
            shell(x1 + 1, y, z);
        }
        for (int x = x0; x <= x1; x++) {
            shell(x, y, z0 - 1);
            shell(x, y, z1 + 1);
        }
    }
    for (int z = z0; z <= z1; z++) {
        for (int x = x0; x <= x1; x++) {
            shell(x, y0 - 1, z);
            shell(x, y1 + 1, z);
        }
    }
    while (!queue.empty()) {
        const Node node = queue.front();
        queue.pop_front();
        const uint8_t light = m_cells[index(node.x, node.y, node.z)].lamp;
        if (light <= 1) { continue; }
        for (const auto &o : OFFSETS) {
            const int nx = node.x + o[0], ny = node.y + o[1], nz = node.z + o[2];
            if (nx < x0 || nx > x1 || ny < y0 || ny > y1 || nz < z0 || nz > z1) { continue; }
            Cell &n = m_cells[index(nx, ny, nz)];
            if (n.lamp + 1 >= light || !isSkyClear(n)) { continue; }
            n.lamp = static_cast<uint8_t>(light - 1);
            queue.push_back({static_cast<int16_t>(nx), static_cast<int16_t>(ny), static_cast<int16_t>(nz)});
        }
    }
}

} // namespace nl
