#include "World/Starters.hpp"

#include "World/IslandGenerator.hpp"
#include "World/Shapes.hpp"

#include <algorithm>

namespace nl::Starters {

namespace {

    // Edits as they are drawn: the last one put into a cell is the one that stays.
    class Plan final {
    public:
        void put(int x, int y, int z, Kind kind, Shape shape = Shape::Cube, Facing facing = Facing::South, uint8_t paint = 0) {
            CellEdit e;
            e.x = static_cast<int16_t>(x);
            e.y = static_cast<int16_t>(y);
            e.z = static_cast<int16_t>(z);
            e.cell.kind = kind;
            e.cell.form = kind == Kinds::AIR ? 0 : Cell::makeForm(shape, facing);
            e.cell.paint = paint;
            const auto there = std::find_if(m_edits.begin(), m_edits.end(), [&](const CellEdit &o) { return o.x == e.x && o.y == e.y && o.z == e.z; });
            if (there != m_edits.end()) {
                *there = e;
            } else {
                m_edits.push_back(e);
            }
        }
        // A piece of furniture; a bed, a door and an arch bring their other cells.
        void model(int x, int y, int z, Kind kind, Facing facing = Facing::South, uint8_t paint = 0) {
            for (Kind part : Blocks::parts(kind)) {
                const glm::ivec3 at = glm::ivec3(x, y, z) + partOffset(part, facing);
                put(at.x, at.y, at.z, part, Shape::Model, facing, paint);
            }
        }
        std::vector<CellEdit> take() {
            return std::move(m_edits);
        }

    private:
        std::vector<CellEdit> m_edits;
    };

    // A cottage north of where a player appears, its door to the south, with a path to it, a
    // fence and a garden around: plaster walls between dark posts, a tiled roof with a brick
    // chimney, one room with a bed, a table, a hearth and books — a home to change as one likes.
    void cottage(Plan &plan) {
        using namespace Kinds;
        const int G = IslandGenerator::GROUND;
        const int CX = IslandGenerator::CENTER_X;
        const int X0 = CX - 3, X1 = CX + 3;                                             // the walls, west to east
        const int Z0 = IslandGenerator::CENTER_Z - 10, Z1 = IslandGenerator::CENTER_Z - 5; // north to south: the door is in Z1
        const Kind flowers[4] = {FLOWER_TULIP, FLOWER_ROSE, FLOWER_DAISY, FLOWER_LAVENDER};

        // The room is empty before it is furnished: no grass or flowers of the meadow stay inside.
        for (int y = G + 1; y <= G + 3; y++) {
            for (int x = X0 + 1; x < X1; x++) {
                for (int z = Z0 + 1; z < Z1; z++) { plan.put(x, y, z, AIR); }
            }
        }
        for (int x = X0; x <= X1; x++) {
            for (int z = Z0; z <= Z1; z++) { plan.put(x, G, z, PLANKS_WARM); }
        }
        for (int y = G + 1; y <= G + 3; y++) {
            for (int x = X0; x <= X1; x++) {
                for (int z : {Z0, Z1}) { plan.put(x, y, z, x == X0 || x == X1 ? PLANKS_DARK : PLASTER); }
            }
            for (int z = Z0 + 1; z < Z1; z++) {
                for (int x : {X0, X1}) { plan.put(x, y, z, PLASTER); }
            }
        }
        // A beam of dark wood runs around under the roof.
        for (int x = X0; x <= X1; x++) {
            for (int z : {Z0, Z1}) { plan.put(x, G + 3, z, PLANKS_DARK); }
        }
        for (int z = Z0; z <= Z1; z++) {
            for (int x : {X0, X1}) { plan.put(x, G + 3, z, PLANKS_DARK); }
        }
        plan.model(CX, G + 1, Z1, DOOR_LOW, Facing::South);
        for (int x : {CX - 2, CX + 2}) { plan.model(x, G + 2, Z1, WINDOW, Facing::South); }
        plan.model(X0, G + 2, Z0 + 2, WINDOW, Facing::West);
        plan.model(X1, G + 2, Z0 + 3, WINDOW, Facing::East);
        plan.model(CX, G + 2, Z0, WINDOW, Facing::North);

        // The roof: two slopes that meet over the middle, and the gables under them.
        struct Row {
            int y, south, north;
        };
        const Row rows[4] = {{G + 4, Z1 + 1, Z0 - 1}, {G + 5, Z1, Z0}, {G + 6, Z1 - 1, Z0 + 1}, {G + 7, Z1 - 2, Z0 + 2}};
        for (const Row &row : rows) {
            for (int x = X0 - 1; x <= X1 + 1; x++) {
                plan.put(x, row.y, row.south, ROOF_TILES, Shape::Slope, Facing::South);
                plan.put(x, row.y, row.north, ROOF_TILES, Shape::Slope, Facing::North);
            }
        }
        for (int i = 0; i < 3; i++) {
            for (int z = rows[i].north + 1; z < rows[i].south; z++) {
                for (int x : {X0, X1}) { plan.put(x, rows[i].y, z, PLASTER); }
            }
        }
        for (int y = G + 4; y <= G + 8; y++) { plan.put(CX + 2, y, Z0 + 1, BRICK); }

        // Inside.
        plan.model(CX - 2, G + 1, Z0 + 2, BED_FOOT, Facing::South);
        plan.model(CX - 1, G + 1, Z0 + 2, NIGHTSTAND, Facing::South);
        plan.model(CX - 1, G + 1, Z0 + 1, BOOKSHELF, Facing::South);
        plan.model(CX + 2, G + 1, Z0 + 1, FIREPLACE, Facing::South);
        plan.model(CX, G + 1, Z0 + 2, RUG, Facing::South);
        plan.model(CX + 1, G + 1, Z0 + 3, TABLE, Facing::South);
        plan.model(CX + 1, G + 1, Z0 + 4, CHAIR, Facing::North);
        plan.model(CX + 2, G + 1, Z0 + 4, FLOOR_LAMP, Facing::South);
        plan.model(CX - 2, G + 1, Z0 + 4, PET_BED, Facing::South);
        plan.model(CX - 1, G + 3, Z0 + 1, FAIRY_LIGHTS, Facing::South);
        for (int x : {CX - 2, CX + 2}) { plan.model(x, G + 2, Z0 + 4, CURTAINS, Facing::North); }

        // The way to the door, flowers under the windows, a fence with an arch of roses for a gate.
        for (int z = Z1 + 1; z <= Z1 + 9; z++) { plan.put(CX, G, z, PATH); }
        for (int z = Z1 + 1; z <= Z1 + 5; z++) { plan.put(CX, G + 1, z, AIR); } // nothing grows on the path to the gate
        for (int x = X0; x <= X1; x++) {
            if (x != CX) { plan.put(x, G + 1, Z1 + 1, flowers[(x - X0) % 4], Shape::Cross); }
        }
        for (int x = X0 - 1; x <= X1 + 1; x++) {
            if (x != CX) { plan.put(x, G + 1, Z1 + 4, PLANKS_WHITE, Shape::Fence); }
        }
        for (int z = Z1 + 1; z <= Z1 + 3; z++) {
            for (int x : {X0 - 1, X1 + 1}) { plan.put(x, G + 1, z, PLANKS_WHITE, Shape::Fence); }
        }
        plan.model(CX - 1, G + 1, Z1 + 1, LANTERN);
        plan.model(CX + 1, G + 1, Z1 + 1, LANTERN);
        plan.model(CX, G + 1, Z1 + 4, ROSE_ARCH, Facing::South);
        plan.model(X1 + 1, G + 1, Z1 + 5, MAILBOX, Facing::South);
        plan.model(CX - 2, G + 1, Z1 + 5, GARDEN_LAMP);

        // The garden: a swing, a house for the birds, a big plant by the wall, a picnic with a cake.
        plan.model(CX - 5, G + 1, Z1 + 2, SWING, Facing::East);
        plan.model(CX + 5, G + 1, Z1 + 2, BIRDHOUSE, Facing::South);
        plan.model(X0 - 1, G + 1, Z1 - 1, BIG_PLANT, Facing::South);
        plan.model(CX + 4, G + 1, Z1 + 8, PICNIC, Facing::South);
        plan.model(CX + 4, G + 1, Z1 + 7, CAKE, Facing::South);
    }

} // namespace

std::vector<CellEdit> edits(Starter starter) {
    Plan plan;
    if (starter == Starter::Cottage) { cottage(plan); }
    return plan.take();
}

} // namespace nl::Starters
