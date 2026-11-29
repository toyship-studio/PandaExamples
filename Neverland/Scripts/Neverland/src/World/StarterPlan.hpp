#pragma once

#include "World/Starters.hpp"

#include <glm/glm.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace nl::Starters {

// What a ready-made island is drawn with: edits as a player would put them, the last one put
// into a cell being the one that stays.
class Plan final {
public:
    void put(glm::ivec3 at, const Cell &cell);
    void put(int x, int y, int z, Kind kind, Shape shape = Shape::Cube, Facing facing = Facing::South, uint8_t paint = 0, bool flipped = false);
    // Every cell of a box, its two corners named.
    void fill(glm::ivec3 lo, glm::ivec3 hi, Kind kind, Shape shape = Shape::Cube, Facing facing = Facing::South);
    // The cells along the sides of a rectangle of one layer, each looking away from it: the
    // steps around a platform, the cornice around a roof — their corners turn by themselves.
    void rim(int x0, int z0, int x1, int z1, int y, Kind kind, Shape shape = Shape::Cube, bool flipped = false);
    // The figure of a shape that fits a box (World/Figures.hpp) — an arch, a pediment, a dome —,
    // as the area of two corners puts it for a player whose blocks look `look`.
    void figure(glm::ivec3 lo, glm::ivec3 hi, Kind kind, Shape shape, Facing look = Facing::South, bool flipped = false);
    // A piece of furniture; a bed, a door, a statue bring their other cells.
    void model(int x, int y, int z, Kind kind, Facing facing = Facing::South, uint8_t paint = 0);
    std::vector<CellEdit> take();

private:
    std::vector<CellEdit> m_edits;
    std::unordered_map<int64_t, size_t> m_places; // where the edit of a cell is among them
};

// ---- pieces that more than one island is built of

// A hall of columns under a low gable roof: columns of `order` every second cell along the edge
// of the rectangle, `shaft` cells high from `floor`; on them a beam, over it a band of triglyphs
// when `frieze`, a cornice that comes out a cell, a pediment of `rise` rows at its north and its
// south end and tiles between them. Returns the height of the beam: where a ceiling goes.
int hall(Plan &plan, int x0, int z0, int x1, int z1, int floor, int shaft, Shape order, bool frieze, int rise);
// The ceiling of a hall: coffers seen from below, plain blocks on them — what is over a ceiling
// is seen by nobody, and a coffer there would be drawn for nothing.
void ceiling(Plan &plan, int x0, int z0, int x1, int z1, int y);
// A flight of steps `wide` cells across that climbs north from the ground at `y` to a floor
// `rise` cells higher, whose edge is the row north of `north`; masonry under the steps.
void flight(Plan &plan, int x0, int x1, int north, int y, int rise, Kind kind);
// A statue on a pedestal `plinth` cells high, looking `facing`.
void statue(Plan &plan, int x, int y, int z, Facing facing, int plinth = 1);
// A tree in a bed of earth let into the paving at `y`: a trunk and a crown of leaves.
void olive(Plan &plan, int x, int y, int z);
// A cypress: a dark spire from the ground up.
void cypress(Plan &plan, int x, int y, int z, int height = 5);
// A theatre, open to the south: `tiers` rings of seats that rise away from a floor of stone
// `floor` cells across from its middle, on a body of masonry a cell wider than they are — the
// walk around the highest of them. `x` is the first cell east of its middle, `south` the row
// south of its last seats. It is `floor + tiers + 1` cells deep and twice as wide.
void theatre(Plan &plan, int x, int south, int ground, int tiers, int floor);

// ---- the islands

void cottage(Plan &plan);
void acropolis(Plan &plan);
void chapel(Plan &plan);
void cathedral(Plan &plan);
void villa(Plan &plan);
// Where a player appears on them: on the path to the stair, to the door, looking north.
glm::vec3 acropolisSpawn();
glm::vec3 chapelSpawn();
glm::vec3 cathedralSpawn();
glm::vec3 villaSpawn();

} // namespace nl::Starters
