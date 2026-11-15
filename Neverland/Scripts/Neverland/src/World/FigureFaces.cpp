#include "World/FigureFaces.hpp"

#include "World/FaceKit.hpp"
#include "World/Figures.hpp"

#include <algorithm>
#include <cmath>

namespace nl {

namespace {

    using glm::ivec3;
    using glm::vec2;
    using glm::vec3;
    using namespace kit;

    int dotOf(ivec3 a, ivec3 b) {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    const ivec3 SIX[6] = {ivec3(1, 0, 0), ivec3(-1, 0, 0), ivec3(0, 1, 0), ivec3(0, -1, 0), ivec3(0, 0, 1), ivec3(0, 0, -1)};

    // Drops the faces from `from` on that lie in a side of the cell behind which the figure goes on.
    template<typename GoesOn> // GoesOn: bool(ivec3 toward the cell behind a side)
    void prune(std::vector<Face> &faces, size_t from, GoesOn &&goesOn) {
        for (const ivec3 &side : SIX) {
            if (!goesOn(side)) { continue; }
            const int axis = side.x != 0 ? 0 : side.y != 0 ? 1 : 2;
            dropOn(faces, from, axis, side[axis] > 0 ? 1.f : 0.f);
        }
    }

    // ---- arches and gables

    // A piece of an arch or of a gable goes on behind a side of its cell: along its row and up
    // and down that is the same figure; across the row another one stands there — it goes on when
    // that is the same piece of a figure like it: the next slice of a tunnel, of a roof.
    template<typename Of> // Of: Figure(const Around &, const Cell &)
    bool planeGoesOn(const Around &around, const Cell &cell, const Figure &figure, ivec3 side, Of &&of) {
        const Cell next = around(side);
        if (!sameFigure(cell, next)) { return false; }
        const Figure other = of(around.at(side), next);
        if (!other.part) { return false; }
        const bool across = side.y == 0 && dotOf(side, glm::abs(figureAlong(cell))) == 0;
        return !across || other == figure;
    }

    // How far the band of a framed arch lies inside the two faces of its cell, and the wall over
    // it; how thick a blind arch lies on its wall.
    constexpr float BAND_SUNK = 0.07f, BODY_SUNK = 0.16f, BLIND_DEEP = 0.2f;

    // The keystone of a framed arch: a wedge at its crown, as deep as the cell — it stands out of
    // the band —, from a little under the line up over the band.
    void keystone(const BlockInfo &b, const Figure &figure, std::vector<Face> &faces) {
        // As wide as the band is, and wider above; from a little under the line to over the band.
        const float band = figureBandWidth(figure), FOOT = band * 0.75f, HEAD = band * 1.15f, HIGH = band + 0.12f, DROP = 0.05f;
        const float half = static_cast<float>(figure.count) * 0.5f, c = half - static_cast<float>(figure.index), y0 = static_cast<float>(figure.level);
        if (c + HEAD <= 0.f || c - HEAD >= 1.f) { return; }
        const float yb = figureHeight(figure, half - FOOT) - DROP - y0, yt = std::min(figure.rise + HIGH, static_cast<float>(figure.rows)) - y0;
        if (yt <= 0.f || yb >= 1.f || yt - yb < 0.02f) { return; }
        const vec2 corners[4] = {vec2(c - FOOT, yb), vec2(c + FOOT, yb), vec2(c + HEAD, yt), vec2(c - HEAD, yt)};
        for (float z : {0.f, 1.f}) {
            Poly poly;
            for (const vec2 &corner : corners) { poly.add(vec3(corner.x, corner.y, z)); }
            if (cutToCell(poly)) { put(b, poly, vec3(0, 0, z > 0.5f ? 1.f : -1.f), false, true, faces); }
        }
        const auto side = [&](int i, int j, vec3 normal) {
            Poly poly;
            poly.add(vec3(corners[i].x, corners[i].y, 0.f));
            poly.add(vec3(corners[j].x, corners[j].y, 0.f));
            poly.add(vec3(corners[j].x, corners[j].y, 1.f));
            poly.add(vec3(corners[i].x, corners[i].y, 1.f));
            if (cutToCell(poly)) { put(b, poly, normal, false, true, faces); }
        };
        const float h = yt - yb, lean = HEAD - FOOT;
        side(0, 3, vec3(-h, -lean, 0));
        side(1, 2, vec3(h, -lean, 0));
        side(0, 1, vec3(0, -1, 0));
        side(3, 2, vec3(0, 1, 0));
    }

    bool archFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        const Figure figure = archOf(around, cell);
        if (!figure.part) { return false; }
        const Shape shape = cell.shape();
        const float x0 = static_cast<float>(figure.index), y0 = static_cast<float>(figure.level), half = static_cast<float>(figure.count) * 0.5f;
        std::vector<vec2> line;
        figureLine(figure, line);
        std::vector<float> xs;
        for (const vec2 &point : line) { xs.push_back(point.x); }
        if (shape == Shape::ArchMolded || shape == Shape::ArchBlind) {
            // Where the outside of the band leaves the cell through its floor and its ceiling.
            const float band = figureBandWidth(figure);
            for (float level : {y0, y0 + 1.f}) {
                const float t = level / (figure.rise + band);
                if (t <= 0.f || t >= 1.f) { continue; }
                const float reach = (half + band) * std::sqrt(1.f - t * t);
                for (float x : {half - reach - x0, half + reach - x0}) {
                    if (x > 0.01f && x < 0.99f) { xs.push_back(x); }
                }
            }
            std::sort(xs.begin(), xs.end());
            std::vector<float> apart;
            for (float x : xs) {
                if (apart.empty() || x - apart.back() >= 0.01f) { apart.push_back(x); }
            }
            xs = apart;
        }
        std::vector<float> curve, band, top;
        for (float x : xs) {
            curve.push_back(std::clamp(figureHeight(figure, x0 + x) - y0, 0.f, 1.f));
            band.push_back(std::clamp(figureBand(figure, x0 + x) - y0, curve.back(), 1.f));
            top.push_back(1.f);
        }
        const float corner = figureCorner(figure);
        const size_t from = faces.size();
        // What is over the curve, through the depth of the cell. A framed arch is a band along the
        // curve, the wall over it sunk behind the band, and a keystone; a blind one is the band
        // alone, thin, at the back of its cell.
        if (shape == Shape::ArchMolded) {
            slice(b, xs, curve, band, BAND_SUNK, 1.f - BAND_SUNK, SLICE_ALL, true, true, faces, corner);
            slice(b, xs, band, top, BODY_SUNK, 1.f - BODY_SUNK, SLICE_ALL & ~SLICE_LOWER, false, false, faces);
            keystone(b, figure, faces);
        } else if (shape == Shape::ArchBlind) {
            slice(b, xs, curve, band, 1.f - BLIND_DEEP, 1.f, SLICE_ALL, true, true, faces, corner);
        } else {
            slice(b, xs, curve, top, 0.f, 1.f, SLICE_ALL, true, false, faces, corner);
        }
        settle(faces, from, figureTurns(cell), figureHangs(cell));
        prune(faces, from, [&](ivec3 side) { return planeGoesOn(around, cell, figure, side, archOf); });
        return true;
    }

    // The frame of a pediment along its line, and how far its field is sunk behind it; a piece
    // that lies on a wall is this deep, its field sunk this far.
    constexpr float FRAME = 0.19f, FIELD_SUNK = 0.125f, ON_WALL = 0.3f, ON_WALL_SUNK = 0.1f;

    bool gableFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        const Figure figure = gableOf(around, cell);
        if (!figure.part) { return false; }
        const Shape shape = cell.shape();
        const bool round = figure.curve != Curve::Triangle, framed = shape == Shape::Pediment || shape == Shape::PedimentRound, engaged = cell.engaged();
        const float x0 = static_cast<float>(figure.index), y0 = static_cast<float>(figure.level);
        // The places the line is taken at: its own, and — under the frame of a pediment — those
        // of the same line a frame lower, where that one leaves the cell.
        std::vector<vec2> line;
        figureLine(figure, line);
        std::vector<float> xs;
        for (const vec2 &point : line) { xs.push_back(point.x); }
        if (framed) {
            figureLine(figure, line, FRAME);
            for (const vec2 &point : line) { xs.push_back(point.x); }
            std::sort(xs.begin(), xs.end());
            std::vector<float> apart;
            for (float x : xs) {
                if (apart.empty() || x - apart.back() >= 0.01f) { apart.push_back(x); }
            }
            xs = apart;
        }
        std::vector<float> slope, floor;
        for (float x : xs) {
            slope.push_back(std::clamp(figureHeight(figure, x0 + x) - y0, 0.f, 1.f));
            floor.push_back(0.f);
        }
        const float corner = figureCorner(figure), front = engaged ? 1.f - ON_WALL : 0.f;
        const size_t from = faces.size();
        // What is under the line. A pediment has a frame along the line, as deep as the piece,
        // and a field sunk behind it on its faces.
        if (!framed) {
            slice(b, xs, floor, slope, front, 1.f, SLICE_ALL, false, round, faces, corner);
        } else {
            std::vector<float> under;
            for (size_t i = 0; i < xs.size(); i++) { under.push_back(std::clamp(figureHeight(figure, x0 + xs[i]) - FRAME - y0, 0.f, slope[i])); }
            slice(b, xs, floor, under, front + (engaged ? ON_WALL_SUNK : FIELD_SUNK), engaged ? 1.f : 1.f - FIELD_SUNK, SLICE_ALL & ~SLICE_UPPER, false, false, faces);
            slice(b, xs, under, slope, front, 1.f, SLICE_ALL, false, round, faces, corner);
        }
        settle(faces, from, figureTurns(cell), false);
        prune(faces, from, [&](ivec3 side) { return planeGoesOn(around, cell, figure, side, gableOf); });
        return true;
    }

    // ---- a vault

    // How far along a line each of its points is, as a share of its length.
    std::vector<float> lengths(const std::vector<vec2> &line) {
        std::vector<float> along(line.size(), 0.f);
        for (size_t i = 1; i < line.size(); i++) { along[i] = along[i - 1] + glm::distance(line[i], line[i - 1]); }
        const float whole = std::max(along.empty() ? 0.f : along.back(), 1e-4f);
        for (float &value : along) { value /= whole; }
        return along;
    }

    // Where the underside of a line looks at one of its points, in the plane of the line: the
    // mean of the pieces that meet there and are bent — but in the point of a pointed line.
    vec2 underOf(const std::vector<vec2> &line, size_t i, size_t piece, float corner) {
        const auto of = [&](size_t k) { return glm::normalize(vec2(line[k + 1].y - line[k].y, -(line[k + 1].x - line[k].x))); };
        const auto bent = [&](size_t k) { return !(line[k].y == line[k + 1].y && (line[k].y <= 0.f || line[k].y >= 1.f)); };
        if (corner >= 0.f && std::abs(line[i].x - corner) < 1e-3f) { return of(piece); }
        vec2 sum(0.f);
        if (i > 0 && bent(i - 1)) { sum += of(i - 1); }
        if (i + 1 < line.size() && bent(i)) { sum += of(i); }
        return glm::length(sum) > 1e-5f && bent(piece) ? glm::normalize(sum) : of(piece);
    }

    // What of a line from `a` to `c` lies between the two sides of the cell across `axis`.
    bool clipSegment(vec3 &a, vec3 &c, int axis) {
        const float run = c[axis] - a[axis];
        if (std::abs(run) < 1e-7f) { return a[axis] >= 0.f && a[axis] <= 1.f; }
        float t0 = (0.f - a[axis]) / run, t1 = (1.f - a[axis]) / run;
        if (t0 > t1) { std::swap(t0, t1); }
        t0 = std::max(t0, 0.f);
        t1 = std::min(t1, 1.f);
        if (t0 >= t1) { return false; }
        const vec3 from = a, whole = c - a;
        a = from + whole * t0;
        c = from + whole * t1;
        return true;
    }

    // The ribs of a ribbed vault: a bar under each of its two groins — the lines over which its
    // tunnels are as high, from corner to corner of the bay.
    void ribs(const BlockInfo &b, const Vault &vault, const std::vector<vec2> &lx, std::vector<Face> &faces) {
        constexpr float WIDE = 0.07f, DEEP = 0.08f;
        const float wide = static_cast<float>(vault.x.count), deep = static_cast<float>(vault.z.count);
        const vec2 middle(wide * 0.5f - static_cast<float>(vault.x.index), deep * 0.5f - static_cast<float>(vault.z.index)); // of the bay, in the cell
        for (float sign : {1.f, -1.f}) {
            const auto zAt = [&](float x) { return middle.y + sign * (x - middle.x) * deep / wide; };
            for (size_t i = 0; i + 1 < lx.size(); i++) {
                if ((lx[i].y >= 1.f - 1e-3f && lx[i + 1].y >= 1.f - 1e-3f) || (lx[i].y <= 1e-3f && lx[i + 1].y <= 1e-3f)) { continue; }
                vec3 p0(lx[i].x, lx[i].y, zAt(lx[i].x)), p1(lx[i + 1].x, lx[i + 1].y, zAt(lx[i + 1].x));
                if (!clipSegment(p0, p1, 2)) { continue; }
                const vec3 run = p1 - p0;
                if (glm::length(vec2(run.x, run.z)) < 1e-4f) { continue; }
                const vec3 level = glm::normalize(vec3(run.x, 0, run.z)), across(-level.z, 0, level.x);
                vec3 under = glm::normalize(glm::cross(across, run));
                if (glm::dot(under, vec3(middle.x - p0.x, -0.3f, middle.y - p0.z)) < 0.f) { under = -under; }
                const vec3 off = across * WIDE, down = under * DEEP, lift(0, 0.02f, 0);
                flat(b, under, {p0 - off + down, p1 - off + down, p1 + off + down, p0 + off + down}, faces);
                flat(b, -across, {p0 - off + lift, p1 - off + lift, p1 - off + down, p0 - off + down}, faces);
                flat(b, across, {p0 + off + lift, p1 + off + lift, p1 + off + down, p0 + off + down}, faces);
            }
        }
    }

    bool vaultFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        const Vault vault = vaultOf(around, cell);
        if (!vault.part) { return false; }
        std::vector<vec2> lx, lz;
        figureLine(vault.x, lx);
        figureLine(vault.z, lz);
        const std::vector<float> alongX = lengths(lx), alongZ = lengths(lz);
        const float cornerX = figureCorner(vault.x), cornerZ = figureCorner(vault.z);
        const auto goesOn = [&](ivec3 side) {
            const Cell next = around(side);
            return sameFigure(cell, next) && vaultOf(around.at(side), next).part;
        };
        const bool onMore = goesOn(ivec3(0, -1, 0));
        // The underside: over every place, the higher of the two tunnels. The lines of the two
        // arches cut the cell into fields; a field is two flat pieces, cut along the groin where
        // the groin runs through it.
        for (size_t j = 0; j + 1 < lz.size(); j++) {
            for (size_t i = 0; i + 1 < lx.size(); i++) {
                const size_t is[4] = {i, i + 1, i + 1, i}, js[4] = {j, j, j + 1, j + 1};
                float y[4], lead[4]; // the height over a corner, and by how much the arch across X is the higher there
                float low = 1.f, high = 0.f;
                for (int k = 0; k < 4; k++) {
                    y[k] = std::max(lx[is[k]].y, lz[js[k]].y);
                    lead[k] = lx[is[k]].y - lz[js[k]].y;
                    low = std::min(low, y[k]);
                    high = std::max(high, y[k]);
                }
                if (low >= 1.f - 1e-4f) { continue; }            // a tunnel is over the whole field
                if (high <= 1e-4f && onMore) { continue; }       // the floor of the cell: the vault goes on under it
                const bool cut02 = (lead[1] > 0.f) != (lead[3] > 0.f);
                const int pieces[2][3] = {{0, 1, cut02 ? 2 : 3}, {cut02 ? 0 : 1, 2, 3}};
                for (const auto &piece : pieces) {
                    const bool acrossX = lead[piece[0]] + lead[piece[1]] + lead[piece[2]] >= 0.f;
                    Poly poly;
                    vec3 looks(0.f);
                    for (int k : piece) {
                        vec3 normal;
                        vec2 tile;
                        if (acrossX) {
                            const vec2 n = underOf(lx, is[k], i, cornerX);
                            normal = vec3(n.x, n.y, 0);
                            tile = vec2(lz[js[k]].x, alongX[is[k]]);
                        } else {
                            const vec2 n = underOf(lz, js[k], j, cornerZ);
                            normal = vec3(0, n.y, n.x);
                            tile = vec2(lx[is[k]].x, alongZ[js[k]]);
                        }
                        looks += normal;
                        poly.add(vec3(lx[is[k]].x, y[k], lz[js[k]].x), normal, tile);
                    }
                    put(b, poly, looks, true, false, faces, b.side);
                }
            }
        }
        // Its sides — what is over the tunnels there — and its top, where the vault does not go on.
        const auto wall = [&](int axis, float plane, const std::vector<vec2> &line, float other) {
            const float out = plane > 0.5f ? 1.f : -1.f;
            const vec3 normal = axis == 0 ? vec3(out, 0, 0) : vec3(0, 0, out);
            const auto at = [&](float t, float height) { return axis == 0 ? vec3(plane, height, t) : vec3(t, height, plane); };
            for (size_t k = 0; k + 1 < line.size(); k++) {
                const float ya = std::max(line[k].y, other), yb = std::max(line[k + 1].y, other);
                if (ya >= 1.f - 1e-4f && yb >= 1.f - 1e-4f) { continue; }
                flat(b, normal, {at(line[k].x, ya), at(line[k + 1].x, yb), at(line[k + 1].x, 1.f), at(line[k].x, 1.f)}, faces);
            }
        };
        if (!goesOn(ivec3(-1, 0, 0))) { wall(0, 0.f, lz, lx.front().y); }
        if (!goesOn(ivec3(1, 0, 0))) { wall(0, 1.f, lz, lx.back().y); }
        if (!goesOn(ivec3(0, 0, -1))) { wall(2, 0.f, lx, lz.front().y); }
        if (!goesOn(ivec3(0, 0, 1))) { wall(2, 1.f, lx, lz.back().y); }
        if (!goesOn(ivec3(0, 1, 0))) { flat(b, vec3(0, 1, 0), {vec3(0, 1, 0), vec3(1, 1, 0), vec3(1, 1, 1), vec3(0, 1, 1)}, faces); }
        if (cell.shape() == Shape::VaultRib) { ribs(b, vault, lx, faces); }
        return true;
    }

    // ---- what is round in plan

    bool molding(Shape shape) {
        return shape == Shape::RoundCornice || shape == Shape::RoundBelt;
    }

    // The piece of a round figure in a cell: `piece` is a cell of the figure — its shape, how it
    // stands —, `figure` the figure as this cell sees it. `cuts` names the sides of the cell
    // (bits of a Facing) at which the figure does not go on: what a side cuts out of it is drawn.
    void roundPiece(const BlockInfo &b, const Cell &piece, const RoundFigure &figure, int cuts, std::vector<Face> &faces) {
        const Shape shape = piece.shape();
        const Wheel &wheel = figure.wheel;
        float nearest = 0.f, farthest = 0.f;
        wheelReach(wheel, nearest, farthest);
        // Drawn as it stands on a floor; a piece that hangs from above is turned over at the end.
        const bool hangs = piece.flipped() && Blocks::shape(shape).flips;
        Cell standing = piece;
        standing.stance = static_cast<uint8_t>(standing.stance & ~Cell::FLIPPED);
        // Where the cell stands against something solid it is not cut round: it goes on to its sides.
        const float beyond = farthest + 1.f;
        const float outer = figure.outer, inner = figure.inner;
        const float outerCut = figure.cutOuter ? outer : beyond, innerCut = figure.cutInner ? inner : 0.f;
        const size_t from = faces.size();
        // An upright round wall between two heights, seen from outside or from the middle.
        const auto wall = [&](float radius, float y0, float y1, bool outside) {
            const vec2 looks(outside ? 1.f : -1.f, 0.f);
            revolve(b, wheel, Turned{radius, y0, looks, 1.f - y0}, Turned{radius, y1, looks, 1.f - y1}, true, faces);
        };
        const bool hollow = innerCut > 0.f; // it has an inside that is cut round
        // A flat ring of it at a height: its inner edge meets the wall of its inside.
        const auto floor = [&](float r0, float r1, float y, bool up, bool wide1 = false) { washer(b, wheel, r0, r1, y, up, faces, hollow && r0 == innerCut, wide1); };
        switch (shape) {
            case Shape::RoundBlock:
            case Shape::RoundWall:
            case Shape::RoundSlab: {
                const float top = shape == Shape::RoundSlab ? 0.5f : 1.f;
                if (nearest >= innerCut - 1e-4f && farthest <= outerCut + 1e-4f) {
                    // All of the cell lies in the figure.
                    box(b, vec3(0), vec3(1, top, 1), ALL, faces);
                    break;
                }
                if (figure.cutOuter) { wall(outer, 0.f, top, true); }
                if (hollow) { wall(inner, 0.f, top, false); }
                floor(innerCut, outerCut, top, true);
                floor(innerCut, outerCut, 0.f, false);
                break;
            }
            case Shape::RoundStair:
                // Two steps, the low one at the side the stairs are entered from; cut round on
                // both sides where they are open.
                if (figure.cutOuter) { wall(outer, 0.f, figure.outward ? 1.f : 0.5f, true); }
                if (hollow) { wall(inner, 0.f, figure.outward ? 0.5f : 1.f, false); }
                if (!figure.outward) {
                    floor(outer - 0.5f, outerCut, 0.5f, true);
                    wall(outer - 0.5f, 0.5f, 1.f, true);
                    floor(innerCut, outer - 0.5f, 1.f, true);
                } else {
                    floor(innerCut, inner + 0.5f, 0.5f, true, true);
                    wall(inner + 0.5f, 0.5f, 1.f, false);
                    washer(b, wheel, inner + 0.5f, outerCut, 1.f, true, faces, true, false);
                }
                floor(innerCut, outerCut, 0.f, false);
                break;
            case Shape::RoundCornice: {
                // The steps of a cornice (World/Shapes.hpp) around the wall behind it; the row of
                // teeth is a plain step, as it is around a corner.
                const int count = static_cast<int>(std::size(CORNICE_BANDS));
                const auto out = [&](float depth) { return std::min(inner + depth, outer); };
                for (int k = 0; k < count; k++) {
                    const CorniceBand &band = CORNICE_BANDS[k];
                    wall(out(band.depth), band.y0, band.y1, true);
                    washer(b, wheel, out(k + 1 < count ? CORNICE_BANDS[k + 1].depth : 0.f), out(band.depth), band.y1, true, faces);
                }
                washer(b, wheel, inner, out(CORNICE_BANDS[0].depth), 0.f, false, faces);
                const float teeth = (CORNICE_TEETH.depth + CORNICE_BANDS[2].depth) * 0.5f;
                wall(out(teeth), CORNICE_TEETH.y0, CORNICE_TEETH.y1, true);
                washer(b, wheel, out(CORNICE_BANDS[2].depth), out(teeth), CORNICE_TEETH.y1, true, faces);
                washer(b, wheel, out(CORNICE_BANDS[2].depth), out(teeth), CORNICE_TEETH.y0, false, faces);
                wall(inner, 0.f, CORNICE_BANDS[count - 1].y1, false); // its back, where no wall hides it
                break;
            }
            case Shape::RoundBelt: {
                const int count = static_cast<int>(std::size(BELT));
                for (int k = 0; k + 1 < count; k++) {
                    const float dy = BELT[k + 1].y - BELT[k].y, dd = BELT[k + 1].depth - BELT[k].depth;
                    if (std::abs(dy) < 1e-5f && std::abs(dd) < 1e-5f) { continue; }
                    const vec2 looks = glm::normalize(vec2(dy, -dd));
                    revolve(b, wheel, Turned{inner + BELT[k].depth, BELT[k].y, looks, 1.f - BELT[k].y},
                            Turned{inner + BELT[k + 1].depth, BELT[k + 1].y, looks, 1.f - BELT[k + 1].y}, true, faces);
                }
                wall(inner, 0.f, BELT_HEIGHT, false);
                break;
            }
            default: return;
        }
        for (int side = 0; side < 4; side++) {
            if ((cuts & (1 << side)) == 0) { continue; }
            section(b, wheel, side, [&](float distance, float &low, float &high) { return roundExtent(standing, figure, distance, low, high); },
                    {outer, inner, outer - 0.5f, inner + 0.5f}, faces);
        }
        settle(faces, from, 0, hangs);
    }

    bool roundFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        const RoundFigure figure = roundOf(around, cell);
        if (!figure.part) { return false; }
        const Shape shape = cell.shape();
        const auto goesOn = [&](ivec3 side) {
            const Cell next = around(side);
            if (!sameFigure(cell, next)) { return false; }
            const RoundFigure other = roundOf(around.at(side), next);
            if (!other.part) { return false; }
            // Beside it: the same ring — the same body where both are cut alike.
            if (side.y == 0) { return other.cutOuter == figure.cutOuter && other.cutInner == figure.cutInner; }
            // The cell over it or under it is of another ring: it goes on there when that is the
            // same circle and the two fill their cells to the side they share.
            return (shape == Shape::RoundBlock || shape == Shape::RoundWall) && other == figure && glm::distance(other.wheel.middle, figure.wheel.middle) < 1e-3f;
        };
        int cuts = 0;
        for (int side = 0; side < 4; side++) {
            if (!goesOn(facingVector(static_cast<Facing>(side)))) { cuts |= 1 << side; }
        }
        const size_t from = faces.size();
        roundPiece(b, cell, figure, cuts, faces);
        prune(faces, from, goesOn);
        // A molding and the body it runs around share the cells where they meet — those the
        // circle between the two passes through. Such a cell is of one of them and shows, of the
        // other, what that one puts into it: a cornice does not break where the wall has the cell.
        vec2 seen[8];
        Shape seenShape[8];
        int seenCount = 0;
        for (int dz = -1; dz <= 1; dz++) {
            for (int dx = -1; dx <= 1; dx++) {
                const Cell next = around(ivec3(dx, 0, dz));
                if ((dx == 0 && dz == 0) || next.isAir() || Blocks::shape(next.shape()).figure != FigureKind::Ring || next.shape() == shape) { continue; }
                if (molding(next.shape()) == molding(shape)) { continue; }
                RoundFigure theirs = roundOf(around.at(ivec3(dx, 0, dz)), next);
                if (theirs.outer <= 0.f) { continue; }
                theirs.wheel.middle += vec2(static_cast<float>(dx), static_cast<float>(dz));
                theirs.cutOuter = theirs.cutInner = true;
                bool known = false;
                for (int k = 0; k < seenCount; k++) { known = known || (seenShape[k] == next.shape() && glm::distance(seen[k], theirs.wheel.middle) < 1e-3f); }
                float nearest = 0.f, farthest = 0.f;
                wheelReach(theirs.wheel, nearest, farthest);
                if (known || nearest >= theirs.outer || farthest <= theirs.inner) { continue; }
                seen[seenCount] = theirs.wheel.middle;
                seenShape[seenCount++] = next.shape();
                const BlockInfo &other = Blocks::info(next.kind);
                const size_t first = faces.size();
                roundPiece(other, next, theirs, 0, faces);
                // It keeps the paint of the cell it comes from.
                for (size_t k = first; k < faces.size(); k++) { faces[k].paintIndex = other.paintable ? next.paint : 0; }
            }
        }
        return true;
    }

    // ---- domes

    // Where the hollow of a dome closes over its foot.
    float hollowTop(Shape shape, float radius, float height) {
        return shape == Shape::Dome ? height - 1.f : height * (radius - 1.f) / radius;
    }

    // The outline of a dome — of its hollow, `inside` — as points a step apart along it, from its
    // foot up. Each carries how far along the outline it is, in `v`.
    void outlineOf(Shape shape, float radius, float height, bool inside, float step, std::vector<Turned> &rings) {
        rings.clear();
        constexpr int FINE = 96;
        const float top = inside ? hollowTop(shape, radius, height) : height;
        vec2 fine[FINE + 1];
        float along[FINE + 1];
        for (int i = 0; i <= FINE; i++) {
            const float y = top * static_cast<float>(i) / FINE;
            // Its skin lies a little inside the body its cells are found by (FIGURE_SKIN).
            const float r = inside ? domeInner(shape, radius, height, y) + FIGURE_SKIN : domeOuter(shape, radius, height, y) - FIGURE_SKIN;
            fine[i] = vec2(std::max(0.f, r), y);
            along[i] = i == 0 ? 0.f : along[i - 1] + glm::distance(fine[i], fine[i - 1]);
        }
        fine[FINE].x = 0.f; // it closes on its upright
        const float whole = along[FINE];
        const int pieces = std::max(1, static_cast<int>(std::ceil(whole / step - 1e-3f)));
        int at = 0;
        for (int k = 0; k <= pieces; k++) {
            const float s = std::min(whole, static_cast<float>(k) * step);
            while (at + 1 < FINE && along[at + 1] < s) { at++; }
            const float span = along[at + 1] - along[at], t = span > 1e-6f ? std::clamp((s - along[at]) / span, 0.f, 1.f) : 0.f;
            const vec2 point = glm::mix(fine[at], fine[at + 1], t);
            // Where the outline runs there: across the two pieces around the point.
            const vec2 before = fine[std::max(0, at - (t < 0.5f ? 1 : 0))], after = fine[std::min(FINE, at + 1 + (t >= 0.5f ? 1 : 0))];
            vec2 runs = after - before;
            runs = glm::length(runs) > 1e-6f ? glm::normalize(runs) : vec2(0.f, 1.f);
            Turned ring;
            ring.r = point.x;
            ring.y = point.y;
            ring.n = inside ? vec2(-runs.y, runs.x) : vec2(runs.y, -runs.x);
            ring.v = s;
            rings.push_back(ring);
        }
    }

    bool domeFaces(const Around &around, const Cell &cell, const BlockInfo &b, std::vector<Face> &faces) {
        const DomeFigure figure = domeOf(around, cell);
        if (!figure.part) { return false; }
        const Shape shape = cell.shape();
        const Wheel &wheel = figure.wheel;
        const float radius = figure.radius, height = figure.height, floor = figure.floor;
        // A whole number of pieces to a tile along the outline too.
        const int perTile = radius < 3.f ? 3 : 2;
        const float step = 1.f / static_cast<float>(perTile);
        const bool hollow = domeInner(shape, radius, height, 0.f) > 0.f;
        static thread_local std::vector<Turned> rings;
        for (bool inside : {false, true}) {
            if (inside && !hollow) { break; }
            outlineOf(shape, radius, height, inside, step, rings);
            for (size_t k = 0; k + 1 < rings.size(); k++) {
                Turned a = rings[k], c = rings[k + 1];
                const float v = 1.f - static_cast<float>(k % static_cast<size_t>(perTile)) * step;
                a.v = v;
                c.v = v - (rings[k + 1].v - rings[k].v);
                a.y -= floor;
                c.y -= floor;
                revolve(b, wheel, a, c, true, faces);
            }
        }
        const auto goesOn = [&](ivec3 side) {
            const Cell next = around(side);
            return sameFigure(cell, next) && domeOf(around.at(side), next).part;
        };
        // What the sides of the cell cut out of it, where it does not go on: its foot, the rim of
        // an eye left open in it.
        const auto ringAt = [&](float y, bool up) {
            const float at = floor + y;
            if (at > height + 1e-4f) { return; }
            const float inner = hollow ? domeInner(shape, radius, height, at) + FIGURE_SKIN : 0.f;
            washer(b, wheel, inner, domeOuter(shape, radius, height, at) - FIGURE_SKIN, y, up, faces, hollow, false);
        };
        if (!goesOn(ivec3(0, -1, 0))) { ringAt(0.f, false); }
        if (!goesOn(ivec3(0, 1, 0))) { ringAt(1.f, true); }
        const auto within = [&](float distance, float y) {
            const float at = floor + y;
            return at <= height && distance <= domeOuter(shape, radius, height, at) && distance >= domeInner(shape, radius, height, at);
        };
        const auto extent = [&](float distance, float &low, float &high) {
            constexpr int STEPS = 16;
            bool any = false;
            for (int i = 0; i <= STEPS; i++) {
                const float y = static_cast<float>(i) / STEPS;
                if (!within(distance, y)) { continue; }
                if (!any) { low = y; }
                high = y;
                any = true;
            }
            if (!any) { return false; }
            // The two ends, to where the figure really ends.
            const auto edge = [&](float in, float out) {
                for (int i = 0; i < 10; i++) {
                    const float middle = (in + out) * 0.5f;
                    (within(distance, middle) ? in : out) = middle;
                }
                return in;
            };
            if (low > 0.f) { low = edge(low, low - 1.f / STEPS); }
            if (high < 1.f) { high = edge(high, high + 1.f / STEPS); }
            return high - low > 1e-4f;
        };
        for (int side = 0; side < 4; side++) {
            if (goesOn(facingVector(static_cast<Facing>(side)))) { continue; }
            section(b, wheel, side, extent, {}, faces);
        }
        return true;
    }

} // namespace

bool figureFaces(const Around &around, const Cell &cell, std::vector<Face> &faces) {
    const BlockInfo &b = Blocks::info(cell.kind);
    switch (Blocks::shape(cell.shape()).figure) {
        case FigureKind::Arch: return archFaces(around, cell, b, faces);
        case FigureKind::Gable: return gableFaces(around, cell, b, faces);
        case FigureKind::Vault: return vaultFaces(around, cell, b, faces);
        case FigureKind::Ring: return roundFaces(around, cell, b, faces);
        case FigureKind::Dome: return domeFaces(around, cell, b, faces);
        case FigureKind::None: break;
    }
    return false;
}

} // namespace nl
