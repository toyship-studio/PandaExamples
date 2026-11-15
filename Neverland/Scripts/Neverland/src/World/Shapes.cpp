#include "World/Shapes.hpp"

#include "World/Figures.hpp"
#include "World/Land.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace nl {

namespace {

    using glm::vec3;

    vec3 turn(vec3 p, int turns) {
        for (int i = 0; i < turns; i++) { p = vec3(1.f - p.z, p.y, p.x); }
        return p;
    }

    Box turned(Box b, int turns, bool flip) {
        if (flip) {
            const float y0 = 1.f - b.max.y, y1 = 1.f - b.min.y;
            b.min.y = y0;
            b.max.y = y1;
        }
        const vec3 a = turn(b.min, turns), c = turn(b.max, turns);
        return {glm::min(a, c), glm::max(a, c)};
    }

} // namespace

glm::ivec3 facingVector(Facing facing) {
    switch (facing) {
        case Facing::North: return glm::ivec3(0, 0, -1);
        case Facing::East: return glm::ivec3(1, 0, 0);
        case Facing::South: return glm::ivec3(0, 0, 1);
        case Facing::West: return glm::ivec3(-1, 0, 0);
    }
    return glm::ivec3(0, 0, -1);
}

glm::ivec3 partOffset(Kind kind, Facing facing) {
    const BlockInfo &info = Blocks::info(kind);
    return glm::ivec3(0, info.partY, 0) - facingVector(facing) * static_cast<int>(info.partZ);
}

StairForm stairForm(const VoxelWorld &world, int x, int y, int z, const Cell &cell) {
    return stairFormOf(cell, [&](glm::ivec3 o) { return world.get(x + o.x, y + o.y, z + o.z); });
}

bool joinsWall(const Cell &neighbour, int side) {
    if (neighbour.isAir()) { return false; }
    if (neighbour.shape() == Shape::Model) {
        // A window, a door and a gate stand across their facing: a wall joins the one in its
        // line, not the one it would meet face on.
        return Blocks::info(neighbour.kind).across && (static_cast<int>(neighbour.facing()) & 1) != (side & 1);
    }
    return Blocks::shape(neighbour.shape()).joins;
}

bool gateInLine(const Cell &neighbour, int side) {
    return !neighbour.isAir() && neighbour.shape() == Shape::Model && Blocks::info(neighbour.kind).opening == Opening::Gate &&
           (static_cast<int>(neighbour.facing()) & 1) != (side & 1);
}

void wallBoxes(uint8_t joins, std::vector<Box> &out) {
    const bool north = joins & WallJoin::NORTH, east = joins & WallJoin::EAST, south = joins & WallJoin::SOUTH,
               west = joins & WallJoin::WEST;
    const float lo = 0.375f, hi = 0.625f; // the pillar, and how thick a wall is
    if (!east && !west && (north || south)) {
        // A wall along Z only: one box with its pillar.
        out.push_back({vec3(lo, 0, north ? 0.f : lo), vec3(hi, 1, south ? 1.f : hi)});
        return;
    }
    // The pillar with the walls to the west and the east, then the walls to the north and the south.
    out.push_back({vec3(west ? 0.f : lo, 0, lo), vec3(east ? 1.f : hi, 1, hi)});
    if (north) { out.push_back({vec3(lo, 0, 0), vec3(hi, 1, lo)}); }
    if (south) { out.push_back({vec3(lo, 0, hi), vec3(hi, 1, 1)}); }
}

bool joinsRail(const Cell &neighbour, int side) {
    if (neighbour.isAir()) { return false; }
    switch (neighbour.shape()) {
        case Shape::Model: return gateInLine(neighbour, side);
        case Shape::Cube: return Blocks::isFullOpaque(neighbour.kind, neighbour.shape());
        default: return Blocks::shape(neighbour.shape()).joins;
    }
}

void bandBoxes(StairForm form, const CorniceBand &band, std::vector<Box> &out) {
    const float d = band.depth, y0 = band.y0, y1 = band.y1;
    switch (form) {
        case StairForm::Straight: out.push_back({vec3(0, y0, 1.f - d), vec3(1, y1, 1)}); break;
        case StairForm::OuterLeft: out.push_back({vec3(1.f - d, y0, 1.f - d), vec3(1, y1, 1)}); break;
        case StairForm::OuterRight: out.push_back({vec3(0, y0, 1.f - d), vec3(d, y1, 1)}); break;
        case StairForm::InnerLeft:
            out.push_back({vec3(0, y0, 1.f - d), vec3(1, y1, 1)});
            if (d < 1.f) { out.push_back({vec3(1.f - d, y0, 0), vec3(1, y1, 1.f - d)}); }
            break;
        case StairForm::InnerRight:
            out.push_back({vec3(0, y0, 1.f - d), vec3(1, y1, 1)});
            if (d < 1.f) { out.push_back({vec3(0, y0, 0), vec3(d, y1, 1.f - d)}); }
            break;
    }
}

namespace {
    // The slab of a door stands across the cell near its middle; open, it lies along the side
    // where its hinge is. A gate is thinner and lies closer to that side.
    constexpr float DOOR_SHIFT = 4.6f / 16.f;
    constexpr float GATE_SHIFT = 6.4f / 16.f;
} // namespace

glm::vec3 ModelPose::point(glm::vec3 p) const {
    switch (open) {
        case Opening::Door: return glm::vec3(p.z - DOOR_SHIFT, p.y, 1.f - p.x);
        case Opening::Gate: return glm::vec3(p.z - GATE_SHIFT, p.y, 1.f - p.x);
        // A quarter turn around the back edge it lies at — the lower one of a shutter on the
        // floor, the upper one of a shutter under the ceiling —, kept inside the cell.
        case Opening::Shutter: return high ? glm::vec3(p.x, p.z, 1.f - p.y) : glm::vec3(p.x, 1.f - p.z, 1.f - SHUTTER_THICK + p.y);
        case Opening::None: break;
    }
    return glm::vec3(p.x, p.y + lift, p.z);
}

glm::vec3 ModelPose::normal(glm::vec3 n) const {
    switch (open) {
        case Opening::Door:
        case Opening::Gate: return glm::vec3(n.z, n.y, -n.x);
        case Opening::Shutter: return high ? glm::vec3(n.x, n.z, -n.y) : glm::vec3(n.x, -n.z, n.y);
        case Opening::None: break;
    }
    return n;
}

ModelPose modelPose(const Cell &cell) {
    ModelPose pose;
    if (cell.shape() != Shape::Model) { return pose; }
    const BlockInfo &info = Blocks::info(cell.kind);
    pose.open = cell.toggled() ? info.opening : Opening::None;
    pose.high = cell.flipped();
    if (cell.flipped() && (info.hangs || info.opening == Opening::Shutter)) { pose.lift = 1.f - Models::get(info.model).bounds.max.y; }
    return pose;
}

namespace {

// The boxes of a piece of a figure in a plane: what of the cell is over its line (`over`) or under it.
void lineBoxes(const std::vector<glm::vec2> &line, bool over, std::vector<Box> &out) {
    if (line.size() < 2) { return; }
    // The height of the line at x.
    const auto at = [&](float x) {
        for (size_t i = 0; i + 1 < line.size(); i++) {
            if (x <= line[i + 1].x || i + 2 == line.size()) {
                const float span = line[i + 1].x - line[i].x;
                const float t = span > 1e-5f ? std::clamp((x - line[i].x) / span, 0.f, 1.f) : 0.f;
                return line[i].y + (line[i + 1].y - line[i].y) * t;
            }
        }
        return line.back().y;
    };
    constexpr int COLUMNS = 4;
    const size_t before = out.size();
    for (int c = 0; c < COLUMNS; c++) {
        const float x0 = static_cast<float>(c) / COLUMNS, x1 = static_cast<float>(c + 1) / COLUMNS;
        if (over) {
            // Nothing of a box reaches into the opening: a player walks through an arch.
            float top = std::max(at(x0), at(x1));
            for (const glm::vec2 &p : line) {
                if (p.x > x0 && p.x < x1) { top = std::max(top, p.y); }
            }
            if (top < 0.97f) { out.push_back({vec3(x0, top, 0), vec3(x1, 1, 1)}); }
        } else {
            // Steps a quarter of a cell wide: a player walks up a low roof.
            const float top = (at(x0) + at(x1)) * 0.5f;
            if (top > 0.03f) { out.push_back({vec3(x0, 0, 0), vec3(x1, top, 1)}); }
        }
    }
    if (out.size() == before) {
        // A sliver — the foot of a leg: still something a ray meets, so it can be taken away.
        size_t best = 0;
        for (size_t i = 1; i < line.size(); i++) {
            if (over ? line[i].y < line[best].y : line[i].y > line[best].y) { best = i; }
        }
        const float x = std::clamp(line[best].x, 0.06f, 0.94f);
        out.push_back(over ? Box{vec3(x - 0.06f, std::min(line[best].y, 0.9f), 0), vec3(x + 0.06f, 1, 1)}
                           : Box{vec3(x - 0.06f, 0, 0), vec3(x + 0.06f, std::max(line[best].y, 0.1f), 1)});
    }
}

// A cell of a figure that is not a piece of it stands as a plain block.
const Box WHOLE{vec3(0.f), vec3(1.f)};

// How finely a round piece is bumped into: columns across its cell each way.
constexpr int COLUMNS = 4;

// A piece so thin that no column of its cell lies in it — a sliver in a corner — still has
// something a ray meets, so it can be taken away: a small box where the piece is, found on a
// finer grid. `inside(point of the cell)` — the point lies in the piece.
template<typename Inside>
void sliverBox(Inside &&inside, std::vector<Box> &out) {
    constexpr int FINE = 8;
    const float step = 1.f / FINE;
    for (int iy = 0; iy < FINE; iy++) {
        for (int iz = 0; iz < FINE; iz++) {
            for (int ix = 0; ix < FINE; ix++) {
                // The corners of the cell first: a sliver sits in one of them.
                const auto place = [&](int i) { return (i % 2 == 0 ? static_cast<float>(i / 2) : static_cast<float>(FINE - 1 - i / 2)) * step; };
                const vec3 low(place(ix), place(iy), place(iz));
                if (!inside(low + vec3(step * 0.5f))) { continue; }
                out.push_back({low, low + vec3(step)});
                return;
            }
        }
    }
}

void vaultBoxes(const Around &around, const Cell &cell, std::vector<Box> &out) {
    const Vault vault = vaultOf(around, cell);
    if (!vault.part) {
        out.push_back(WHOLE);
        return;
    }
    // Over each column, the higher of the two tunnels at its corners: nothing of a box reaches
    // into the bay, a player walks under the vault.
    float overX[COLUMNS + 1], overZ[COLUMNS + 1];
    for (int i = 0; i <= COLUMNS; i++) {
        const float t = static_cast<float>(i) / COLUMNS;
        overX[i] = figureHeight(vault.x, static_cast<float>(vault.x.index) + t) - static_cast<float>(vault.x.level);
        overZ[i] = figureHeight(vault.z, static_cast<float>(vault.z.index) + t) - static_cast<float>(vault.z.level);
    }
    for (int iz = 0; iz < COLUMNS; iz++) {
        for (int ix = 0; ix < COLUMNS; ix++) {
            const float top = std::max(std::max(overX[ix], overX[ix + 1]), std::max(overZ[iz], overZ[iz + 1]));
            if (top >= 0.97f) { continue; }
            out.push_back({vec3(static_cast<float>(ix) / COLUMNS, std::max(0.f, top), static_cast<float>(iz) / COLUMNS),
                           vec3(static_cast<float>(ix + 1) / COLUMNS, 1.f, static_cast<float>(iz + 1) / COLUMNS)});
        }
    }
    if (out.empty()) {
        sliverBox(
            [&](vec3 p) {
                const float over = std::max(figureHeight(vault.x, static_cast<float>(vault.x.index) + p.x) - static_cast<float>(vault.x.level),
                                            figureHeight(vault.z, static_cast<float>(vault.z.index) + p.z) - static_cast<float>(vault.z.level));
                return p.y > over;
            },
            out);
    }
}

void roundBoxes(const Around &around, const Cell &cell, std::vector<Box> &out) {
    const RoundFigure figure = roundOf(around, cell);
    if (!figure.part) {
        out.push_back(WHOLE);
        return;
    }
    for (int iz = 0; iz < COLUMNS; iz++) {
        for (int ix = 0; ix < COLUMNS; ix++) {
            const glm::vec2 middle((static_cast<float>(ix) + 0.5f) / COLUMNS, (static_cast<float>(iz) + 0.5f) / COLUMNS);
            float low = 0.f, high = 0.f;
            if (!roundExtent(cell, figure, wheelDistance(figure.wheel, middle), low, high)) { continue; }
            out.push_back({vec3(static_cast<float>(ix) / COLUMNS, low, static_cast<float>(iz) / COLUMNS),
                           vec3(static_cast<float>(ix + 1) / COLUMNS, high, static_cast<float>(iz + 1) / COLUMNS)});
        }
    }
    if (out.empty()) {
        sliverBox(
            [&](vec3 p) {
                float low = 0.f, high = 0.f;
                return roundExtent(cell, figure, wheelDistance(figure.wheel, glm::vec2(p.x, p.z)), low, high) && p.y >= low && p.y <= high;
            },
            out);
    }
}

void domeBoxes(const Around &around, const Cell &cell, std::vector<Box> &out) {
    const DomeFigure figure = domeOf(around, cell);
    if (!figure.part) {
        out.push_back(WHOLE);
        return;
    }
    constexpr int LEVELS = 8;
    const Shape shape = cell.shape();
    for (int iz = 0; iz < COLUMNS; iz++) {
        for (int ix = 0; ix < COLUMNS; ix++) {
            const glm::vec2 middle((static_cast<float>(ix) + 0.5f) / COLUMNS, (static_cast<float>(iz) + 0.5f) / COLUMNS);
            const float distance = wheelDistance(figure.wheel, middle);
            // The heights of the column that lie in the figure.
            float low = 2.f, high = -1.f;
            for (int level = 0; level <= LEVELS; level++) {
                const float y = static_cast<float>(level) / LEVELS, at = figure.floor + y;
                if (at > figure.height || distance > domeOuter(shape, figure.radius, figure.height, at) || distance < domeInner(shape, figure.radius, figure.height, at)) {
                    continue;
                }
                low = std::min(low, y);
                high = std::max(high, y);
            }
            if (high < low) { continue; }
            const float half = 0.5f / LEVELS;
            out.push_back({vec3(static_cast<float>(ix) / COLUMNS, std::max(0.f, low - half), static_cast<float>(iz) / COLUMNS),
                           vec3(static_cast<float>(ix + 1) / COLUMNS, std::min(1.f, high + half), static_cast<float>(iz + 1) / COLUMNS)});
        }
    }
    if (out.empty()) {
        sliverBox(
            [&](vec3 p) {
                const float distance = wheelDistance(figure.wheel, glm::vec2(p.x, p.z)), at = figure.floor + p.y;
                return at <= figure.height && distance <= domeOuter(shape, figure.radius, figure.height, at) &&
                       distance >= domeInner(shape, figure.radius, figure.height, at);
            },
            out);
    }
}

} // namespace

void cellBoxes(const Around &around, const Cell &cell, std::vector<Box> &out) {
    out.clear();
    if (cell.isAir()) { return; }
    int turns = static_cast<int>(cell.facing());
    bool flip = cell.flipped() && Blocks::shape(cell.shape()).flips;
    std::vector<Box> local;
    // A piece of a figure of many cells (World/Figures.hpp).
    switch (Blocks::shape(cell.shape()).figure) {
        case FigureKind::Arch:
        case FigureKind::Gable: {
            const bool arch = Blocks::shape(cell.shape()).figure == FigureKind::Arch;
            const Figure figure = arch ? archOf(around, cell) : gableOf(around, cell);
            if (!figure.part) {
                out.push_back(WHOLE);
                return;
            }
            std::vector<glm::vec2> line;
            figureLine(figure, line);
            lineBoxes(line, arch, local);
            // A piece that lies on a wall is thin, at the back of its cell.
            const float front = cell.shape() == Shape::ArchBlind ? 0.8f : cell.engaged() ? 0.7f : 0.f;
            for (Box &box : local) {
                box.min.z = front;
                out.push_back(turned(box, figureTurns(cell), figureHangs(cell)));
            }
            return;
        }
        case FigureKind::Vault: vaultBoxes(around, cell, out); return;
        case FigureKind::Ring: roundBoxes(around, cell, out); return;
        case FigureKind::Dome: domeBoxes(around, cell, out); return;
        case FigureKind::None: break;
    }
    const StairForm form = stairFormOf(cell, around);
    // A wall, a rail, a lattice with no cell around — the picture of the shape — is a piece of a row.
    const auto joinsOr = [&](uint8_t joins) { return around.alone() ? WallJoin::ROW : joins; };
    switch (cell.shape()) {
        case Shape::Cube:
        case Shape::Architrave:
        case Shape::Frieze:
        case Shape::Rustic:
        case Shape::Frame:
        case Shape::Panelled:
        case Shape::Medallion:
        case Shape::Niche:
        case Shape::Pedestal: local.push_back({vec3(0), vec3(1)}); break;
        case Shape::Slab: local.push_back({vec3(0), vec3(1, 0.5f, 1)}); break;
        case Shape::Corner:
        case Shape::Stair:
        case Shape::Slope: {
            // The low half, and what of the upper half the form leaves high (the cell facing
            // north: its high side at +Z, the left of a climber at +X).
            local.push_back({vec3(0), vec3(1, 0.5f, 1)});
            switch (cell.shape() == Shape::Corner ? StairForm::OuterRight : form) {
                case StairForm::Straight: local.push_back({vec3(0, 0.5f, 0.5f), vec3(1)}); break;
                case StairForm::OuterLeft: local.push_back({vec3(0.5f, 0.5f, 0.5f), vec3(1)}); break;
                case StairForm::OuterRight: local.push_back({vec3(0, 0.5f, 0.5f), vec3(0.5f, 1, 1)}); break;
                case StairForm::InnerLeft:
                    local.push_back({vec3(0, 0.5f, 0.5f), vec3(1)});
                    local.push_back({vec3(0.5f, 0.5f, 0), vec3(1, 1, 0.5f)});
                    break;
                case StairForm::InnerRight:
                    local.push_back({vec3(0, 0.5f, 0.5f), vec3(1)});
                    local.push_back({vec3(0, 0.5f, 0), vec3(0.5f, 1, 0.5f)});
                    break;
            }
            break;
        }
        case Shape::Panel: wallBoxes(joinsOr(wallJoinsOf(around)), out); return; // in the directions of the world: it does not turn
        case Shape::Lattice:
        case Shape::Quatrefoil: wallBoxes(joinsOr(latticeJoinsOf(cell, around)), out); return;
        case Shape::Battlement:
        case Shape::Swallowtail: {
            // The parapet, and the tooth on it: across the row the cell stands in.
            const auto toothed = [&](glm::ivec3 offset) {
                const Cell n = around(offset);
                return !n.isAir() && (n.shape() == Shape::Battlement || n.shape() == Shape::Swallowtail);
            };
            const bool alongX = toothed(glm::ivec3(1, 0, 0)) || toothed(glm::ivec3(-1, 0, 0));
            const bool alongZ = toothed(glm::ivec3(0, 0, 1)) || toothed(glm::ivec3(0, 0, -1));
            const bool across = alongX ? false : alongZ ? true : (turns & 1) != 0;
            out.push_back({vec3(0), vec3(1, 0.5f, 1)});
            out.push_back(turned({vec3(0.25f, 0.5f, 0), vec3(0.75f, 1, 1)}, across ? 1 : 0, false));
            return;
        }
        case Shape::Balustrade: {
            // A rail is bumped into like a thin wall with its joins; one that joins nothing is a post.
            const uint8_t joins = joinsOr(railJoinsOf(around));
            if (joins == 0) {
                out.push_back({vec3(0.3125f, 0, 0.3125f), vec3(0.6875f, 1, 0.6875f)});
            } else {
                wallBoxes(joins, out);
            }
            return;
        }
        case Shape::Cornice:
            for (const CorniceBand &band : CORNICE_BANDS) { bandBoxes(form, band, local); }
            break;
        case Shape::Belt: bandBoxes(form, {0.f, BELT_HEIGHT, BELT_DEPTH}, local); break;
        case Shape::Column:
        case Shape::ColumnDoric:
        case Shape::ColumnIonic:
        case Shape::ColumnCorinthian:
        case Shape::ColumnBulb:
            // A half column is the half that stands out of the wall behind its cell.
            if (cell.engaged()) {
                local.push_back({vec3(0.2f, 0, 0.5f), vec3(0.8f, 1, 1)});
                break;
            }
            out.push_back({vec3(0.2f, 0, 0.2f), vec3(0.8f, 1, 0.8f)});
            return;
        case Shape::Pinnacle: out.push_back({vec3(0.3f, 0, 0.3f), vec3(0.7f, 1, 0.7f)}); return;
        case Shape::Finial: out.push_back({vec3(0.34f, 0, 0.34f), vec3(0.66f, 1, 0.66f)}); return;
        case Shape::Acroterion: local.push_back({vec3(0.1f, 0, 0.4f), vec3(0.9f, 0.95f, 0.6f)}); break;
        case Shape::CrossFinial: local.push_back({vec3(0.22f, 0, 0.42f), vec3(0.78f, 1, 0.58f)}); break;
        case Shape::Pier: out.push_back({vec3(0.14f, 0, 0.14f), vec3(0.86f, 1, 0.86f)}); return;
        case Shape::Pilaster: local.push_back({vec3(0.14f, 0, 0.74f), vec3(0.86f, 1, 1)}); break;
        case Shape::Bracket: local.push_back({vec3(0.34f, 0.2f, 0.2f), vec3(0.66f, 1, 1)}); break;
        case Shape::Urn:
        case Shape::Ball: out.push_back({vec3(0.2f, 0, 0.2f), vec3(0.8f, 0.96f, 0.8f)}); return;
        case Shape::Obelisk: {
            int under = 0, whole = 1;
            pileOf(cell, around, under, whole);
            const float half = std::max(obeliskHalf(static_cast<float>(under), whole), 0.1f);
            out.push_back({vec3(0.5f - half, 0, 0.5f - half), vec3(0.5f + half, 1, 0.5f + half)});
            return;
        }
        case Shape::Post: local.push_back({vec3(0.3125f, 0, 0.3125f), vec3(0.6875f, 1, 0.6875f)}); break;
        case Shape::Fence: out.push_back({vec3(0.375f, 0, 0.375f), vec3(0.625f, 1.f, 0.625f)}); return;
        case Shape::Beam: local.push_back({vec3(0.3125f, 0.3125f, 0), vec3(0.6875f, 0.6875f, 1)}); break;
        case Shape::Carpet: local.push_back({vec3(0), vec3(1, 0.0625f, 1)}); break;
        case Shape::Cross: out.push_back({vec3(0.15f, 0, 0.15f), vec3(0.85f, 0.8f, 0.85f)}); return;
        case Shape::Model: {
            if (Blocks::info(cell.kind).model == Model::ROSE_ARCH) {
                // An arch is walked under and looked through: a ray meets its posts and the arc
                // over them, not the air between.
                if (Blocks::info(cell.kind).partY < 2) {
                    local.push_back({vec3(0, 0, 0.35f), vec3(0.17f, 1, 0.65f)});
                    local.push_back({vec3(0.83f, 0, 0.35f), vec3(1, 1, 0.65f)});
                } else {
                    local.push_back({vec3(0, 0, 0.35f), vec3(1, 0.45f, 0.65f)});
                }
                break;
            }
            // The bounds of the model in this cell, as it stands there — open, or hung under the
            // ceiling: a chair is picked and bumped into as one thing.
            const Box bounds = Models::cellBounds(cell.kind);
            const ModelPose pose = modelPose(cell);
            const vec3 a = pose.point(bounds.min), b = pose.point(bounds.max);
            local.push_back({glm::clamp(glm::min(a, b), vec3(0.f), vec3(1.f)), glm::clamp(glm::max(a, b), vec3(0.f), vec3(1.f))});
            break;
        }
        default: return;
    }
    for (const Box &b : local) { out.push_back(turned(b, turns, flip)); }
}

void cellBoxesAt(const VoxelWorld &world, int x, int y, int z, std::vector<Box> &out) {
    const Cell cell = world.get(x, y, z);
    cellBoxes(Around(world, glm::ivec3(x, y, z)), cell, out);
    // A plant stands on the skin of the ground under it (World/Land.hpp), where it is drawn: it
    // may reach out of its cell — down where the ground has sunk, up where it has risen.
    if (!cell.isAir() && cell.shape() == Shape::Cross) {
        const float moved = Land::standing(world, x, y - 1, z, static_cast<float>(x) + 0.5f, static_cast<float>(z) + 0.5f) - static_cast<float>(y);
        for (Box &b : out) {
            b.min.y += moved;
            b.max.y += moved;
        }
    }
}

namespace {

    // A ray that runs along an axis has no direction across it: it never leaves the cells it
    // starts between, and meets a box only when it starts between its sides.
    constexpr float ALONG_AXIS = 1e-7f;

    bool rayBox(vec3 origin, vec3 direction, const Box &box, float &tNear, int &axis, float &sign) {
        float t0 = 0.f, t1 = std::numeric_limits<float>::max();
        axis = -1;
        for (int a = 0; a < 3; a++) {
            if (std::abs(direction[a]) < ALONG_AXIS) {
                if (origin[a] < box.min[a] || origin[a] > box.max[a]) { return false; }
                continue;
            }
            const float inverse = 1.f / direction[a];
            float ta = (box.min[a] - origin[a]) * inverse;
            float tb = (box.max[a] - origin[a]) * inverse;
            float s = -1.f;
            if (ta > tb) {
                std::swap(ta, tb);
                s = 1.f;
            }
            if (ta > t0) {
                t0 = ta;
                axis = a;
                sign = s;
            }
            t1 = std::min(t1, tb);
            if (t0 > t1) { return false; }
        }
        tNear = t0;
        return true;
    }

} // namespace

bool raycast(const VoxelWorld &world, vec3 origin, vec3 direction, float maxDistance, RayHit &hit, bool plants) {
    direction = glm::normalize(direction);
    glm::ivec3 cell(static_cast<int>(std::floor(origin.x)), static_cast<int>(std::floor(origin.y)), static_cast<int>(std::floor(origin.z)));
    const glm::ivec3 step(direction.x > 0 ? 1 : -1, direction.y > 0 ? 1 : -1, direction.z > 0 ? 1 : -1);
    vec3 tMax, tDelta;
    for (int a = 0; a < 3; a++) {
        if (std::abs(direction[a]) < ALONG_AXIS) {
            tMax[a] = tDelta[a] = std::numeric_limits<float>::infinity();
            continue;
        }
        const float boundary = static_cast<float>(cell[a] + (step[a] > 0 ? 1 : 0));
        tMax[a] = (boundary - origin[a]) / direction[a];
        tDelta[a] = std::abs(1.f / direction[a]);
    }
    std::vector<Box> boxes;
    float travelled = 0.f;
    glm::ivec3 enteredNormal(0);
    while (travelled <= maxDistance) {
        const Cell c = world.get(cell.x, cell.y, cell.z);
        float best = std::numeric_limits<float>::max();
        glm::ivec3 bestCell = cell, bestNormal(0);
        // The ground under the open air is met at its skin (World/Land.hpp) — in its own cell,
        // and in the cell over it where the skin rises out of its cell.
        const float leaves = std::min(std::min(std::min(tMax.x, tMax.y), tMax.z), maxDistance);
        Land::Top top;
        const bool skin = Land::top(world, cell.x, cell.y, cell.z, top);
        if (skin) {
            const vec3 from = origin - vec3(cell);
            const vec3 entry = from + direction * travelled;
            float met = 0.f;
            if (entry.y <= Land::topAt(top, std::clamp(entry.x, 0.f, 1.f), std::clamp(entry.z, 0.f, 1.f)) + 1e-4f) {
                // Into the cell under its skin: through a side of the bank it is, or from below.
                best = travelled;
                bestNormal = enteredNormal;
            } else if (Land::rayTop(top, from, direction, travelled, leaves, met)) {
                best = met;
                bestNormal = glm::ivec3(0, 1, 0);
            }
        } else if (Land::top(world, cell.x, cell.y - 1, cell.z, top) && *std::max_element(top.begin(), top.end()) > 1.f) {
            float met = 0.f;
            if (Land::rayTop(top, origin - vec3(cell.x, cell.y - 1, cell.z), direction, travelled, leaves, met)) {
                best = met;
                bestCell = glm::ivec3(cell.x, cell.y - 1, cell.z);
                bestNormal = glm::ivec3(0, 1, 0);
            }
        }
        // The boxes of a cell; `within` — only what the ray meets before it leaves the cell it is in.
        const auto meetBoxes = [&](glm::ivec3 at, float within) {
            cellBoxesAt(world, at.x, at.y, at.z, boxes);
            for (const Box &b : boxes) {
                const Box inWorld{b.min + vec3(at), b.max + vec3(at)};
                float t = 0.f, sign = 0.f;
                int axis = -1;
                if (!rayBox(origin, direction, inWorld, t, axis, sign) || t > within || t >= best) { continue; }
                best = t;
                bestCell = at;
                bestNormal = glm::ivec3(0);
                if (axis >= 0) {
                    bestNormal[axis] = static_cast<int>(sign);
                } else {
                    bestNormal = enteredNormal;
                }
            }
        };
        if (!skin && !c.isAir() && c.shape() != Shape::Cross) { meetBoxes(cell, maxDistance); }
        // A plant stands on the skin (cellBoxesAt): it reaches into the cell under it where the
        // ground has sunk, and into the cell over it where it has risen — it is met in the cell
        // the ray is in, in its turn with the ground there.
        if (plants) {
            if (!c.isAir() && c.shape() == Shape::Cross) { meetBoxes(cell, leaves + 1e-4f); }
            for (int dy : {1, -1}) {
                const glm::ivec3 at(cell.x, cell.y + dy, cell.z);
                const Cell plant = world.get(at.x, at.y, at.z);
                if (!plant.isAir() && plant.shape() == Shape::Cross) { meetBoxes(at, leaves + 1e-4f); }
            }
        }
        if (best < std::numeric_limits<float>::max()) {
            hit.cell = bestCell;
            hit.normal = bestNormal;
            hit.distance = best;
            hit.point = origin + direction * best;
            return true;
        }
        // To the next cell along the ray.
        int axis = 0;
        if (tMax.y < tMax[axis]) { axis = 1; }
        if (tMax.z < tMax[axis]) { axis = 2; }
        travelled = tMax[axis];
        tMax[axis] += tDelta[axis];
        cell[axis] += step[axis];
        enteredNormal = glm::ivec3(0);
        enteredNormal[axis] = -step[axis];
        if (cell.y < -2 || cell.y > VoxelWorld::SIZE_Y + 2) { break; }
    }
    return false;
}

} // namespace nl
