#include "Game/Builder.hpp"

#include "Game/Player.hpp"
#include "World/Figures.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

Facing facingFromYaw(float yaw) {
    // The front of the block looks back at the player: against the direction the player looks.
    const float x = std::sin(yaw), z = std::cos(yaw);
    if (std::abs(x) > std::abs(z)) { return x > 0 ? Facing::East : Facing::West; }
    return z > 0 ? Facing::South : Facing::North;
}

std::vector<Shape> Builder::shapesOf(Kind kind) {
    const BlockInfo &info = Blocks::info(kind);
    if (info.shape == Shape::Cross) { return {Shape::Cross}; }
    if (info.shape == Shape::Model) { return {Shape::Model}; }
    if (!info.material) { return {Shape::Cube}; }
    // The plain and the thin shapes, the roofs and what is round for every material; the rest of
    // architecture for one it suits.
    std::vector<Shape> out;
    for (Shape shape : Blocks::shapes()) {
        if (Blocks::shape(shape).every || info.ornate) { out.push_back(shape); }
    }
    return out;
}

Shape Builder::defaultShape(Kind kind) {
    return Blocks::info(kind).shape;
}

Shape Builder::fitShape(Kind kind, Shape shape) {
    // A shape the kind does not take gives way to the one it has by itself: a roof for roof tiles.
    const std::vector<Shape> allowed = shapesOf(kind);
    return std::find(allowed.begin(), allowed.end(), shape) == allowed.end() ? defaultShape(kind) : shape;
}

int Builder::completeThings(VoxelWorld &world) {
    int taken = 0;
    for (const CellEdit &edit : world.edits()) {
        const std::vector<Kind> &parts = Blocks::parts(edit.cell.kind);
        if (parts.size() < 2 || parts.front() != edit.cell.kind) { continue; }
        // All of its other cells, or none: half an arch is not an arch.
        bool whole = true, room = true;
        for (Kind part : parts) {
            if (part == edit.cell.kind) { continue; }
            const glm::ivec3 other = glm::ivec3(edit.x, edit.y, edit.z) + partOffset(part, edit.cell.facing());
            const Cell there = world.get(other.x, other.y, other.z);
            whole = whole && there.kind == part;
            room = room && VoxelWorld::inside(other.x, other.y, other.z) && (there.isAir() || Blocks::info(there.kind).replaceable);
        }
        if (whole || !room) { continue; }
        for (Kind part : parts) {
            if (part == edit.cell.kind) { continue; }
            const glm::ivec3 other = glm::ivec3(edit.x, edit.y, edit.z) + partOffset(part, edit.cell.facing());
            Cell cell = edit.cell;
            cell.kind = part;
            taken += world.edit(other.x, other.y, other.z, cell) ? 1 : 0;
        }
    }
    return taken;
}

bool Builder::usable(const Cell &cell) {
    if (cell.shape() != Shape::Model) { return false; }
    const BlockInfo &info = Blocks::info(cell.kind);
    return info.opening != Opening::None || info.glow > 0; // what opens, and what is lit and put out
}

void Builder::partners(glm::ivec3 cell, const Cell &content, std::vector<glm::ivec3> &out) const {
    out.clear();
    out.push_back(cell);
    const std::vector<Kind> &parts = Blocks::parts(content.kind);
    if (parts.size() < 2) { return; }
    // The other cells of a bed, a door, an arch: where each stands from the first cell — when it
    // is there (an arch of an island built before this one grew is one cell).
    const glm::ivec3 first = cell - partOffset(content.kind, content.facing());
    for (Kind part : parts) {
        if (part == content.kind) { continue; }
        const glm::ivec3 other = first + partOffset(part, content.facing());
        const Cell there = m_world.get(other.x, other.y, other.z);
        if (there.kind == part && there.facing() == content.facing()) { out.push_back(other); }
    }
}

bool Builder::placement(const RayHit &hit, const Player &player, const Brush &brush, glm::ivec3 &cell, Cell &content) const {
    const Cell hitCell = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    const Shape shape = fitShape(brush.kind, brush.shape);

    // A slab onto the open side of a slab of its kind: the two make the full block.
    if (shape == Shape::Slab && hitCell.kind == brush.kind && hitCell.shape() == Shape::Slab &&
        ((!hitCell.flipped() && hit.normal.y > 0) || (hitCell.flipped() && hit.normal.y < 0))) {
        cell = hit.cell;
        content = Cell();
        content.kind = brush.kind;
        content.set(Shape::Cube, Facing::North);
        content.paint = hitCell.paint;
        return !(VoxelWorld::isSolid(content) && player.overlapsCell(cell.x, cell.y, cell.z));
    }

    const bool replace = !hitCell.isAir() && Blocks::info(hitCell.kind).replaceable;
    cell = replace ? hit.cell : hit.cell + hit.normal;
    if (!VoxelWorld::inside(cell.x, cell.y, cell.z)) { return false; }
    if (!givesWay(cell)) { return false; }

    // On the side of a block a torch is the torch of a wall, a chain runs out of the wall: a kind
    // of its own.
    const bool onSide = hit.normal.y == 0 && !replace;
    const Kind kind = onSide && Blocks::info(brush.kind).onSide != 0 ? Blocks::info(brush.kind).onSide : brush.kind;
    const BlockInfo &info = Blocks::info(kind);
    // The front of the block looks at the player; what hangs on a wall — a painting, a pilaster —
    // looks out of the wall.
    const ShapeInfo &form = Blocks::shape(shape);
    const Facing outOfSide = hit.normal.x > 0 ? Facing::East : hit.normal.x < 0 ? Facing::West : hit.normal.z > 0 ? Facing::South : Facing::North;
    Facing facing = facingFromYaw(player.yaw());
    if ((info.wall || (info.material && form.onWall)) && onSide) { facing = outOfSide; }
    // How a piece of a figure and what may lie on a wall stand:
    //   - put against a piece of its own shape it goes on as that one stands — the next cell of
    //     a row, of a pile;
    //   - a piece of an arch or of a gable put on the side of a block goes on from that side:
    //     its row runs out of it — an arch springs from the pier one taps. Put on a floor or
    //     under a ceiling, its row lies across the look of the player;
    //   - a half arch rises away from the player, or from the side it was put on;
    //   - a pediment, a blind arch and a column put on the side of a wall lie on that wall: the
    //     pediment over a window, a half column. A pediment does so too when a wall stands
    //     right behind where it is put.
    bool engaged = false;
    if (info.material) {
        const bool arched = form.figure == FigureKind::Arch || form.figure == FigureKind::Gable;
        const bool onWall = onSide && Blocks::isBulk(hitCell.kind, hitCell.shape());
        const auto wallBehind = [&] {
            const glm::ivec3 behind = cell - facingVector(facing);
            const Cell back = m_world.get(behind.x, behind.y, behind.z);
            return Blocks::isBulk(back.kind, back.shape());
        };
        if (!replace && hitCell.shape() == shape && Blocks::info(hitCell.kind).material && (arched || form.engages || shape == Shape::Niche)) {
            facing = hitCell.facing();
            engaged = hitCell.engaged();
        } else if (shape == Shape::ArchHalf) {
            if (onSide) { facing = static_cast<Facing>((static_cast<int>(outOfSide) + 2) & 3); }
        } else if (shape == Shape::ArchBlind) {
            engaged = true;
            if (onSide) { facing = outOfSide; }
        } else if (arched && form.engages && (onWall || (!onSide && wallBehind()))) {
            engaged = true;
            if (onSide) { facing = outOfSide; }
        } else if (arched) {
            if (onSide) { facing = hit.normal.x != 0 ? Facing::North : Facing::East; }
        } else if (form.engages && onWall) {
            engaged = true;
            facing = outOfSide;
        }
    }
    bool flip = false;
    if ((info.material && form.flips) || info.opening == Opening::Shutter) {
        // Against a ceiling, or on the upper half of a side: the shape hangs from above.
        const float fraction = hit.point.y - std::floor(hit.point.y);
        flip = hit.normal.y < 0 || (hit.normal.y == 0 && fraction > 0.5f);
    } else if (info.hangs) {
        flip = hit.normal.y < 0; // a lantern put against a ceiling hangs from it
    }
    // A shutter put on the side of a wall begins open: it stands against that wall. On a floor
    // or under a ceiling it lies shut — a hatch.
    const bool open = info.opening == Opening::Shutter && onSide;
    content = Cell();
    content.kind = kind;
    content.set(shape, facing, flip, open);
    content.engage(engaged);
    content.paint = info.paintable ? brush.paint : 0;

    // A solid block is not placed into a player.
    if (VoxelWorld::isSolid(content) && player.overlapsCell(cell.x, cell.y, cell.z)) { return false; }
    // The other cells of a bed, a door or an arch must be free too.
    for (Kind part : Blocks::parts(kind)) {
        if (part == kind) { continue; }
        const glm::ivec3 other = cell + partOffset(part, facing);
        if (!VoxelWorld::inside(other.x, other.y, other.z)) { return false; }
        if (!givesWay(other)) { return false; }
        if (Blocks::info(part).solid && player.overlapsCell(other.x, other.y, other.z)) { return false; }
    }
    return true;
}

bool Builder::givesWay(glm::ivec3 cell) const {
    const Cell there = m_world.get(cell.x, cell.y, cell.z);
    if (there.isAir() || Blocks::info(there.kind).replaceable) { return true; }
    // A piece of a figure so thin that nothing of it can be touched — the tip of a round wall in
    // the corner of a cell: what is put there takes its place.
    if (Blocks::shape(there.shape()).figure == FigureKind::None) { return false; }
    std::vector<Box> boxes;
    cellBoxesAt(m_world, cell.x, cell.y, cell.z, boxes);
    return boxes.empty();
}

bool Builder::build(const RayHit &hit, const Player &player, const Brush &brush) {
    glm::ivec3 cell;
    Cell content;
    if (!placement(hit, player, brush, cell, content)) { return false; }
    Step step;
    step.push_back({cell, m_world.at(cell.x, cell.y, cell.z), content});
    for (Kind part : Blocks::parts(content.kind)) {
        if (part == content.kind) { continue; }
        const glm::ivec3 other = cell + partOffset(part, content.facing());
        Cell partCell = content;
        partCell.kind = part;
        step.push_back({other, m_world.at(other.x, other.y, other.z), partCell});
    }
    return apply(std::move(step));
}

bool Builder::erase(const RayHit &hit) {
    const Cell target = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    if (target.isAir()) { return false; }
    std::vector<glm::ivec3> cells;
    partners(hit.cell, target, cells);
    Step step;
    for (const glm::ivec3 &c : cells) {
        if (!VoxelWorld::inside(c.x, c.y, c.z)) { continue; }
        step.push_back({c, m_world.at(c.x, c.y, c.z), Cell()});
    }
    return apply(std::move(step));
}

bool Builder::paint(const RayHit &hit, uint8_t paintIndex) {
    const Cell target = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    if (target.isAir() || !Blocks::info(target.kind).paintable) { return false; }
    std::vector<glm::ivec3> cells;
    partners(hit.cell, target, cells);
    Step step;
    for (const glm::ivec3 &c : cells) {
        if (!VoxelWorld::inside(c.x, c.y, c.z)) { continue; }
        Cell after = m_world.at(c.x, c.y, c.z);
        if (after.isAir()) { continue; }
        after.paint = paintIndex;
        step.push_back({c, m_world.at(c.x, c.y, c.z), after});
    }
    return apply(std::move(step));
}

bool Builder::pick(const RayHit &hit, Brush &brush) const {
    const Cell target = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    if (target.isAir()) { return false; }
    brush.kind = Blocks::held(target.kind); // any cell of a bed gives the bed, a torch on a wall the torch
    // A corner of the islands built before is a roof now: it turns by itself.
    brush.shape = target.shape() == Shape::Corner ? Shape::Slope : target.shape();
    brush.paint = target.paint;
    return true;
}

bool Builder::use(const RayHit &hit) {
    const Cell target = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    if (!usable(target)) { return false; }
    std::vector<glm::ivec3> cells;
    partners(hit.cell, target, cells);
    Step step;
    for (const glm::ivec3 &c : cells) {
        if (!VoxelWorld::inside(c.x, c.y, c.z)) { continue; }
        Cell after = m_world.at(c.x, c.y, c.z);
        if (after.isAir()) { continue; }
        after.toggle();
        step.push_back({c, m_world.at(c.x, c.y, c.z), after});
    }
    return apply(std::move(step));
}

bool Builder::areaCorner(const RayHit &hit, Tool tool, glm::ivec3 &corner) const {
    if (tool != Tool::Build) {
        corner = hit.cell;
        return !m_world.get(hit.cell.x, hit.cell.y, hit.cell.z).isAir();
    }
    const Cell hitCell = m_world.get(hit.cell.x, hit.cell.y, hit.cell.z);
    const bool replace = !hitCell.isAir() && Blocks::info(hitCell.kind).replaceable;
    corner = replace ? hit.cell : hit.cell + hit.normal;
    return VoxelWorld::inside(corner.x, corner.y, corner.z);
}

int Builder::areaSize(glm::ivec3 a, glm::ivec3 b) {
    const glm::ivec3 size = glm::abs(b - a) + glm::ivec3(1);
    return size.x * size.y * size.z;
}

namespace {
    template<typename Visit>
    void eachCell(glm::ivec3 a, glm::ivec3 b, Visit &&visit) {
        const glm::ivec3 lo = glm::min(a, b), hi = glm::max(a, b);
        for (int y = lo.y; y <= hi.y; y++) {
            for (int z = lo.z; z <= hi.z; z++) {
                for (int x = lo.x; x <= hi.x; x++) {
                    if (VoxelWorld::inside(x, y, z)) { visit(glm::ivec3(x, y, z)); }
                }
            }
        }
    }
} // namespace

bool Builder::buildArea(glm::ivec3 a, glm::ivec3 b, const Player &player, const Brush &brush) {
    // A thing of several cells — a bed, a door, an arch — is placed one by one.
    if (areaSize(a, b) > MAX_AREA || Blocks::parts(brush.kind).size() > 1) { return false; }
    const BlockInfo &info = Blocks::info(brush.kind);
    const Shape shape = fitShape(brush.kind, brush.shape);
    const Facing facing = facingFromYaw(player.yaw());
    Cell content;
    content.kind = brush.kind;
    content.set(shape, facing);
    content.paint = info.paintable ? brush.paint : 0;
    const bool solid = VoxelWorld::isSolid(content);
    Step step;
    const auto put = [&](glm::ivec3 c, const Cell &piece) {
        if (!givesWay(c) || (solid && player.overlapsCell(c.x, c.y, c.z))) { return; }
        step.push_back({c, m_world.at(c.x, c.y, c.z), piece});
    };
    if (info.material && Blocks::shape(shape).figure != FigureKind::None) {
        // A figure of many cells: the one that fits the box — an arch across it, a dome as wide
        // and as high as it —, not a box of its pieces.
        std::vector<CellEdit> cells;
        figureCells(content, glm::min(a, b), glm::max(a, b), facing, cells);
        for (const CellEdit &edit : cells) {
            const glm::ivec3 c(edit.x, edit.y, edit.z);
            if (VoxelWorld::inside(c.x, c.y, c.z)) { put(c, edit.cell); }
        }
        return apply(std::move(step));
    }
    eachCell(a, b, [&](glm::ivec3 c) { put(c, content); });
    return apply(std::move(step));
}

bool Builder::eraseArea(glm::ivec3 a, glm::ivec3 b) {
    if (areaSize(a, b) > MAX_AREA) { return false; }
    Step step;
    std::vector<glm::ivec3> cells;
    eachCell(a, b, [&](glm::ivec3 c) {
        const Cell there = m_world.at(c.x, c.y, c.z);
        if (there.isAir()) { return; }
        // The other cells of a bed, a door or an arch go too, inside the box or not.
        partners(c, there, cells);
        if (cells.size() == 1) {
            step.push_back({c, there, Cell()});
            return;
        }
        for (const glm::ivec3 &p : cells) {
            if (!VoxelWorld::inside(p.x, p.y, p.z)) { continue; }
            const bool listed = std::any_of(step.begin(), step.end(), [&](const Change &ch) { return ch.cell == p; });
            if (!listed) { step.push_back({p, m_world.at(p.x, p.y, p.z), Cell()}); }
        }
    });
    return apply(std::move(step));
}

bool Builder::paintArea(glm::ivec3 a, glm::ivec3 b, uint8_t paintIndex) {
    if (areaSize(a, b) > MAX_AREA) { return false; }
    Step step;
    eachCell(a, b, [&](glm::ivec3 c) {
        const Cell there = m_world.at(c.x, c.y, c.z);
        if (there.isAir() || !Blocks::info(there.kind).paintable) { return; }
        Cell after = there;
        after.paint = paintIndex;
        step.push_back({c, there, after});
    });
    return apply(std::move(step));
}

bool Builder::apply(Step step) {
    bool changed = false;
    for (const Change &c : step) { changed = m_world.edit(c.cell.x, c.cell.y, c.cell.z, c.after) || changed; }
    if (!changed) { return false; }
    m_history.push_back(std::move(step));
    if (m_history.size() > 200) { m_history.erase(m_history.begin()); }
    return true;
}

bool Builder::undo() {
    if (m_history.empty()) { return false; }
    Step step = std::move(m_history.back());
    m_history.pop_back();
    for (auto it = step.rbegin(); it != step.rend(); ++it) { m_world.edit(it->cell.x, it->cell.y, it->cell.z, it->before); }
    return true;
}

} // namespace nl
