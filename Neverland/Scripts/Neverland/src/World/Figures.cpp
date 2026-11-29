#include "World/Figures.hpp"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace nl {

namespace {

    using glm::ivec3;
    using glm::vec2;

    int dotOf(ivec3 a, ivec3 b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    constexpr float PI = 3.14159265f;
    // What is left of an arch over its line at least: its crown.
    constexpr float CROWN = 0.125f;
    // A piece thinner than this is no piece: the cell is outside the figure.
    constexpr float EDGE = FIGURE_SKIN;
    // A keel: a half circle that ends 20° before its top, and from there an arc bent the other way
    // up to the point. In halves of the span: the radius of that arc — its middle lies as far from
    // the upright of the keel, so the two arcs meet in a point —, and the height of the point.
    constexpr float KEEL_SIN = 0.34202f, KEEL_COS = 0.93969f, KEEL_RADIUS = 0.51981f, KEEL_TOP = 1.42815f;
    constexpr float POINTED_TOP = 0.8660254f; // the height of a pointed arch, in spans

    // ---- the group of a cell

    // A group as it was found: its box and what the kinds of figures ask of its cells, from the
    // cell that asked.
    struct Found {
        ivec3 lo{0}, hi{0};
        bool whole = false; // false — it is larger than a figure may be
        // A figure in a plane: the lowest cell — toward its foot — of the first and of the last
        // column of its row.
        int footFirst = 0, footLast = 0;
        // A round one, of its lowest layer: which corners of the box hold a cell (1 — low x and
        // low z, 2 — high x, 4 — high z, 8 — both high), and which middles of its sides
        // (1 — the side of low x, 2 — of high x, 4 — of low z, 8 — of high z).
        uint8_t corners = 0, middles = 0;
    };

    int upOf(const Cell &self) {
        return figureHangs(self) ? -1 : 1;
    }

    // The group of a cell: the cells of its figure that touch, from the cell (`members`: where
    // each of them is from it).
    Found search(const Around &around, const Cell &self, std::vector<ivec3> &members) {
        const FigureKind kind = Blocks::shape(self.shape()).figure;
        ivec3 steps[26];
        int stepCount = 0;
        const ivec3 axis = glm::abs(figureAlong(self));
        for (int dy = -1; dy <= 1; dy++) {
            for (int dz = -1; dz <= 1; dz++) {
                for (int dx = -1; dx <= 1; dx++) {
                    const ivec3 step(dx, dy, dz);
                    if (step == ivec3(0)) { continue; }
                    // A row and its rows; a layer; all around.
                    if ((kind == FigureKind::Arch || kind == FigureKind::Gable) && step - axis * dotOf(step, axis) != ivec3(0, dy, 0)) { continue; }
                    if (kind == FigureKind::Ring && dy != 0) { continue; }
                    steps[stepCount++] = step;
                }
            }
        }
        constexpr int RUN = FIGURE_RUN, ROWS = FIGURE_ROWS, WIDE = 2 * RUN + 1, HIGH = 2 * ROWS + 1;
        static thread_local std::vector<uint8_t> seen; // 1 — looked at, 2 — a cell of the group
        seen.assign(static_cast<size_t>(WIDE) * WIDE * HIGH, 0);
        const auto slot = [&](ivec3 o) { return static_cast<size_t>((o.x + RUN) + WIDE * ((o.z + RUN) + WIDE * (o.y + ROWS))); };
        const auto inWindow = [&](ivec3 o) { return std::abs(o.x) <= RUN && std::abs(o.z) <= RUN && std::abs(o.y) <= ROWS; };
        members.clear();
        members.push_back(ivec3(0));
        seen[slot(ivec3(0))] = 2;
        bool beyond = false;
        for (size_t i = 0; i < members.size(); i++) {
            const ivec3 at = members[i];
            for (int s = 0; s < stepCount; s++) {
                const ivec3 next = at + steps[s];
                if (!inWindow(next)) {
                    beyond = beyond || sameFigure(self, around(next));
                    continue;
                }
                uint8_t &mark = seen[slot(next)];
                if (mark != 0) { continue; }
                mark = 1;
                if (!sameFigure(self, around(next))) { continue; }
                mark = 2;
                members.push_back(next);
            }
        }
        Found found;
        for (const ivec3 &m : members) {
            found.lo = glm::min(found.lo, m);
            found.hi = glm::max(found.hi, m);
        }
        const ivec3 size = found.hi - found.lo + ivec3(1);
        found.whole = !beyond && size.x <= FIGURE_RUN && size.z <= FIGURE_RUN && size.y <= FIGURE_ROWS;
        const auto has = [&](ivec3 o) { return inWindow(o) && seen[slot(o)] == 2; };
        if (kind == FigureKind::Arch || kind == FigureKind::Gable) {
            const int up = upOf(self), first = dotOf(found.lo, axis), last = dotOf(found.hi, axis);
            found.footFirst = found.footLast = FIGURE_ROWS + 1;
            for (const ivec3 &m : members) {
                const int column = dotOf(m, axis);
                if (column == first) { found.footFirst = std::min(found.footFirst, m.y * up); }
                if (column == last) { found.footLast = std::min(found.footLast, m.y * up); }
            }
        } else if (kind == FigureKind::Ring || kind == FigureKind::Dome) {
            const int y = found.lo.y, x0 = found.lo.x, x1 = found.hi.x, z0 = found.lo.z, z1 = found.hi.z;
            found.corners = static_cast<uint8_t>((has(ivec3(x0, y, z0)) ? 1 : 0) | (has(ivec3(x1, y, z0)) ? 2 : 0) | (has(ivec3(x0, y, z1)) ? 4 : 0) |
                                                 (has(ivec3(x1, y, z1)) ? 8 : 0));
            // The middle of a side: one cell, or either of the two the middle lies between.
            const auto middle = [&](bool alongZ, int fixed) {
                const int a = alongZ ? z0 : x0, b = alongZ ? z1 : x1;
                for (int m : {(a + b) / 2, (a + b + 1) / 2}) {
                    if (has(alongZ ? ivec3(fixed, y, m) : ivec3(m, y, fixed))) { return true; }
                }
                return false;
            };
            found.middles = static_cast<uint8_t>((middle(true, x0) ? 1 : 0) | (middle(true, x1) ? 2 : 0) | (middle(false, z0) ? 4 : 0) | (middle(false, z1) ? 8 : 0));
        }
        return found;
    }

    // The groups found in a world since its cells changed last: a cell of a figure is asked for
    // many times — by the mesh, by a ray, by the steps of a player — and its group once.
    struct Memory {
        uint32_t world = 0, revision = 0;
        std::unordered_map<uint32_t, uint32_t> where; // cell → its group
        std::vector<Found> found;                     // in the cells of the world
    };

    uint32_t keyOf(ivec3 cell) {
        return static_cast<uint32_t>((cell.y * VoxelWorld::SIZE_Z + cell.z) * VoxelWorld::SIZE_X + cell.x);
    }

    Found groupOf(const Around &around, const Cell &self) {
        static thread_local std::vector<ivec3> members;
        const VoxelWorld *world = around.world();
        const ivec3 cell = around.cell();
        // Only a cell as it stands in the world is remembered.
        if (world == nullptr || !VoxelWorld::inside(cell.x, cell.y, cell.z) || !world->at(cell.x, cell.y, cell.z).sameContent(self)) {
            return search(around, self, members);
        }
        static thread_local Memory memory;
        if (memory.world != world->id() || memory.revision != world->revision() || memory.where.size() > 60000) {
            memory.where.clear();
            memory.found.clear();
            memory.world = world->id();
            memory.revision = world->revision();
        }
        // Kept in the cells of the world; given from the cell that asks.
        const int up = upOf(self);
        const auto from = [&](Found found, ivec3 origin, int sign) {
            found.lo += origin * sign;
            found.hi += origin * sign;
            found.footFirst += origin.y * up * sign;
            found.footLast += origin.y * up * sign;
            return found;
        };
        const auto known = memory.where.find(keyOf(cell));
        if (known != memory.where.end()) { return from(memory.found[known->second], cell, -1); }
        const Found found = search(around, self, members);
        const uint32_t index = static_cast<uint32_t>(memory.found.size());
        memory.found.push_back(from(found, cell, 1));
        for (const ivec3 &member : members) {
            const ivec3 at = cell + member;
            if (VoxelWorld::inside(at.x, at.y, at.z)) { memory.where[keyOf(at)] = index; }
        }
        return found;
    }

    // ---- the lines of arches and gables

    Curve curveOf(Shape shape) {
        switch (shape) {
            case Shape::ArchPointed: return Curve::Pointed;
            case Shape::ArchKeel:
            case Shape::GableKeel: return Curve::Keel;
            case Shape::ArchHalf: return Curve::Quarter;
            case Shape::Gable:
            case Shape::Pediment: return Curve::Triangle;
            case Shape::GableRound:
            case Shape::PedimentRound: return Curve::Segment;
            default: return Curve::Round;
        }
    }

    // The band along a framed and a blind arch: wider on a wider arch.
    float bandOf(int count) {
        return std::clamp(0.13f + 0.03f * static_cast<float>(count), 0.16f, 0.36f);
    }
    // What is left of an arch over its line at least. A framed arch leaves room for its band and
    // for the keystone over it.
    float crownOf(Shape shape, int count) {
        return shape == Shape::ArchMolded ? bandOf(count) + 0.12f : CROWN;
    }

    // How high a line gets by itself over a span.
    float naturalRise(Curve curve, int count) {
        const float span = static_cast<float>(count);
        switch (curve) {
            case Curve::Pointed: return POINTED_TOP * span;
            case Curve::Keel: return KEEL_TOP * 0.5f * span;
            case Curve::Quarter: return span;
            default: return 0.5f * span;
        }
    }
    // The rows an arch of a span takes to rise that high under its crown.
    int naturalRows(Curve curve, int count) {
        if (curve == Curve::Round) { return std::max(1, (count + 1) / 2); }
        if (curve == Curve::Quarter) { return count; }
        return std::max(1, static_cast<int>(std::ceil(naturalRise(curve, count) + CROWN - 1e-3f)));
    }

    // The rows an arch of a shape takes to rise as high as its line does by itself.
    int archRows(Shape shape, Curve curve, int count) {
        if (shape != Shape::ArchMolded) { return naturalRows(curve, count); }
        return std::max(1, static_cast<int>(std::ceil(naturalRise(curve, count) + crownOf(shape, count) - 1e-3f)));
    }

    // The whole line of a figure over its span, from x = 0 to x = count.
    void curvePoints(const Figure &figure, std::vector<vec2> &points) {
        points.clear();
        const float span = static_cast<float>(figure.count), half = span * 0.5f, rise = figure.rise;
        const auto mirror = [&] {
            for (size_t i = points.size() - 1; i-- > 0;) { points.push_back(vec2(span - points[i].x, points[i].y)); }
        };
        switch (figure.curve) {
            case Curve::Round: {
                // At even angles around the whole arch: close together where it rises steeply.
                const int steps = figure.count == 1 ? 12 : std::min(12 + 2 * figure.count, 32);
                for (int i = 0; i <= steps; i++) {
                    const float a = PI * static_cast<float>(i) / static_cast<float>(steps);
                    points.push_back(vec2(half * (1.f - std::cos(a)), rise * std::sin(a)));
                }
                break;
            }
            case Curve::Pointed: {
                const int steps = std::clamp(5 + figure.count, 6, 12);
                const float scale = rise / (POINTED_TOP * span);
                for (int i = 0; i <= steps; i++) {
                    const float a = PI - PI / 3.f * static_cast<float>(i) / static_cast<float>(steps);
                    points.push_back(vec2(span + span * std::cos(a), span * std::sin(a) * scale));
                }
                points.back().x = half;
                mirror();
                break;
            }
            case Curve::Keel: {
                const int low = std::clamp(4 + figure.count, 5, 10), high = std::clamp(3 + figure.count / 2, 4, 7);
                const float scale = rise / KEEL_TOP, quarter = PI * 0.5f, start = std::asin(KEEL_SIN);
                for (int i = 0; i <= low; i++) {
                    const float a = quarter - (quarter - start) * static_cast<float>(i) / static_cast<float>(low);
                    points.push_back(vec2(half - half * std::sin(a), std::cos(a) * scale));
                }
                for (int i = 1; i <= high; i++) {
                    const float a = (quarter - start) * (1.f - static_cast<float>(i) / static_cast<float>(high));
                    points.push_back(vec2(half - half * (KEEL_RADIUS - KEEL_RADIUS * std::cos(a)), (KEEL_TOP - KEEL_RADIUS * std::sin(a)) * scale));
                }
                points.back().x = half;
                mirror();
                break;
            }
            case Curve::Quarter: {
                const int steps = std::clamp(6 + 2 * figure.count, 8, 24);
                for (int i = 0; i <= steps; i++) {
                    const float a = PI * 0.5f * static_cast<float>(i) / static_cast<float>(steps);
                    points.push_back(vec2(span * (1.f - std::cos(a)), rise * std::sin(a)));
                }
                break;
            }
            case Curve::Triangle:
                points.push_back(vec2(0.f, 0.f));
                points.push_back(vec2(half, rise));
                points.push_back(vec2(span, 0.f));
                break;
            case Curve::Segment: {
                const float radius = (half * half + rise * rise) / (2.f * std::max(rise, 1e-3f));
                const float reach = std::asin(std::min(1.f, half / radius));
                const int steps = std::clamp(8 + 2 * figure.count, 8, 32);
                for (int i = 0; i <= steps; i++) {
                    const float a = -reach + 2.f * reach * static_cast<float>(i) / static_cast<float>(steps);
                    points.push_back(vec2(half + radius * std::sin(a), std::max(0.f, rise - radius + radius * std::cos(a))));
                }
                points.front() = vec2(0.f, 0.f);
                points.back() = vec2(span, 0.f);
                break;
            }
        }
    }

    float heightIn(const std::vector<vec2> &points, float x) {
        for (size_t i = 0; i + 1 < points.size(); i++) {
            if (x <= points[i + 1].x || i + 2 == points.size()) {
                const float span = points[i + 1].x - points[i].x;
                const float t = span > 1e-6f ? std::clamp((x - points[i].x) / span, 0.f, 1.f) : 0.f;
                return points[i].y + (points[i + 1].y - points[i].y) * t;
            }
        }
        return points.empty() ? 0.f : points.back().y;
    }

    // The lowest and the highest the line gets between two places of the span.
    void curveRange(const Figure &figure, float x0, float x1, float &low, float &high) {
        static thread_local std::vector<vec2> points;
        curvePoints(figure, points);
        low = std::min(heightIn(points, x0), heightIn(points, x1));
        high = std::max(heightIn(points, x0), heightIn(points, x1));
        for (const vec2 &p : points) {
            if (p.x > x0 && p.x < x1) {
                low = std::min(low, p.y);
                high = std::max(high, p.y);
            }
        }
    }

    // A cell of an arch holds a piece of it: something is left over the line in it — and, of a
    // blind arch, which is its band alone, the band reaches into it.
    bool archHolds(const Figure &figure, Shape shape, int index, int level) {
        float low = 0.f, high = 0.f;
        curveRange(figure, static_cast<float>(index), static_cast<float>(index + 1), low, high);
        if (low >= static_cast<float>(level + 1) - EDGE) { return false; }
        if (shape != Shape::ArchBlind) { return true; }
        const float middle = std::clamp(static_cast<float>(figure.count) * 0.5f, static_cast<float>(index), static_cast<float>(index + 1));
        return figureBand(figure, middle) > static_cast<float>(level) + EDGE;
    }

    // ---- what is round

    bool rimOnly(Shape shape) {
        return shape == Shape::RoundWall || shape == Shape::RoundStair || shape == Shape::RoundCornice || shape == Shape::RoundBelt;
    }

    Wheel wheelOf(vec2 middle, float radius, bool faceted) {
        Wheel wheel;
        wheel.middle = middle;
        wheel.faceted = faceted;
        if (faceted) {
            wheel.sides = 8;
            wheel.perTile = 1;
            return wheel;
        }
        // A whole number of tiles goes around, and a whole number of pieces across each.
        const int tiles = std::max(1, static_cast<int>(std::lround(2.f * PI * radius)));
        wheel.perTile = radius < 3.f ? 3 : 2;
        while (tiles * wheel.perTile < 12) { wheel.perTile++; }
        wheel.sides = tiles * wheel.perTile;
        return wheel;
    }

    // The circle of a group in plan: its upright from the cell that asked, its radius, and the
    // side its straight side is at when it is half a circle.
    struct Plan {
        vec2 middle{0.f};
        float radius = 0.f;
        int open = -1;
    };

    int bits(uint8_t value) {
        int count = 0;
        for (; value != 0; value &= static_cast<uint8_t>(value - 1)) { count++; }
        return count;
    }

    // `facing` — where the cell that asks looks: a half so small that its cells do not tell its
    // sides apart is open to that side.
    Plan planOf(const Found &group, bool mend, Facing facing) {
        int x0 = group.lo.x, x1 = group.hi.x, z0 = group.lo.z, z1 = group.hi.z;
        if (mend) {
            // A ring that lost the cells of one side — a gate as wide as its flat — is a cell
            // short there: the middle of that side is empty, the one across is not.
            const int wide = x1 - x0 + 1, deep = z1 - z0 + 1;
            if (wide == deep - 1 && bits(group.middles & 3) == 1) { (group.middles & 1) != 0 ? x1++ : x0--; }
            if (deep == wide - 1 && bits(group.middles & 12) == 1) { (group.middles & 4) != 0 ? z1++ : z0--; }
        }
        const int wide = x1 - x0 + 1, deep = z1 - z0 + 1, longer = std::max(wide, deep), shorter = std::min(wide, deep);
        Plan plan;
        plan.radius = static_cast<float>(longer) * 0.5f;
        plan.middle = vec2(static_cast<float>(x0) + static_cast<float>(wide) * 0.5f, static_cast<float>(z0) + static_cast<float>(deep) * 0.5f);
        // Half a circle is half as deep as it is wide, and no cell less.
        if (wide == deep || shorter != (longer + 1) / 2) { return plan; }
        // Half a circle. Its straight side is where its two ends are: the corners of the box.
        // Where the corners do not tell, the round side is the one whose middle alone is held;
        // then, the side the cell looks to.
        const bool alongX = wide > deep;
        const int lowCorners = bits(group.corners & (alongX ? 3 : 5)), highCorners = bits(group.corners & (alongX ? 12 : 10));
        const bool lowMiddle = (group.middles & (alongX ? 4 : 1)) != 0, highMiddle = (group.middles & (alongX ? 8 : 2)) != 0;
        int side = 0; // −1 — the straight side is the low one, +1 — the high one
        if (lowCorners != highCorners) {
            side = lowCorners > highCorners ? -1 : 1;
        } else if (lowMiddle != highMiddle) {
            side = lowMiddle ? 1 : -1;
        } else if (alongX && (facing == Facing::North || facing == Facing::South)) {
            side = facing == Facing::North ? -1 : 1;
        } else if (!alongX && (facing == Facing::East || facing == Facing::West)) {
            side = facing == Facing::West ? -1 : 1;
        }
        if (side == 0) { return plan; }
        if (alongX) {
            plan.middle.y = static_cast<float>(side < 0 ? z0 : z1 + 1);
            plan.open = static_cast<int>(side < 0 ? Facing::North : Facing::South);
        } else {
            plan.middle.x = static_cast<float>(side < 0 ? x0 : x1 + 1);
            plan.open = static_cast<int>(side < 0 ? Facing::West : Facing::East);
        }
        return plan;
    }

    // The same for a box that is to be filled: a half is open to where the player stands.
    Plan planOfBox(ivec3 size, Facing look) {
        Found box;
        box.hi = size - ivec3(1);
        return planOf(box, false, look);
    }

    // An onion: from its neck out to its widest at a third of its height, then in and up to a
    // point, bent the other way on the way.
    float onion(float t) {
        constexpr float WIDEST = 0.3f, NECK = 0.375f, FULL = 0.85f;
        if (t <= WIDEST) {
            const float k = (WIDEST - t) / NECK;
            return std::sqrt(std::max(0.f, 1.f - k * k));
        }
        const float s = std::min(1.f, (t - WIDEST) / (1.f - WIDEST));
        return std::pow(std::max(0.f, (1.f + std::cos(PI * s)) * 0.5f), FULL);
    }

    bool hollowDome(Shape shape, float radius, float height) {
        if (shape == Shape::Dome) { return radius >= 2.f && height >= 2.f; }
        if (shape == Shape::Spire || shape == Shape::Tent) { return radius >= 2.5f && height >= 2.f; }
        return false;
    }

    // A cell (from the upright: its square in plan, its floor) holds a piece of the figure.
    bool domeHolds(Shape shape, const Wheel &wheel, float radius, float height, float floor) {
        float nearest = 0.f, farthest = 0.f;
        wheelReach(wheel, nearest, farthest);
        constexpr int STEPS = 8;
        for (int i = 0; i <= STEPS; i++) {
            const float y = floor + static_cast<float>(i) / STEPS;
            if (y < 0.f || y > height) { continue; }
            if (nearest < domeOuter(shape, radius, height, y) - EDGE && farthest > domeInner(shape, radius, height, y) + EDGE) { return true; }
        }
        return false;
    }

    bool roundHolds(const Wheel &wheel, float outer, float inner) {
        float nearest = 0.f, farthest = 0.f;
        wheelReach(wheel, nearest, farthest);
        return nearest < outer - EDGE && farthest > inner + EDGE;
    }

    Cell standing(const Cell &content, Shape shape, Facing facing, bool engaged = false) {
        Cell cell = content;
        cell.set(shape, facing);
        cell.engage(engaged);
        return cell;
    }

    void put(std::vector<CellEdit> &out, ivec3 at, const Cell &cell) {
        CellEdit edit;
        edit.x = static_cast<int16_t>(at.x);
        edit.y = static_cast<int16_t>(at.y);
        edit.z = static_cast<int16_t>(at.z);
        edit.cell = cell;
        out.push_back(edit);
    }

} // namespace

int figureTurns(const Cell &cell) {
    const int facing = static_cast<int>(cell.facing());
    if (cell.shape() == Shape::ArchHalf) { return (facing + 1) & 3; }
    if (cell.engaged()) { return facing; }
    return facing & 1;
}

glm::ivec3 figureAlong(const Cell &cell) {
    static const ivec3 along[4] = {ivec3(1, 0, 0), ivec3(0, 0, 1), ivec3(-1, 0, 0), ivec3(0, 0, -1)};
    return along[figureTurns(cell)];
}

bool figureHangs(const Cell &cell) {
    return cell.shape() == Shape::ArchInverted || (cell.shape() == Shape::ArchHalf && cell.flipped());
}

bool sameFigure(const Cell &a, const Cell &b) {
    if (a.isAir() || b.isAir() || a.shapeId != b.shapeId) { return false; }
    const ShapeInfo &info = Blocks::shape(a.shape());
    switch (info.figure) {
        case FigureKind::Arch:
        case FigureKind::Gable: return figureTurns(a) == figureTurns(b) && a.engaged() == b.engaged() && (!info.flips || a.flipped() == b.flipped());
        case FigureKind::Ring: return !info.flips || a.flipped() == b.flipped();
        case FigureKind::Vault:
        case FigureKind::Dome: return true;
        case FigureKind::None: break;
    }
    return false;
}

Figure archOf(const Around &around, const Cell &self) {
    Figure figure;
    figure.over = true;
    figure.curve = curveOf(self.shape());
    const Found group = groupOf(around, self);
    const ivec3 along = figureAlong(self), axis = glm::abs(along);
    const bool forward = along.x + along.z > 0;
    const int first = dotOf(group.lo, axis), last = dotOf(group.hi, axis);
    figure.count = last - first + 1;
    figure.index = forward ? -first : last;
    // Heights toward the crown, from this cell.
    const int top = figureHangs(self) ? -group.lo.y : group.hi.y;
    // A half arch springs from its first cell only; its last one leans on what it meets.
    const int foot = figure.curve == Curve::Quarter ? (forward ? group.footFirst : group.footLast) : std::max(group.footFirst, group.footLast);
    figure.rows = std::clamp(std::min(top - foot + 1, archRows(self.shape(), figure.curve, figure.count)), 1, FIGURE_ROWS);
    figure.rise = std::min(naturalRise(figure.curve, figure.count), static_cast<float>(figure.rows) - crownOf(self.shape(), figure.count));
    figure.level = figure.rows - 1 - top;
    if (!group.whole || figure.level < 0) { return figure; }
    figure.part = archHolds(figure, self.shape(), figure.index, figure.level);
    return figure;
}

Figure gableOf(const Around &around, const Cell &self) {
    Figure figure;
    figure.over = false;
    figure.curve = curveOf(self.shape());
    const Found group = groupOf(around, self);
    const ivec3 along = figureAlong(self), axis = glm::abs(along);
    const bool forward = along.x + along.z > 0;
    const int first = dotOf(group.lo, axis), last = dotOf(group.hi, axis);
    figure.count = last - first + 1;
    figure.index = forward ? -first : last;
    const float built = static_cast<float>(std::min(group.hi.y - group.lo.y + 1, FIGURE_ROWS));
    figure.rise = figure.curve == Curve::Triangle ? built : std::min(built, naturalRise(figure.curve, figure.count));
    figure.rows = std::max(1, static_cast<int>(std::ceil(figure.rise - 1e-3f)));
    figure.level = -group.lo.y;
    if (!group.whole) { return figure; }
    float low = 0.f, high = 0.f;
    curveRange(figure, static_cast<float>(figure.index), static_cast<float>(figure.index + 1), low, high);
    figure.part = high > static_cast<float>(figure.level) + EDGE;
    return figure;
}

void figureLine(const Figure &figure, std::vector<glm::vec2> &line, float drop) {
    line.clear();
    static thread_local std::vector<vec2> points;
    curvePoints(figure, points);
    const float x0 = static_cast<float>(figure.index), y0 = static_cast<float>(figure.level) + drop;
    // The places of the cell the line is asked at: its two sides, the points of the line between
    // them, and where the line leaves the cell through its floor and its ceiling — the piece
    // ends exactly there.
    std::vector<float> xs = {0.f, 1.f};
    for (size_t i = 0; i < points.size(); i++) {
        const float x = points[i].x - x0;
        if (x > 0.01f && x < 0.99f) { xs.push_back(x); }
        if (i + 1 == points.size()) { break; }
        for (float level : {y0, y0 + 1.f}) {
            const float a = points[i].y - level, b = points[i + 1].y - level;
            if ((a < 0.f) == (b < 0.f) || std::abs(a - b) < 1e-6f) { continue; }
            const float cross = points[i].x + (points[i + 1].x - points[i].x) * (a / (a - b)) - x0;
            if (cross > 0.01f && cross < 0.99f) { xs.push_back(cross); }
        }
    }
    std::sort(xs.begin(), xs.end());
    for (float x : xs) {
        if (!line.empty() && x - line.back().x < 0.01f) { continue; }
        line.push_back(vec2(x, std::clamp(heightIn(points, x0 + x) - y0, 0.f, 1.f)));
    }
}

float figureHeight(const Figure &figure, float x) {
    static thread_local std::vector<vec2> points;
    curvePoints(figure, points);
    return heightIn(points, x);
}

float figureBandWidth(const Figure &figure) {
    return bandOf(figure.count);
}

float figureBand(const Figure &figure, float x) {
    // The same line a band's width farther out every way.
    const float band = bandOf(figure.count), half = static_cast<float>(figure.count) * 0.5f, t = (x - half) / (half + band);
    return (figure.rise + band) * std::sqrt(std::max(0.f, 1.f - t * t));
}

float figureCorner(const Figure &figure) {
    if (figure.curve != Curve::Pointed && figure.curve != Curve::Keel && figure.curve != Curve::Triangle) { return -1.f; }
    const float x = static_cast<float>(figure.count) * 0.5f - static_cast<float>(figure.index);
    return x > 0.f && x < 1.f ? x : -1.f;
}

Vault vaultOf(const Around &around, const Cell &self) {
    Vault vault;
    const Found group = groupOf(around, self);
    const Curve curve = self.shape() == Shape::VaultRib ? Curve::Pointed : Curve::Round;
    const ivec3 size = group.hi - group.lo + ivec3(1);
    // The two tunnels rise alike: as high as the wider one does by itself.
    const int rows = std::clamp(std::min(size.y, std::max(naturalRows(curve, size.x), naturalRows(curve, size.z))), 1, FIGURE_ROWS);
    const float rise = std::min(std::max(naturalRise(curve, size.x), naturalRise(curve, size.z)), static_cast<float>(rows) - CROWN);
    const int level = rows - 1 - group.hi.y;
    const auto tunnel = [&](int count, int index) {
        Figure figure;
        figure.count = count;
        figure.index = index;
        figure.rows = rows;
        figure.level = level;
        figure.curve = curve;
        figure.rise = rise;
        return figure;
    };
    vault.x = tunnel(size.x, -group.lo.x);
    vault.z = tunnel(size.z, -group.lo.z);
    if (!group.whole || level < 0) { return vault; }
    float lowX = 0.f, lowZ = 0.f, high = 0.f;
    curveRange(vault.x, static_cast<float>(vault.x.index), static_cast<float>(vault.x.index + 1), lowX, high);
    curveRange(vault.z, static_cast<float>(vault.z.index), static_cast<float>(vault.z.index + 1), lowZ, high);
    vault.part = std::max(lowX, lowZ) < static_cast<float>(level + 1) - EDGE;
    vault.x.part = vault.z.part = vault.part;
    return vault;
}

float wheelDistance(const Wheel &wheel, glm::vec2 point) {
    const vec2 d = point - wheel.middle;
    if (!wheel.faceted) { return glm::length(d); }
    // Eight flat sides, four of them across the directions of the world.
    constexpr float R = 0.70710678f;
    const float ax = std::abs(d.x), az = std::abs(d.y);
    return std::max(std::max(ax, az), (ax + az) * R);
}

void wheelReach(const Wheel &wheel, float &nearest, float &farthest) {
    // The farthest is at a corner; the nearest at the point of the cell next to the upright.
    farthest = 0.f;
    for (float x : {0.f, 1.f}) {
        for (float z : {0.f, 1.f}) { farthest = std::max(farthest, wheelDistance(wheel, vec2(x, z))); }
    }
    nearest = wheelDistance(wheel, glm::clamp(wheel.middle, vec2(0.f), vec2(1.f)));
}

RoundFigure roundOf(const Around &around, const Cell &self) {
    RoundFigure figure;
    const Found group = groupOf(around, self);
    const Plan plan = planOf(group, true, self.facing());
    figure.wheel = wheelOf(plan.middle, plan.radius, false);
    // The circles that name its cells; its skin lies a little inside them (FIGURE_SKIN).
    const float outer = plan.radius, inner = rimOnly(self.shape()) ? std::max(0.f, plan.radius - 1.f) : 0.f;
    const bool molding = self.shape() == Shape::RoundCornice || self.shape() == Shape::RoundBelt;
    figure.outer = outer - EDGE;
    figure.inner = inner <= 0.f ? 0.f : molding ? inner - EDGE : inner + EDGE;
    figure.open = plan.open;
    if (self.shape() == Shape::RoundStair) {
        // The steps rise toward the ring that lies higher: the one over this ring, where it is
        // the narrower or the wider one; else away from the ring under it.
        int outward = 0, inward = 0;
        for (int side = 0; side < 4; side++) {
            if (side == plan.open) { continue; }
            const vec2 toward = vec2(facingVector(static_cast<Facing>(side)).x, facingVector(static_cast<Facing>(side)).z);
            const auto ringAt = [&](float distance, int dy) {
                if (distance < 0.f) { return false; }
                const vec2 at = plan.middle + toward * distance;
                return sameFigure(self, around(ivec3(static_cast<int>(std::floor(at.x)), dy, static_cast<int>(std::floor(at.y)))));
            };
            outward += (ringAt(outer + 0.5f, 1) ? 1 : 0) + (ringAt(outer - 1.5f, -1) ? 1 : 0);
            inward += (ringAt(outer - 1.5f, 1) ? 1 : 0) + (ringAt(outer + 0.5f, -1) ? 1 : 0);
        }
        figure.outward = outward > inward;
    }
    if (!group.whole) { return figure; }
    // Where it is open, and so cut round: on a side, the cells next to it that are not of its own
    // figure. Something solid among them and nothing open — it stands against that.
    const vec2 fromMiddle = vec2(0.5f) - plan.middle;
    const int sx = fromMiddle.x > 0.5f ? 1 : fromMiddle.x < -0.5f ? -1 : 0, sz = fromMiddle.y > 0.5f ? 1 : fromMiddle.y < -0.5f ? -1 : 0;
    const auto against = [&](int sign) {
        int solid = 0, open = 0;
        const ivec3 beside[3] = {ivec3(sx, 0, 0), ivec3(0, 0, sz), ivec3(sx, 0, sz)};
        for (int k = 0; k < 3; k++) {
            if (beside[k] == ivec3(0) || (k == 2 && (sx == 0 || sz == 0))) { continue; }
            const Cell next = around(beside[k] * sign);
            if (sameFigure(self, next)) { continue; }
            // A block, or a round body as high as the cell: not a slab, not a molding around it.
            const Shape beside = next.shape();
            const bool filled = !next.isAir() && (Blocks::isBulk(next.kind, beside) || beside == Shape::RoundBlock || beside == Shape::RoundWall || beside == Shape::RoundStair);
            (filled ? solid : open)++;
        }
        return solid > 0 && open == 0;
    };
    figure.cutOuter = !against(1);
    figure.cutInner = !against(-1);
    figure.part = roundHolds(figure.wheel, outer, inner);
    return figure;
}

bool roundExtent(const Cell &cell, const RoundFigure &figure, float distance, float &low, float &high) {
    low = 0.f;
    high = 1.f;
    const bool inOuter = !figure.cutOuter || distance <= figure.outer, inInner = !figure.cutInner || distance >= figure.inner;
    switch (cell.shape()) {
        case Shape::RoundBlock: return inOuter;
        case Shape::RoundWall: return inOuter && inInner;
        case Shape::RoundSlab:
            (cell.flipped() ? low : high) = 0.5f;
            return inOuter;
        case Shape::RoundStair:
            // Two steps: the low one at the side the stairs are entered from.
            if (!inOuter || !inInner) { return false; }
            if (figure.outward ? distance < figure.inner + 0.5f : distance > figure.outer - 0.5f) { high = 0.5f; }
            return true;
        case Shape::RoundCornice:
        case Shape::RoundBelt: {
            // How far out of the wall behind it the molding stands at this distance, and how high
            // it is there (as it stands at the foot of a wall; upside down, it hangs from above).
            const float out = distance - figure.inner;
            if (out < 0.f || distance > figure.outer) { return false; }
            float top = 0.f;
            if (cell.shape() == Shape::RoundBelt) {
                top = out <= BELT_DEPTH ? BELT_HEIGHT : 0.f;
            } else {
                for (const CorniceBand &band : CORNICE_BANDS) {
                    if (band.depth >= out) { top = std::max(top, band.y1); }
                }
            }
            if (top <= 0.f) { return false; }
            low = cell.flipped() ? 1.f - top : 0.f;
            high = cell.flipped() ? 1.f : top;
            return true;
        }
        default: return false;
    }
}

float domeOuter(Shape shape, float radius, float height, float y) {
    const float t = std::clamp(y / std::max(height, 1e-3f), 0.f, 1.f);
    switch (shape) {
        case Shape::Dome: return radius * std::sqrt(std::max(0.f, 1.f - t * t));
        case Shape::DomeOnion: return radius * onion(t);
        default: return radius * (1.f - t);
    }
}

float domeInner(Shape shape, float radius, float height, float y) {
    if (!hollowDome(shape, radius, height)) { return 0.f; }
    if (shape == Shape::Dome) {
        // The same dome a cell smaller every way.
        const float t = y / (height - 1.f);
        return t >= 1.f ? 0.f : (radius - 1.f) * std::sqrt(std::max(0.f, 1.f - t * t));
    }
    // The same slope a cell farther in.
    return std::max(0.f, radius - 1.f - y * radius / height);
}

DomeFigure domeOf(const Around &around, const Cell &self) {
    DomeFigure figure;
    const Found group = groupOf(around, self);
    const Plan plan = planOf(group, false, self.facing());
    figure.wheel = wheelOf(plan.middle, plan.radius, self.shape() == Shape::Tent);
    figure.radius = plan.radius;
    figure.height = static_cast<float>(group.hi.y - group.lo.y + 1);
    figure.floor = static_cast<float>(-group.lo.y);
    figure.open = plan.open;
    figure.part = group.whole && domeHolds(self.shape(), figure.wheel, figure.radius, figure.height, figure.floor);
    return figure;
}

void figureCells(const Cell &content, glm::ivec3 lo, glm::ivec3 hi, Facing look, std::vector<CellEdit> &out) {
    const Shape shape = content.shape();
    const FigureKind kind = Blocks::shape(shape).figure;
    const ivec3 size = hi - lo + ivec3(1);
    const bool lookAlongZ = look == Facing::North || look == Facing::South;
    switch (kind) {
        case FigureKind::Arch:
        case FigureKind::Gable: {
            // The row lies along the longer side of the box; of a square one, across the look.
            const bool alongX = size.x != size.z ? size.x > size.z : lookAlongZ;
            const Curve curve = curveOf(shape);
            Facing facing = alongX ? Facing::North : Facing::East;
            bool engaged = false;
            if (curve == Curve::Quarter) {
                // It rises away from the player, when the player looks along it.
                facing = alongX ? (look == Facing::East ? Facing::East : Facing::West) : (look == Facing::South ? Facing::South : Facing::North);
            } else if (shape == Shape::ArchBlind) {
                // Its back is away from the player.
                facing = alongX ? (look == Facing::South ? Facing::South : Facing::North) : (look == Facing::West ? Facing::West : Facing::East);
                engaged = true;
            }
            const Cell piece = standing(content, shape, facing, engaged);
            const ivec3 along = figureAlong(piece), axis = glm::abs(along), across = alongX ? ivec3(0, 0, 1) : ivec3(1, 0, 0);
            const int count = dotOf(size, axis), depth = dotOf(size, across);
            const bool forward = along.x + along.z > 0, hangs = figureHangs(piece);
            Figure figure;
            figure.count = count;
            figure.curve = curve;
            figure.over = kind == FigureKind::Arch;
            if (figure.over) {
                figure.rows = std::clamp(std::min(size.y, archRows(shape, curve, count)), 1, FIGURE_ROWS);
                figure.rise = std::min(naturalRise(curve, count), static_cast<float>(figure.rows) - crownOf(shape, count));
            } else {
                const float built = static_cast<float>(std::min(size.y, FIGURE_ROWS));
                figure.rise = curve == Curve::Triangle ? built : std::min(built, naturalRise(curve, count));
                figure.rows = std::max(1, static_cast<int>(std::ceil(figure.rise - 1e-3f)));
            }
            for (int d = 0; d < depth; d++) {
                for (int i = 0; i < count; i++) {
                    const int index = forward ? i : count - 1 - i; // the column i of the box, as the row counts it
                    float low = 0.f, high = 0.f;
                    curveRange(figure, static_cast<float>(index), static_cast<float>(index + 1), low, high);
                    for (int row = 0; row < size.y; row++) {
                        // Rows from the foot of the box; an arch has its crown at the top of
                        // the box — at its bottom, when it hangs.
                        const int level = figure.over ? row - (size.y - figure.rows) : row;
                        const ivec3 at = lo + axis * i + across * d + ivec3(0, hangs ? size.y - 1 - row : row, 0);
                        if (level < 0) {
                            // Under the foot of the arch: a leg of plain blocks under each end it springs from.
                            const bool end = curve == Curve::Quarter ? index == 0 : index == 0 || index == count - 1;
                            if (end && !hangs) { put(out, at, standing(content, Shape::Cube, Facing::North)); }
                            continue;
                        }
                        if (level >= figure.rows) { continue; }
                        const bool holds = figure.over ? archHolds(figure, shape, index, level) : high > static_cast<float>(level) + EDGE;
                        if (holds) { put(out, at, piece); }
                    }
                }
            }
            break;
        }
        case FigureKind::Vault: {
            const Curve curve = shape == Shape::VaultRib ? Curve::Pointed : Curve::Round;
            const int rows = std::clamp(std::min(size.y, std::max(naturalRows(curve, size.x), naturalRows(curve, size.z))), 1, FIGURE_ROWS);
            Figure x, z;
            x.curve = z.curve = curve;
            x.rows = z.rows = rows;
            x.rise = z.rise = std::min(std::max(naturalRise(curve, size.x), naturalRise(curve, size.z)), static_cast<float>(rows) - CROWN);
            x.count = size.x;
            z.count = size.z;
            const Cell piece = standing(content, shape, Facing::North);
            for (int ix = 0; ix < size.x; ix++) {
                for (int iz = 0; iz < size.z; iz++) {
                    float lowX = 0.f, lowZ = 0.f, high = 0.f;
                    curveRange(x, static_cast<float>(ix), static_cast<float>(ix + 1), lowX, high);
                    curveRange(z, static_cast<float>(iz), static_cast<float>(iz + 1), lowZ, high);
                    const bool corner = (ix == 0 || ix == size.x - 1) && (iz == 0 || iz == size.z - 1);
                    for (int row = 0; row < size.y; row++) {
                        const int level = row - (size.y - rows);
                        const ivec3 at = lo + ivec3(ix, row, iz);
                        if (level < 0) {
                            if (corner) { put(out, at, standing(content, Shape::Cube, Facing::North)); }
                        } else if (std::max(lowX, lowZ) < static_cast<float>(level + 1) - EDGE) {
                            put(out, at, piece);
                        }
                    }
                }
            }
            break;
        }
        case FigureKind::Ring:
        case FigureKind::Dome: {
            const Plan plan = planOfBox(size, look);
            const Cell piece = standing(content, shape, plan.open >= 0 ? static_cast<Facing>(plan.open) : Facing::North);
            const float inner = rimOnly(shape) ? std::max(0.f, plan.radius - 1.f) : 0.f;
            for (int ix = 0; ix < size.x; ix++) {
                for (int iz = 0; iz < size.z; iz++) {
                    // The upright as the cell (ix, iz) of the box sees it.
                    const Wheel wheel = wheelOf(plan.middle - vec2(static_cast<float>(ix), static_cast<float>(iz)), plan.radius, shape == Shape::Tent);
                    for (int row = 0; row < size.y; row++) {
                        const bool holds = kind == FigureKind::Ring ? roundHolds(wheel, plan.radius, inner)
                                                                    : domeHolds(shape, wheel, plan.radius, static_cast<float>(size.y), static_cast<float>(row));
                        if (holds) { put(out, lo + ivec3(ix, row, iz), piece); }
                    }
                }
            }
            break;
        }
        case FigureKind::None: break;
    }
}

bool figureBoxAt(const VoxelWorld &world, int x, int y, int z, glm::ivec3 &lo, glm::ivec3 &hi) {
    const Cell cell = world.get(x, y, z);
    if (cell.isAir() || Blocks::shape(cell.shape()).figure == FigureKind::None) { return false; }
    const ivec3 at(x, y, z);
    const Found group = groupOf(Around(world, at), cell);
    lo = at + group.lo;
    hi = at + group.hi;
    return true;
}

void pictureOf(const Cell &cell, std::vector<CellEdit> &scene) {
    scene.clear();
    const auto pile = [&](int count) {
        for (int i = 0; i < count; i++) { put(scene, ivec3(0, i, 0), cell); }
    };
    ivec3 box(1);
    switch (cell.shape()) {
        case Shape::Arch:
        case Shape::ArchInverted:
        case Shape::ArchMolded:
        case Shape::ArchBlind:
        case Shape::Gable:
        case Shape::Pediment:
        case Shape::GableRound:
        case Shape::PedimentRound: box = ivec3(2, 1, 1); break;
        case Shape::ArchPointed:
        case Shape::ArchKeel:
        case Shape::ArchHalf:
        case Shape::GableKeel: box = ivec3(2, 2, 1); break;
        case Shape::VaultCross:
        case Shape::VaultRib: box = ivec3(3, 2, 3); break;
        case Shape::RoundBlock:
        case Shape::RoundSlab: box = ivec3(3, 1, 3); break;
        case Shape::RoundWall:
        case Shape::RoundStair:
        case Shape::RoundCornice:
        case Shape::RoundBelt: box = ivec3(4, 1, 4); break;
        case Shape::Dome: box = ivec3(4, 2, 4); break;
        case Shape::DomeOnion:
        case Shape::Spire:
        case Shape::Tent: box = ivec3(3, 4, 3); break;
        case Shape::Obelisk: pile(3); return;
        case Shape::Pinnacle: pile(2); return;
        default: pile(1); return;
    }
    // A half arch rises to the right of the picture.
    figureCells(cell, ivec3(0), box - ivec3(1), cell.shape() == Shape::ArchHalf ? Facing::West : Facing::North, scene);
}

} // namespace nl
