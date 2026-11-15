#include "World/FigureFaces.hpp"

#include "World/FaceKit.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace nl {

namespace {

    using glm::ivec3;
    using glm::vec2;
    using glm::vec3;
    using namespace kit;

    // A cell that is open in the plane of a wall: air, a window, a door — nothing that fills it.
    bool opening(const Cell &cell) {
        return cell.isAir() || !Blocks::isBulk(cell.kind, cell.shape());
    }

    // A frame: a whole block whose free sides step back toward what is open beside them, in the
    // plane of the side — a bead at the very edge of the opening, then a deep band and a shallow
    // one. Around an opening its cells make one frame: the bands run on from cell to cell and
    // turn its corners in the cells that touch the opening by a corner only.
    void frameFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float BEAD = 0.05f, NEAR = 0.19f, FAR = 0.36f, DEEP = 0.12f, SHALLOW = 0.06f;
        const uint8_t joins = dressedJoinsOf(cell, around);
        box(b, vec3(0), vec3(1), ((joins & WallJoin::ABOVE) != 0 ? 0 : PY) | ((joins & WallJoin::BELOW) != 0 ? 0 : NY), faces);
        const float cuts[8] = {0.f, BEAD, NEAR, FAR, 1.f - FAR, 1.f - NEAR, 1.f - BEAD, 1.f};
        constexpr int FIELDS = 7;
        for (int side = 0; side < 4; side++) {
            if ((joins & (1 << side)) != 0) { continue; }
            const ivec3 right = reliefStep(side, false), up = reliefStep(side, true);
            bool open[3][3];
            for (int dv = -1; dv <= 1; dv++) {
                for (int du = -1; du <= 1; du++) { open[dv + 1][du + 1] = (du != 0 || dv != 0) && opening(around(right * du + up * dv)); }
            }
            float depth[FIELDS * FIELDS];
            for (int j = 0; j < FIELDS; j++) {
                for (int i = 0; i < FIELDS; i++) {
                    const float u = (cuts[i] + cuts[i + 1]) * 0.5f, v = (cuts[j] + cuts[j + 1]) * 0.5f;
                    // How far the field is from what is open: from a side, or — where only the
                    // cell across a corner is open — from that corner, by the farther of the two ways.
                    float nearest = 1.f;
                    if (open[1][0]) { nearest = std::min(nearest, u); }
                    if (open[1][2]) { nearest = std::min(nearest, 1.f - u); }
                    if (open[0][1]) { nearest = std::min(nearest, v); }
                    if (open[2][1]) { nearest = std::min(nearest, 1.f - v); }
                    for (int dv : {-1, 1}) {
                        for (int du : {-1, 1}) {
                            if (open[dv + 1][du + 1] && !open[1][du + 1] && !open[dv + 1][1]) {
                                nearest = std::min(nearest, std::max(du < 0 ? u : 1.f - u, dv < 0 ? v : 1.f - v));
                            }
                        }
                    }
                    depth[j * FIELDS + i] = nearest < BEAD ? 0.f : nearest < NEAR ? DEEP : nearest < FAR ? SHALLOW : 0.f;
                }
            }
            relief(b, side, cuts, FIELDS + 1, cuts, FIELDS + 1, depth, faces);
        }
    }

    // A panelled block: on every free side a field sunk in two steps inside a flat border — the
    // panel of a pedestal, of a door, the coffer of a ceiling.
    void panelFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float STEP = 0.05f, FIELD = 0.10f;
        const float cuts[6] = {0.f, 0.12f, 0.20f, 0.80f, 0.88f, 1.f};
        float depth[25];
        for (int j = 0; j < 5; j++) {
            for (int i = 0; i < 5; i++) {
                const int ring = std::min({i, j, 4 - i, 4 - j});
                depth[j * 5 + i] = ring == 0 ? 0.f : ring == 1 ? STEP : FIELD;
            }
        }
        const uint8_t joins = dressedJoinsOf(cell, around);
        const uint8_t bit[6] = {WallJoin::NORTH, WallJoin::EAST, WallJoin::SOUTH, WallJoin::WEST, WallJoin::ABOVE, WallJoin::BELOW};
        for (int side = 0; side < 6; side++) {
            if ((joins & bit[side]) == 0) { relief(b, side, cuts, 6, cuts, 6, depth, faces); }
        }
    }

    // A medallion: on every free upright side a round field sunk into the block, a ring raised in
    // it and a boss in its middle.
    void medallionFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr int STEPS = 16;
        // From the rim in: how far from the middle of the side, how deep.
        static const vec2 RINGS[] = {vec2(0.42f, 0.f),   vec2(0.40f, 0.07f), vec2(0.33f, 0.07f), vec2(0.30f, 0.02f),
                                     vec2(0.27f, 0.07f), vec2(0.14f, 0.07f), vec2(0.06f, 0.015f), vec2(0.f, 0.015f)};
        const uint8_t joins = dressedJoinsOf(cell, around);
        box(b, vec3(0), vec3(1), ((joins & WallJoin::ABOVE) != 0 ? 0 : PY) | ((joins & WallJoin::BELOW) != 0 ? 0 : NY), faces);
        for (int side = 0; side < 4; side++) {
            if ((joins & (1 << side)) != 0) { continue; }
            const vec3 out = reliefPoint(side, 0.5f, 0.5f, -1.f) - reliefPoint(side, 0.5f, 0.5f, 0.f);
            const auto at = [&](vec2 toward, float distance, float depth) { return reliefPoint(side, 0.5f + toward.x * distance, 0.5f + toward.y * distance, depth); };
            for (int k = 0; k < STEPS; k++) {
                const float a0 = TAU * static_cast<float>(k) / STEPS, a1 = TAU * static_cast<float>(k + 1) / STEPS;
                const vec2 d0(std::cos(a0), std::sin(a0)), d1(std::cos(a1), std::sin(a1));
                // The flat of the side around the field, out to the sides of the cell.
                const float e0 = 0.5f / std::max(std::abs(d0.x), std::abs(d0.y)), e1 = 0.5f / std::max(std::abs(d1.x), std::abs(d1.y));
                flat(b, out, {at(d0, RINGS[0].x, 0.f), at(d1, RINGS[0].x, 0.f), at(d1, e1, 0.f), at(d0, e0, 0.f)}, faces);
                for (size_t r = 0; r + 1 < std::size(RINGS); r++) {
                    const vec3 corners[4] = {at(d0, RINGS[r].x, RINGS[r].y), at(d1, RINGS[r].x, RINGS[r].y), at(d1, RINGS[r + 1].x, RINGS[r + 1].y),
                                             at(d0, RINGS[r + 1].x, RINGS[r + 1].y)};
                    vec3 looks = glm::cross(corners[1] - corners[0], corners[2] - corners[0]);
                    if (glm::length(looks) < 1e-8f) { looks = glm::cross(corners[2] - corners[0], corners[3] - corners[0]); }
                    if (glm::length(looks) < 1e-8f) { continue; }
                    flat(b, glm::dot(looks, out) < 0.f ? -looks : looks, corners, 4, faces);
                }
            }
        }
    }

    // A niche: a block with a round hollow in its front. Piled, the hollow goes up through the
    // cells; it has a floor in the lowest and a shell — a quarter of a ball — in the highest.
    void nicheFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float WIDE = 0.36f, FLOOR = 0.10f, SPRING = 0.60f;
        constexpr int STEPS = 10, RISE = 4;
        const auto piled = [&](int up) {
            const Cell n = around(ivec3(0, up, 0));
            return !n.isAir() && n.shape() == Shape::Niche && n.facing() == cell.facing();
        };
        const bool foot = !piled(-1), head = !piled(1);
        const float low = foot ? FLOOR : 0.f, high = head ? SPRING : 1.f, c = 0.5f;
        const size_t from = faces.size();
        // The block around the hollow; between two cells of a pile nothing: the hollow goes through.
        box(b, vec3(0), vec3(1), ALL & ~NZ & ~(head ? 0 : PY) & ~(foot ? 0 : NY), faces);
        const vec3 front(0, 0, -1);
        flat(b, front, {vec3(0, 0, 0), vec3(c - WIDE, 0, 0), vec3(c - WIDE, 1, 0), vec3(0, 1, 0)}, faces);
        flat(b, front, {vec3(c + WIDE, 0, 0), vec3(1, 0, 0), vec3(1, 1, 0), vec3(c + WIDE, 1, 0)}, faces);
        if (foot) { flat(b, front, {vec3(c - WIDE, 0, 0), vec3(c + WIDE, 0, 0), vec3(c + WIDE, FLOOR, 0), vec3(c - WIDE, FLOOR, 0)}, faces); }
        const auto around2 = [&](int k) {
            const float a = TAU * 0.5f * static_cast<float>(k) / STEPS;
            return vec2(std::cos(a), std::sin(a));
        };
        for (int k = 0; k < STEPS; k++) {
            const vec2 d0 = around2(k), d1 = around2(k + 1);
            // The wall of the hollow, lit smoothly around.
            {
                const vec3 corners[4] = {vec3(c + WIDE * d0.x, low, WIDE * d0.y), vec3(c + WIDE * d1.x, low, WIDE * d1.y), vec3(c + WIDE * d1.x, high, WIDE * d1.y),
                                         vec3(c + WIDE * d0.x, high, WIDE * d0.y)};
                const vec3 n0(-d0.x, 0, -d0.y), n1(-d1.x, 0, -d1.y);
                const vec3 normals[4] = {n0, n1, n1, n0};
                if (flat(b, n0 + n1, corners, 4, faces)) { smoothLast(faces, corners, normals, 4); }
                if (foot) { flat(b, vec3(0, 1, 0), {vec3(c, FLOOR, 0), corners[0], corners[1]}, faces); }
            }
            if (!head) { continue; }
            // The shell over it, and the front of the block over the arch the shell ends in.
            for (int r = 0; r < RISE; r++) {
                const float f0 = TAU * 0.25f * static_cast<float>(r) / RISE, f1 = TAU * 0.25f * static_cast<float>(r + 1) / RISE;
                const auto point = [&](vec2 d, float f) { return vec3(c + WIDE * std::cos(f) * d.x, SPRING + WIDE * std::sin(f), WIDE * std::cos(f) * d.y); };
                const auto inward = [&](vec2 d, float f) { return -vec3(std::cos(f) * d.x, std::sin(f), std::cos(f) * d.y); };
                const vec3 corners[4] = {point(d0, f0), point(d1, f0), point(d1, f1), point(d0, f1)};
                const vec3 normals[4] = {inward(d0, f0), inward(d1, f0), inward(d1, f1), inward(d0, f1)};
                if (flat(b, normals[0] + normals[1] + normals[2] + normals[3], corners, 4, faces)) { smoothLast(faces, corners, normals, 4); }
            }
            flat(b, front, {vec3(c + WIDE * d0.x, SPRING + WIDE * d0.y, 0), vec3(c + WIDE * d1.x, SPRING + WIDE * d1.y, 0), vec3(c + WIDE * d1.x, 1, 0),
                            vec3(c + WIDE * d0.x, 1, 0)},
                 faces);
        }
        settle(faces, from, static_cast<int>(cell.facing()), false);
    }

    bool toothed(const Cell &cell) {
        return !cell.isAir() && (cell.shape() == Shape::Battlement || cell.shape() == Shape::Swallowtail);
    }

    // The top of a wall: a parapet half a cell high and a tooth on it, half a cell wide in the
    // middle of the cell — in a row, teeth and gaps of one width. The row runs to the neighbours
    // of its kind; a cell alone stands across the look of who put it. A swallowtail ends in two
    // points with a hollow between them.
    void battlementFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float PARAPET = 0.5f;
        const bool alongX = toothed(around(ivec3(1, 0, 0))) || toothed(around(ivec3(-1, 0, 0)));
        const bool alongZ = toothed(around(ivec3(0, 0, 1))) || toothed(around(ivec3(0, 0, -1)));
        const bool turned = alongX ? false : alongZ ? true : (static_cast<int>(cell.facing()) & 1) != 0;
        const size_t from = faces.size();
        box(b, vec3(0), vec3(1, PARAPET, 1), ALL, faces);
        if (cell.shape() == Shape::Battlement) {
            box(b, vec3(0.25f, PARAPET, 0), vec3(0.75f, 1, 1), ALL & ~NY, faces);
        } else {
            constexpr int STEPS = 8;
            std::vector<float> xs, lower, upper;
            for (int i = 0; i <= STEPS; i++) {
                const float x = 0.2f + 0.6f * static_cast<float>(i) / STEPS;
                xs.push_back(x);
                lower.push_back(PARAPET);
                upper.push_back(0.78f + 0.22f * std::pow(std::abs(x - 0.5f) / 0.3f, 1.5f));
            }
            slice(b, xs, lower, upper, 0.f, 1.f, SLICE_ALL & ~SLICE_LOWER, false, true, faces, 0.5f);
        }
        settle(faces, from, turned ? 1 : 0, false);
    }

    // A thin slab of stone with a hole of four leaves, toward the neighbours a lattice would join.
    void quatrefoilFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float HALF = 0.08f, LEAF = 0.2f, AWAY = 0.17f;
        constexpr int STEPS = 32;
        // How far the hole reaches from the middle of the slab in a direction: to the farthest of
        // its four round leaves.
        const auto reach = [&](vec2 toward) {
            float best = 0.f;
            for (int leaf = 0; leaf < 4; leaf++) {
                const float a = TAU * static_cast<float>(leaf) / 4.f;
                const vec2 middle = vec2(std::cos(a), std::sin(a)) * AWAY;
                const float along = glm::dot(toward, middle);
                best = std::max(best, along + std::sqrt(std::max(0.f, LEAF * LEAF - glm::dot(middle, middle) + along * along)));
            }
            return best;
        };
        const auto slab = [&](int turns, bool endLow, bool endHigh) {
            const size_t from = faces.size();
            const float z0 = 0.5f - HALF, z1 = 0.5f + HALF;
            for (int k = 0; k < STEPS; k++) {
                const float a0 = TAU * static_cast<float>(k) / STEPS, a1 = TAU * static_cast<float>(k + 1) / STEPS;
                const vec2 d0(std::cos(a0), std::sin(a0)), d1(std::cos(a1), std::sin(a1));
                const vec2 in0 = vec2(0.5f) + d0 * reach(d0), in1 = vec2(0.5f) + d1 * reach(d1);
                const vec2 out0 = vec2(0.5f) + d0 * (0.5f / std::max(std::abs(d0.x), std::abs(d0.y))), out1 = vec2(0.5f) + d1 * (0.5f / std::max(std::abs(d1.x), std::abs(d1.y)));
                flat(b, vec3(0, 0, -1), {vec3(in0, z0), vec3(in1, z0), vec3(out1, z0), vec3(out0, z0)}, faces);
                flat(b, vec3(0, 0, 1), {vec3(in0, z1), vec3(in1, z1), vec3(out1, z1), vec3(out0, z1)}, faces);
                // The edge of the hole looks to its middle.
                vec2 looks(in1.y - in0.y, -(in1.x - in0.x));
                if (glm::dot(looks, vec2(0.5f) - in0) < 0.f) { looks = -looks; }
                flat(b, vec3(looks, 0), {vec3(in0, z0), vec3(in1, z0), vec3(in1, z1), vec3(in0, z1)}, faces);
            }
            flat(b, vec3(0, 1, 0), {vec3(0, 1, z0), vec3(1, 1, z0), vec3(1, 1, z1), vec3(0, 1, z1)}, faces);
            flat(b, vec3(0, -1, 0), {vec3(0, 0, z0), vec3(1, 0, z0), vec3(1, 0, z1), vec3(0, 0, z1)}, faces);
            if (endLow) { flat(b, vec3(-1, 0, 0), {vec3(0, 0, z0), vec3(0, 0, z1), vec3(0, 1, z1), vec3(0, 1, z0)}, faces); }
            if (endHigh) { flat(b, vec3(1, 0, 0), {vec3(1, 0, z0), vec3(1, 0, z1), vec3(1, 1, z1), vec3(1, 1, z0)}, faces); }
            settle(faces, from, turns, false);
        };
        const uint8_t joins = around.alone() ? WallJoin::ROW : latticeJoinsOf(cell, around);
        const bool alongZ = (joins & (WallJoin::NORTH | WallJoin::SOUTH)) != 0, alongX = (joins & (WallJoin::EAST | WallJoin::WEST)) != 0 || !alongZ;
        if (alongX) { slab(0, (joins & WallJoin::WEST) == 0, (joins & WallJoin::EAST) == 0); }
        if (alongZ) { slab(1, (joins & WallJoin::NORTH) == 0, (joins & WallJoin::SOUTH) == 0); }
    }

    // A pinnacle: a thin square shaft through the cells of its pile, a foot under the lowest and,
    // in the highest, a spire of four sides with knobs on its edges.
    void pinnacleFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float SHAFT = 0.15f, FOOT = 0.22f, NECK = 0.3f, COLLAR = 0.05f, SPIRE = 0.17f, TIP = 0.95f;
        int under = 0, whole = 1;
        pileOf(cell, around, under, whole);
        const float c = 0.5f;
        float from = 0.f;
        if (under == 0) {
            box(b, vec3(c - FOOT, 0, c - FOOT), vec3(c + FOOT, 0.1f, c + FOOT), ALL, faces);
            from = 0.1f;
        }
        if (under + 1 < whole) {
            box(b, vec3(c - SHAFT, from, c - SHAFT), vec3(c + SHAFT, 1, c + SHAFT), AROUND, faces);
            return;
        }
        box(b, vec3(c - SHAFT, from, c - SHAFT), vec3(c + SHAFT, NECK, c + SHAFT), AROUND, faces);
        box(b, vec3(c - 0.2f, NECK, c - 0.2f), vec3(c + 0.2f, NECK + COLLAR, c + 0.2f), ALL, faces);
        const float y0 = NECK + COLLAR, rise = TIP - y0;
        const vec3 tip(c, TIP, c);
        flat(b, vec3(rise, SPIRE, 0), {vec3(c + SPIRE, y0, c - SPIRE), vec3(c + SPIRE, y0, c + SPIRE), tip}, faces);
        flat(b, vec3(-rise, SPIRE, 0), {vec3(c - SPIRE, y0, c - SPIRE), vec3(c - SPIRE, y0, c + SPIRE), tip}, faces);
        flat(b, vec3(0, SPIRE, rise), {vec3(c - SPIRE, y0, c + SPIRE), vec3(c + SPIRE, y0, c + SPIRE), tip}, faces);
        flat(b, vec3(0, SPIRE, -rise), {vec3(c - SPIRE, y0, c - SPIRE), vec3(c + SPIRE, y0, c - SPIRE), tip}, faces);
        for (float t : {0.25f, 0.55f}) {
            const float y = y0 + rise * t, out = SPIRE * (1.f - t), knob = 0.035f;
            for (float sx : {-1.f, 1.f}) {
                for (float sz : {-1.f, 1.f}) {
                    const vec3 at(c + sx * out, y, c + sz * out);
                    box(b, at - vec3(knob), at + vec3(knob), ALL, faces);
                }
            }
        }
        box(b, vec3(c - 0.04f, TIP - 0.05f, c - 0.04f), vec3(c + 0.04f, 1, c + 0.04f), ALL, faces);
    }

    // An acroterion: a fan of five leaves over two little scrolls, flat, across the look of who
    // put it — on the top and on the corners of a pediment.
    void acroterionFaces(const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float Z0 = 0.45f, Z1 = 0.55f, WIDE = 0.075f;
        const size_t from = faces.size();
        box(b, vec3(0.28f, 0, 0.40f), vec3(0.72f, 0.1f, 0.60f), ALL, faces);
        roll(b, 0.33f, 0.16f, 0.06f, 0.42f, 0.58f, 8, faces);
        roll(b, 0.67f, 0.16f, 0.06f, 0.42f, 0.58f, 8, faces);
        const vec2 root(0.5f, 0.12f);
        const float leans[5] = {-62.f, -32.f, 0.f, 32.f, 62.f}, longs[5] = {0.50f, 0.66f, 0.80f, 0.66f, 0.50f};
        for (int leaf = 0; leaf < 5; leaf++) {
            const float a = leans[leaf] * TAU / 360.f;
            const vec2 along(std::sin(a), std::cos(a)), across(std::cos(a), -std::sin(a));
            const vec2 belly = root + along * (longs[leaf] * 0.55f);
            const vec2 outline[4] = {root, belly - across * WIDE, root + along * longs[leaf], belly + across * WIDE};
            const vec2 middle = (outline[0] + outline[1] + outline[2] + outline[3]) * 0.25f;
            flat(b, vec3(0, 0, -1), {vec3(outline[0], Z0), vec3(outline[1], Z0), vec3(outline[2], Z0), vec3(outline[3], Z0)}, faces);
            flat(b, vec3(0, 0, 1), {vec3(outline[0], Z1), vec3(outline[1], Z1), vec3(outline[2], Z1), vec3(outline[3], Z1)}, faces);
            for (int k = 0; k < 4; k++) {
                const vec2 p = outline[k], q = outline[(k + 1) % 4];
                vec2 looks(q.y - p.y, -(q.x - p.x));
                if (glm::dot(looks, p - middle) < 0.f) { looks = -looks; }
                flat(b, vec3(looks, 0), {vec3(p, Z0), vec3(q, Z0), vec3(q, Z1), vec3(p, Z1)}, faces);
            }
        }
        settle(faces, from, static_cast<int>(cell.facing()), false);
    }

    // A finial: a ball and a spike over it.
    constexpr Ring FINIAL[] = {{0.f, 0.f},     {0.10f, 0.f},   {0.12f, 0.04f}, {0.06f, 0.10f}, {0.05f, 0.20f}, {0.16f, 0.27f},
                               {0.20f, 0.36f}, {0.16f, 0.45f}, {0.05f, 0.52f}, {0.035f, 0.6f}, {0.02f, 0.9f},  {0.f, 1.f}};

    // A cross on a little ball, across the look of who put it. On an onion it has three bars, the
    // lowest slanted.
    void crossFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float T = 0.035f;
        constexpr Ring FOOT[] = {{0.f, 0.f}, {0.07f, 0.f}, {0.11f, 0.05f}, {0.12f, 0.10f}, {0.09f, 0.16f}, {0.04f, 0.19f}, {0.f, 0.19f}};
        const float c = 0.5f;
        const size_t from = faces.size();
        lathe(b, c, c, FOOT, static_cast<int>(std::size(FOOT)), 10, faces);
        box(b, vec3(c - T, 0.17f, c - T), vec3(c + T, 1, c + T), ALL & ~NY, faces);
        const Cell under = around(ivec3(0, -1, 0));
        if (!under.isAir() && under.shape() == Shape::DomeOnion) {
            box(b, vec3(0.39f, 0.84f, c - T), vec3(0.61f, 0.90f, c + T), ALL, faces);
            box(b, vec3(0.25f, 0.66f, c - T), vec3(0.75f, 0.73f, c + T), ALL, faces);
            slice(b, std::vector<float>{0.36f, 0.64f}, std::vector<float>{0.44f, 0.36f}, std::vector<float>{0.50f, 0.42f}, c - T, c + T, SLICE_ALL, false, false, faces);
        } else {
            box(b, vec3(0.26f, 0.68f, c - T), vec3(0.74f, 0.75f, c + T), ALL, faces);
        }
        settle(faces, from, static_cast<int>(cell.facing()), false);
    }

} // namespace

bool facadeFaces(const Around &around, const Cell &cell, std::vector<Face> &faces) {
    const BlockInfo &b = Blocks::info(cell.kind);
    switch (cell.shape()) {
        case Shape::Frame: frameFaces(around, cell, b, faces); return true;
        case Shape::Panelled: panelFaces(around, cell, b, faces); return true;
        case Shape::Medallion: medallionFaces(around, cell, b, faces); return true;
        case Shape::Niche: nicheFaces(around, cell, b, faces); return true;
        case Shape::Battlement:
        case Shape::Swallowtail: battlementFaces(around, cell, b, faces); return true;
        case Shape::Quatrefoil: quatrefoilFaces(around, cell, b, faces); return true;
        case Shape::Pinnacle: pinnacleFaces(around, cell, b, faces); return true;
        case Shape::Acroterion: acroterionFaces(cell, b, faces); return true;
        case Shape::Finial: lathe(b, 0.5f, 0.5f, FINIAL, static_cast<int>(std::size(FINIAL)), 10, faces); return true;
        case Shape::CrossFinial: crossFaces(around, cell, b, faces); return true;
        default: return false;
    }
}

} // namespace nl
