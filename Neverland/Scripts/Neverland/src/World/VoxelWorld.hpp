#pragma once

#include "World/Blocks.hpp"

#include <cstdint>
#include <functional>
#include <unordered_map>
#include <vector>

namespace nl {

// The facings of a cell: where its front looks.
enum class Facing : uint8_t { North = 0, East = 1, South = 2, West = 3 };

// One cell of the world: what it is made of, its shape, how it stands and its paint.
struct Cell {
    Kind kind = Kinds::AIR;
    uint8_t shapeId = 0; // its shape (Shape)
    // How it stands: the facing (bits 0..1), the flip — upside down (2), the toggle — a door
    // open, a lamp off (3) — and whether it lies on the wall behind it (4).
    uint8_t stance = 0;
    uint8_t paint = 0;
    // The light of the cell, computed and never saved or sent: how much of the sky reaches it
    // and how much of the lamps around, 0..15 each.
    uint8_t sky : 4 = 0;
    uint8_t lamp : 4 = 0;

    static constexpr uint8_t FLIPPED = 4, TOGGLED = 8, ENGAGED = 16;

    Shape shape() const {
        return static_cast<Shape>(shapeId);
    }
    Facing facing() const {
        return static_cast<Facing>(stance & 3);
    }
    bool flipped() const {
        return (stance & FLIPPED) != 0;
    }
    bool toggled() const {
        return (stance & TOGGLED) != 0;
    }
    bool engaged() const {
        return (stance & ENGAGED) != 0;
    }
    bool isAir() const {
        return kind == Kinds::AIR;
    }
    void set(Shape shape, Facing facing, bool flipped = false, bool toggled = false) {
        shapeId = static_cast<uint8_t>(shape);
        stance = static_cast<uint8_t>(static_cast<uint8_t>(facing) | (flipped ? FLIPPED : 0) | (toggled ? TOGGLED : 0));
    }
    void toggle() {
        stance ^= TOGGLED;
    }
    void engage(bool on) {
        stance = static_cast<uint8_t>(on ? stance | ENGAGED : stance & ~ENGAGED);
    }
    bool sameContent(const Cell &other) const {
        return kind == other.kind && shapeId == other.shapeId && stance == other.stance && paint == other.paint;
    }
};

// A cell as a player made it: what a save keeps and the network carries.
struct CellEdit {
    int16_t x = 0, y = 0, z = 0;
    Cell cell;
};

// The island and everything built on it: a box of cells, CHUNK³ chunks drawn as a few meshes each.
// The world is finite — a floating island with room around and above it.
//
// The light is the world's own, in the cells: the sky comes down the open columns and creeps a
// cell a level into the rooms; a lamp fills the cells around it, a level less a cell, around the
// corners and not through the walls. The meshes carry it to the screen, so any number of lamps
// costs a frame nothing. An edit computes the light again in the box it can reach and only the
// chunks whose light did change are meshed again.
class VoxelWorld final {
public:
    static constexpr int SIZE_X = 352;
    static constexpr int SIZE_Y = 80;
    static constexpr int SIZE_Z = 352;
    static constexpr int CHUNK = 16;
    static constexpr int CHUNKS_X = SIZE_X / CHUNK;
    static constexpr int CHUNKS_Y = (SIZE_Y + CHUNK - 1) / CHUNK;
    static constexpr int CHUNKS_Z = SIZE_Z / CHUNK;
    static constexpr uint8_t LIGHT_FULL = 15;
    static constexpr uint8_t SKY_FULL = LIGHT_FULL;

    VoxelWorld();

    // Which world this is and how many times its cells changed: what was worked out from the
    // cells of a world (World/Figures.hpp) holds while both stay the same.
    uint32_t id() const {
        return m_id;
    }
    uint32_t revision() const {
        return m_revision;
    }

    static bool inside(int x, int y, int z) {
        return x >= 0 && y >= 0 && z >= 0 && x < SIZE_X && y < SIZE_Y && z < SIZE_Z;
    }
    // Outside the box is open air in full sky light.
    Cell get(int x, int y, int z) const {
        if (!inside(x, y, z)) {
            Cell air;
            air.sky = SKY_FULL;
            return air;
        }
        return m_cells[index(x, y, z)];
    }
    const Cell &at(int x, int y, int z) const {
        return m_cells[index(x, y, z)];
    }

    // Generation writes cells without edits or light: lightAll follows it.
    void setGenerated(int x, int y, int z, const Cell &cell) {
        if (inside(x, y, z)) {
            m_cells[index(x, y, z)] = cell;
            m_revision++;
        }
    }
    // An edit of a player (or of the network): kept for the save; the chunks around are meshed
    // again at once and the light around follows with updateLight. false — nothing changed.
    bool edit(int x, int y, int z, const Cell &cell);

    // The edits since the island was generated, in the order they were made (the last one of a
    // cell wins): what a save file and a joining player get.
    std::vector<CellEdit> edits() const;
    size_t editCount() const {
        return m_edits.size();
    }
    // The edits of a save or of a host onto the island just generated: kept as edits, without
    // `onEdit` and without the light — lightAll follows.
    void restore(const std::vector<CellEdit> &edits);

    // The light of the whole world: after generation and after a load.
    void lightAll();
    // The light around the edits since the last call (once a frame, before the meshes).
    void updateLight();

    // The chunks that changed since they were meshed. Those an edit touched come first and are
    // `urgent`: a block appears the frame it is put; the chunks that only changed their light
    // follow within the budget of the frames after, the nearest to the focus first.
    bool takeDirtyChunk(int &cx, int &cy, int &cz, bool urgentOnly = false);
    void markAllDirty();
    // The cell the player stands in: what changes around it is meshed first.
    void setFocus(int x, int y, int z) {
        m_focus[0] = x;
        m_focus[1] = y;
        m_focus[2] = z;
    }

    // A cell that lets the light through: air, glass, plants, thin things, most furniture.
    static bool isSkyClear(const Cell &cell);
    // A cell that stops a player: the boxes of its shape. false — the player goes through.
    static bool isSolid(const Cell &cell);
    // The light a cell gives, 0..15: a lamp that is on, the fire, a crystal.
    static uint8_t glowOf(const Cell &cell);

    // The top cell of a column that a player stands on (−1 — none).
    int surfaceY(int x, int z) const;

    // Called with every edit (the cell after it), for the parts that follow cells: the network,
    // the save.
    std::function<void(int x, int y, int z, const Cell &before, const Cell &after)> onEdit;

private:
    static int index(int x, int y, int z) {
        return (y * SIZE_Z + z) * SIZE_X + x;
    }
    static int chunkIndex(int cx, int cy, int cz) {
        return (cy * CHUNKS_Z + cz) * CHUNKS_X + cx;
    }
    static int64_t key(int x, int y, int z) {
        return (static_cast<int64_t>(y) << 32) | (static_cast<int64_t>(z) << 16) | static_cast<int64_t>(x);
    }
    void markDirtyAround(int x, int y, int z, bool urgent);
    void markDirtyFigure(int x, int y, int z); // the pile through a cell
    void markUrgentBox(int x0, int y0, int z0, int x1, int y1, int z1);
    void markDirtyBox(int x0, int y0, int z0, int x1, int y1, int z1);
    void skyRegion(int x0, int y0, int z0, int x1, int y1, int z1);
    void lampRegion(int x0, int y0, int z0, int x1, int y1, int z1);

    uint32_t m_id = 0;
    uint32_t m_revision = 0;
    std::vector<Cell> m_cells;
    std::vector<uint8_t> m_dirty; // per chunk: 0 — meshed, 1 — to mesh, 2 — to mesh at once
    std::vector<int> m_urgent;
    int m_focus[3] = {SIZE_X / 2, SIZE_Y / 2, SIZE_Z / 2};
    std::unordered_map<int64_t, std::pair<uint32_t, Cell>> m_edits; // cell → (order, content)
    uint32_t m_editOrder = 0;
    // The box of the edits whose light is not computed yet (inclusive), and which light they ask for.
    bool m_lightDirty = false;
    bool m_skyDirty = false;
    bool m_lampDirty = false;
    int m_lightMin[3] = {0, 0, 0};
    int m_lightMax[3] = {-1, -1, -1};
    int m_skyLow = 0; // how far down the sky of the edited columns goes: to what stops it under the edits
    std::vector<uint8_t> m_before; // the light of a box before it is computed again
    std::vector<int16_t> m_roofs;  // the sky light of a box: the highest cell of each column the full light does not reach
};

} // namespace nl
