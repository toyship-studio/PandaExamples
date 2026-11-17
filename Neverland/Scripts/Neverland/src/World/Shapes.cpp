#include "World/Shapes.hpp"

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
    switch (neighbour.shape()) {
        case Shape::Cube:
        case Shape::Panel:
        case Shape::Fence:
        case Shape::Post: return true;
        case Shape::Model:
            // A window and a door stand across their facing: a wall joins the one in its line,
            // not the one it would meet face on.
            return (neighbour.kind == Kinds::WINDOW || neighbour.kind == Kinds::DOOR_LOW || neighbour.kind == Kinds::DOOR_HIGH) &&
                   (static_cast<int>(neighbour.facing()) & 1) != (side & 1);
        default: return false;
    }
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

namespace {
    // The slab of a door stands across the cell near its middle; open, it lies along the side
    // where its hinge is.
    constexpr float DOOR_SHIFT = 4.6f / 16.f;
} // namespace

glm::vec3 doorOpened(glm::vec3 p) {
    return glm::vec3(p.z - DOOR_SHIFT, p.y, 1.f - p.x);
}

glm::vec3 doorOpenedNormal(glm::vec3 n) {
    return glm::vec3(n.z, n.y, -n.x);
}

void cellBoxes(const Cell &cell, std::vector<Box> &out, StairForm form, uint8_t joins) {
    out.clear();
    if (cell.isAir()) { return; }
    const int turns = static_cast<int>(cell.facing());
    const bool flip = cell.flipped();
    std::vector<Box> local;
    switch (cell.shape()) {
        case Shape::Cube: local.push_back({vec3(0), vec3(1)}); break;
        case Shape::Slab: local.push_back({vec3(0), vec3(1, 0.5f, 1)}); break;
        case Shape::Corner: form = StairForm::OuterRight; [[fallthrough]];
        case Shape::Stair:
        case Shape::Slope:
            // The low half, and what of the upper half the form leaves high (the cell facing
            // north: its high side at +Z, the left of a climber at +X).
            local.push_back({vec3(0), vec3(1, 0.5f, 1)});
            switch (form) {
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
        case Shape::Panel: wallBoxes(joins, out); return; // in the directions of the world: it does not turn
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
            // The bounds of the model in this cell: a chair is picked and bumped into as one thing.
            Box box = Models::cellBounds(cell.kind);
            if ((cell.kind == Kinds::DOOR_LOW || cell.kind == Kinds::DOOR_HIGH) && cell.toggled()) {
                const vec3 a = doorOpened(box.min), b = doorOpened(box.max);
                box = {glm::clamp(glm::min(a, b), vec3(0.f), vec3(1.f)), glm::clamp(glm::max(a, b), vec3(0.f), vec3(1.f))};
            }
            local.push_back(box);
            break;
        }
        case Shape::Count: return;
    }
    const bool canFlip = cell.shape() == Shape::Slab || cell.shape() == Shape::Stair || cell.shape() == Shape::Slope ||
                         cell.shape() == Shape::Corner;
    for (const Box &b : local) { out.push_back(turned(b, turns, flip && canFlip)); }
}

void cellBoxesAt(const VoxelWorld &world, int x, int y, int z, std::vector<Box> &out) {
    const Cell cell = world.get(x, y, z);
    const auto around = [&](glm::ivec3 o) { return world.get(x + o.x, y + o.y, z + o.z); };
    cellBoxes(cell, out, stairFormOf(cell, around), cell.shape() == Shape::Panel ? wallJoinsOf(around) : WallJoin::ROW);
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
        if (!c.isAir() && (plants || c.shape() != Shape::Cross)) {
            cellBoxesAt(world, cell.x, cell.y, cell.z, boxes);
            float best = std::numeric_limits<float>::max();
            glm::ivec3 bestNormal(0);
            for (const Box &b : boxes) {
                const Box world{b.min + vec3(cell), b.max + vec3(cell)};
                float t = 0.f, sign = 0.f;
                int axis = -1;
                if (!rayBox(origin, direction, world, t, axis, sign) || t > maxDistance) { continue; }
                if (t < best) {
                    best = t;
                    bestNormal = glm::ivec3(0);
                    if (axis >= 0) {
                        bestNormal[axis] = static_cast<int>(sign);
                    } else {
                        bestNormal = enteredNormal;
                    }
                }
            }
            if (best < std::numeric_limits<float>::max()) {
                hit.cell = cell;
                hit.normal = bestNormal;
                hit.distance = best;
                hit.point = origin + direction * best;
                return true;
            }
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
