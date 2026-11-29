#include "World/ShapeFaces.hpp"

#include "World/FaceKit.hpp"
#include "World/FigureFaces.hpp"
#include "World/Figures.hpp"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace nl {

using glm::ivec3;
using glm::vec2;
using glm::vec3;
using namespace kit;

vec3 turn(vec3 p, int turns) {
    for (int i = 0; i < turns; i++) { p = vec3(1.f - p.z, p.y, p.x); }
    return p;
}

vec3 turnNormal(vec3 n, int turns) {
    for (int i = 0; i < turns; i++) { n = vec3(-n.z, n.y, n.x); }
    return n;
}


void boxFaces(vec3 mn, vec3 mx, const uint8_t tiles[6], bool paint, Pass pass, int half, std::vector<Face> &faces) {
    const float x0 = mn.x, y0 = mn.y, z0 = mn.z, x1 = mx.x, y1 = mx.y, z1 = mx.z;
    // +X
    faces.push_back({4, {vec3(x1, y0, z1), vec3(x1, y0, z0), vec3(x1, y1, z0), vec3(x1, y1, z1)},
                     {vec2(1 - z1, 1 - y0), vec2(1 - z0, 1 - y0), vec2(1 - z0, 1 - y1), vec2(1 - z1, 1 - y1)},
                     vec3(1, 0, 0), tiles[0], paint, pass, half});
    // −X
    faces.push_back({4, {vec3(x0, y0, z0), vec3(x0, y0, z1), vec3(x0, y1, z1), vec3(x0, y1, z0)},
                     {vec2(z0, 1 - y0), vec2(z1, 1 - y0), vec2(z1, 1 - y1), vec2(z0, 1 - y1)}, vec3(-1, 0, 0), tiles[1], paint,
                     pass, half});
    // +Y
    faces.push_back({4, {vec3(x0, y1, z0), vec3(x0, y1, z1), vec3(x1, y1, z1), vec3(x1, y1, z0)},
                     {vec2(x0, z0), vec2(x0, z1), vec2(x1, z1), vec2(x1, z0)}, vec3(0, 1, 0), tiles[2], paint, pass, 0});
    // −Y
    faces.push_back({4, {vec3(x0, y0, z1), vec3(x0, y0, z0), vec3(x1, y0, z0), vec3(x1, y0, z1)},
                     {vec2(x0, 1 - z1), vec2(x0, 1 - z0), vec2(x1, 1 - z0), vec2(x1, 1 - z1)}, vec3(0, -1, 0), tiles[3], paint,
                     pass, 0});
    // +Z
    faces.push_back({4, {vec3(x0, y0, z1), vec3(x1, y0, z1), vec3(x1, y1, z1), vec3(x0, y1, z1)},
                     {vec2(x0, 1 - y0), vec2(x1, 1 - y0), vec2(x1, 1 - y1), vec2(x0, 1 - y1)}, vec3(0, 0, 1), tiles[4], paint, pass,
                     half});
    // −Z
    faces.push_back({4, {vec3(x1, y0, z0), vec3(x0, y0, z0), vec3(x0, y1, z0), vec3(x1, y1, z0)},
                     {vec2(1 - x1, 1 - y0), vec2(1 - x0, 1 - y0), vec2(1 - x0, 1 - y1), vec2(1 - x1, 1 - y1)}, vec3(0, 0, -1),
                     tiles[5], paint, pass, half});
}

namespace {

    // A face mirrored across the middle of the cell (x → 1 − x): the right-hand corner from the
    // left-hand one.
    Face mirrored(Face f) {
        for (int i = 0; i < f.count; i++) { f.p[i].x = 1.f - f.p[i].x; }
        f.normal.x = -f.normal.x;
        if (f.count == 4) {
            std::swap(f.p[1], f.p[3]);
            std::swap(f.st[1], f.st[3]);
        } else {
            std::swap(f.p[1], f.p[2]);
            std::swap(f.st[1], f.st[2]);
        }
        return f;
    }

    // A roof in the cell facing north: low at its front (z = 0), high at its back. In a corner two
    // slopes meet: an outer corner is high at one point only (a hip), an inner one is low at one
    // point only (a valley). The left-hand corners are written out; the right-hand ones mirror them.
    void slopeFaces(const BlockInfo &b, StairForm form, std::vector<Face> &faces) {
        const vec3 a(0, 0, 0), bb(1, 0, 0), c(1, 0, 1), d(0, 0, 1), e(0, 1, 1), f(1, 1, 1), g(1, 1, 0);
        const float r = 0.70710678f;
        const Pass pass = b.pass;
        std::vector<Face> out;
        out.push_back({4, {d, a, bb, c}, {vec2(0, 0), vec2(0, 1), vec2(1, 1), vec2(1, 0)}, vec3(0, -1, 0), b.bottom, true, pass, 0});
        switch (form) {
            case StairForm::Straight:
                out.push_back({4, {d, c, f, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                out.push_back({4, {a, e, f, bb}, {vec2(0, 1), vec2(0, 0), vec2(1, 0), vec2(1, 1)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, d, e, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {c, bb, f, f}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                break;
            case StairForm::OuterLeft:
            case StairForm::OuterRight:
                // High at the corner (1, 1): one slope falls to the north, the other to the west.
                out.push_back({3, {a, f, bb, bb}, {vec2(0, 1), vec2(1, 0), vec2(1, 1), vec2(1, 1)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, d, f, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-r, r, 0), b.top, true, pass, 0});
                out.push_back({3, {c, bb, f, f}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {d, c, f, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                break;
            case StairForm::InnerLeft:
            case StairForm::InnerRight:
                // Low at the corner (0, 0) only: the two slopes make a valley from there.
                out.push_back({3, {a, e, f, f}, {vec2(0, 1), vec2(0, 0), vec2(1, 0), vec2(1, 0)}, vec3(0, r, -r), b.top, true, pass, 0});
                out.push_back({3, {a, f, g, g}, {vec2(0, 1), vec2(1, 0), vec2(0, 0), vec2(0, 0)}, vec3(-r, r, 0), b.top, true, pass, 0});
                out.push_back({4, {d, c, f, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(0, 0, 1), b.side, true, pass, 0});
                out.push_back({4, {c, bb, g, f}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, vec3(1, 0, 0), b.side, true, pass, 0});
                out.push_back({3, {bb, a, g, g}, {vec2(0, 1), vec2(1, 1), vec2(0, 0), vec2(0, 0)}, vec3(0, 0, -1), b.side, true, pass, 0});
                out.push_back({3, {a, d, e, e}, {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(1, 0)}, vec3(-1, 0, 0), b.side, true, pass, 0});
                break;
        }
        const bool right = form == StairForm::OuterRight || form == StairForm::InnerRight;
        for (const Face &face : out) { faces.push_back(right ? mirrored(face) : face); }
    }

    void plantFaces(const BlockInfo &b, uint32_t jitter, std::vector<Face> &faces) {
        const float ox = (static_cast<float>(jitter % 7) / 6.f - 0.5f) * 0.25f;
        const float oz = (static_cast<float>((jitter / 7) % 7) / 6.f - 0.5f) * 0.25f;
        const float h = 0.85f + static_cast<float>((jitter / 49) % 5) / 4.f * 0.3f;
        const float lo = 0.12f, hi = 0.88f;
        const vec3 up(0, 1, 0);
        faces.push_back({4, {vec3(lo + ox, 0, lo + oz), vec3(hi + ox, 0, hi + oz), vec3(hi + ox, h, hi + oz), vec3(lo + ox, h, lo + oz)},
                         {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, up, b.side, false, Pass::Cutout, 0});
        faces.push_back({4, {vec3(lo + ox, 0, hi + oz), vec3(hi + ox, 0, lo + oz), vec3(hi + ox, h, lo + oz), vec3(lo + ox, h, hi + oz)},
                         {vec2(0, 1), vec2(1, 1), vec2(1, 0), vec2(0, 0)}, up, b.side, false, Pass::Cutout, 0});
    }

    // The four sides of a box, without its ends: a thin upright thing whose ends are in what it
    // stands between.
    void sideFaces(vec3 mn, vec3 mx, const uint8_t tiles[6], Pass pass, std::vector<Face> &faces) {
        std::vector<Face> box;
        boxFaces(mn, mx, tiles, true, pass, 0, box);
        for (int i : {0, 1, 4, 5}) { faces.push_back(box[static_cast<size_t>(i)]); }
    }


    // ---- the shapes of architecture

    // A column of one of the orders in its cell: the shaft, a base where the column begins and a
    // capital where it ends (World/Shapes.hpp, stackedOn). The sizes are shares of a cell: a shaft
    // a little over half a cell thick carries a capital nearly as wide as the cell.
    void columnFaces(const BlockInfo &b, Shape order, bool base, bool capital, std::vector<Face> &faces) {
        constexpr int ROUND = 12, FLUTES = 16; // corners around a smooth surface; a fluted one has a groove for every two
        constexpr float GROOVE = 0.11f;
        const float c = 0.5f;
        // The foot of an Ionic and a Corinthian column: a plinth and two rolls with a hollow between them.
        const auto atticBase = [&](float shaft) {
            box(b, vec3(0.13f, 0, 0.13f), vec3(0.87f, 0.07f, 0.87f), ALL, faces);
            const Ring rings[] = {{0.35f, 0.07f}, {0.37f, 0.105f}, {0.35f, 0.14f}, {0.30f, 0.15f}, {0.30f, 0.19f},
                                  {0.33f, 0.20f}, {0.34f, 0.225f}, {0.33f, 0.25f}, {shaft * 0.8f, 0.25f}};
            lathe(b, c, c, rings, 9, ROUND, faces);
        };
        switch (order) {
            case Shape::ColumnDoric: {
                // The plainest foot of the orders: a plinth and one roll under the fluted shaft.
                // An echinus — a flat cushion — widens to the square slab that carries the beam.
                const Ring shaft[] = {{0.30f, base ? 0.17f : 0.f, GROOVE}, {0.30f, capital ? 0.72f : 1.f, GROOVE}};
                lathe(b, c, c, shaft, 2, FLUTES * 2, faces);
                if (base) {
                    box(b, vec3(0.09f, 0, 0.09f), vec3(0.91f, 0.07f, 0.91f), ALL, faces);
                    const Ring roll[] = {{0.36f, 0.07f}, {0.39f, 0.095f}, {0.39f, 0.125f}, {0.36f, 0.15f}, {0.32f, 0.17f}, {0.30f * 0.8f, 0.17f}};
                    lathe(b, c, c, roll, 6, ROUND, faces);
                }
                if (capital) {
                    const Ring echinus[] = {{0.24f, 0.72f}, {0.31f, 0.72f}, {0.32f, 0.76f}, {0.38f, 0.83f}, {0.44f, 0.87f}};
                    lathe(b, c, c, echinus, 5, ROUND, faces);
                    box(b, vec3(0.04f, 0.87f, 0.04f), vec3(0.96f, 1, 0.96f), ALL, faces);
                }
                break;
            }
            case Shape::ColumnIonic: {
                const Ring shaft[] = {{0.26f, base ? 0.25f : 0.f, GROOVE}, {0.26f, capital ? 0.72f : 1.f, GROOVE}};
                lathe(b, c, c, shaft, 2, FLUTES * 2, faces);
                if (base) { atticBase(0.26f); }
                if (capital) {
                    // A cushion with a scroll rolled up at each end: the scrolls look to the front and the back.
                    const Ring neck[] = {{0.21f, 0.72f}, {0.30f, 0.72f}, {0.33f, 0.78f}, {0.33f, 0.81f}};
                    lathe(b, c, c, neck, 4, ROUND, faces);
                    box(b, vec3(0.13f, 0.80f, 0.20f), vec3(0.87f, 0.92f, 0.80f), ALL, faces);
                    roll(b, 0.13f, 0.80f, 0.125f, 0.17f, 0.83f, 10, faces);
                    roll(b, 0.87f, 0.80f, 0.125f, 0.17f, 0.83f, 10, faces);
                    box(b, vec3(0.09f, 0.92f, 0.13f), vec3(0.91f, 1, 0.87f), ALL, faces);
                }
                break;
            }
            case Shape::ColumnCorinthian: {
                const Ring shaft[] = {{0.26f, base ? 0.25f : 0.f, GROOVE}, {0.26f, capital ? 0.48f : 1.f, GROOVE}};
                lathe(b, c, c, shaft, 2, FLUTES * 2, faces);
                if (base) { atticBase(0.26f); }
                if (capital) {
                    // A bell with two crowns of leaves, one over the gaps of the other, little
                    // scrolls under the corners of the slab.
                    const Ring bell[] = {{0.21f, 0.48f}, {0.275f, 0.48f}, {0.28f, 0.62f}, {0.32f, 0.80f}, {0.39f, 0.92f}};
                    lathe(b, c, c, bell, 5, ROUND, faces);
                    const Ring lowLeaves[] = {{0.28f, 0.50f}, {0.33f, 0.60f, 0.10f}, {0.38f, 0.67f, 0.26f}};
                    lathe(b, c, c, lowLeaves, 3, 16, faces);
                    const Ring highLeaves[] = {{0.30f, 0.65f}, {0.37f, 0.75f, 0.12f}, {0.43f, 0.82f, 0.28f}};
                    lathe(b, c, c, highLeaves, 3, 16, faces, 1.5f);
                    for (float x : {0.04f, 0.82f}) {
                        for (float z : {0.04f, 0.82f}) { box(b, vec3(x, 0.80f, z), vec3(x + 0.14f, 0.92f, z + 0.14f), ALL, faces); }
                    }
                    box(b, vec3(0.05f, 0.92f, 0.05f), vec3(0.95f, 1, 0.95f), ALL, faces);
                }
                break;
            }
            case Shape::ColumnBulb: {
                // A short column with a belly between two necks: a roll on a plinth below, a
                // roll under a slab above. Piled, every cell has its belly.
                std::vector<Ring> rings;
                if (base) {
                    box(b, vec3(0.14f, 0, 0.14f), vec3(0.86f, 0.08f, 0.86f), ALL, faces);
                    rings = {{0.30f, 0.08f}, {0.32f, 0.11f}, {0.30f, 0.14f}, {0.17f, 0.15f}};
                } else {
                    rings = {{0.17f, 0.f}};
                }
                for (const Ring &ring : {Ring{0.19f, 0.22f}, Ring{0.27f, 0.34f}, Ring{0.33f, 0.47f}, Ring{0.33f, 0.53f}, Ring{0.27f, 0.66f}, Ring{0.19f, 0.78f}}) {
                    rings.push_back(ring);
                }
                if (capital) {
                    for (const Ring &ring : {Ring{0.17f, 0.85f}, Ring{0.30f, 0.86f}, Ring{0.32f, 0.89f}, Ring{0.30f, 0.92f}, Ring{0.20f, 0.92f}}) { rings.push_back(ring); }
                    box(b, vec3(0.12f, 0.92f, 0.12f), vec3(0.88f, 1, 0.88f), ALL, faces);
                } else {
                    rings.push_back({0.17f, 1.f});
                }
                lathe(b, c, c, rings.data(), static_cast<int>(rings.size()), ROUND, faces);
                break;
            }
            default: {
                // The plain, Tuscan one: a smooth shaft, a roll on a plinth, a roll under a slab.
                const Ring shaft[] = {{0.27f, base ? 0.2f : 0.f}, {0.27f, capital ? 0.8f : 1.f}};
                lathe(b, c, c, shaft, 2, ROUND, faces);
                if (base) {
                    box(b, vec3(0.14f, 0, 0.14f), vec3(0.86f, 0.1f, 0.86f), ALL, faces);
                    const Ring rings[] = {{0.35f, 0.1f}, {0.37f, 0.15f}, {0.35f, 0.2f}, {0.22f, 0.2f}};
                    lathe(b, c, c, rings, 4, ROUND, faces);
                }
                if (capital) {
                    const Ring rings[] = {{0.22f, 0.8f}, {0.35f, 0.8f}, {0.37f, 0.85f}, {0.35f, 0.9f}};
                    lathe(b, c, c, rings, 4, ROUND, faces);
                    box(b, vec3(0.12f, 0.9f, 0.12f), vec3(0.88f, 1, 0.88f), ALL, faces);
                }
                break;
            }
        }
    }

    // The bands of an architrave, of a frieze, of the foot and the cap of a pedestal.
    constexpr Band ARCHITRAVE[] = {{0.f, 0.28f, 0.14f}, {0.28f, 0.56f, 0.095f}, {0.56f, 0.84f, 0.05f}, {0.84f, 1.f, 0.f}};
    constexpr Band FRIEZE[] = {{0.f, 0.86f, 0.11f}, {0.86f, 1.f, 0.02f}};

    // A block of rusticated masonry: the block a joint's depth inside its free sides, and on each
    // of them a face that stands out to the side of the cell, a joint's width inside its edges.
    void rusticFaces(const BlockInfo &b, uint8_t joins, std::vector<Face> &faces) {
        constexpr float DEEP = 0.06f, EDGE = 0.06f;
        const bool north = joins & WallJoin::NORTH, east = joins & WallJoin::EAST, south = joins & WallJoin::SOUTH, west = joins & WallJoin::WEST,
                   above = joins & WallJoin::ABOVE, below = joins & WallJoin::BELOW;
        const int free = (north ? 0 : NZ) | (east ? 0 : PX) | (south ? 0 : PZ) | (west ? 0 : NX) | (above ? 0 : PY) | (below ? 0 : NY);
        box(b, vec3(west ? 0.f : DEEP, below ? 0.f : DEEP, north ? 0.f : DEEP), vec3(east ? 1.f : 1.f - DEEP, above ? 1.f : 1.f - DEEP, south ? 1.f : 1.f - DEEP),
            free, faces);
        const float lo = EDGE, hi = 1.f - EDGE;
        if (!north) { box(b, vec3(lo, lo, 0), vec3(hi, hi, DEEP), ALL & ~PZ, faces); }
        if (!south) { box(b, vec3(lo, lo, 1.f - DEEP), vec3(hi, hi, 1), ALL & ~NZ, faces); }
        if (!west) { box(b, vec3(0, lo, lo), vec3(DEEP, hi, hi), ALL & ~PX, faces); }
        if (!east) { box(b, vec3(1.f - DEEP, lo, lo), vec3(1, hi, hi), ALL & ~NX, faces); }
        if (!below) { box(b, vec3(lo, 0, lo), vec3(hi, DEEP, hi), ALL & ~PY, faces); }
        if (!above) { box(b, vec3(lo, 1.f - DEEP, lo), vec3(hi, 1, hi), ALL & ~NY, faces); }
    }


    // The outline of an urn, from its foot to the knob of its lid, as rings around its upright.
    constexpr Ring URN[] = {{0.f, 0.f},      {0.17f, 0.f},    {0.17f, 0.05f},  {0.09f, 0.09f},  {0.08f, 0.2f},
                            {0.2f, 0.3f},    {0.29f, 0.46f},  {0.3f, 0.56f},   {0.24f, 0.7f},   {0.15f, 0.78f},
                            {0.15f, 0.83f},  {0.21f, 0.88f},  {0.21f, 0.92f},  {0.1f, 0.95f},   {0.f, 0.97f}};

    // A ball on a little foot: the finial of a gate post.
    void ballFaces(const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float RADIUS = 0.3f, MIDDLE = 0.53f;
        box(b, vec3(0.34f, 0, 0.34f), vec3(0.66f, 0.08f, 0.66f), ALL, faces);
        std::vector<Ring> rings = {{0.1f, 0.08f}, {0.07f, 0.15f}, {0.07f, 0.22f}};
        for (int i = 1; i <= 8; i++) {
            const float angle = (-90.f + 22.5f * static_cast<float>(i)) * TAU / 360.f;
            rings.push_back({i == 8 ? 0.f : RADIUS * std::cos(angle), MIDDLE + RADIUS * std::sin(angle)});
        }
        lathe(b, 0.5f, 0.5f, rings.data(), static_cast<int>(rings.size()), 12, faces);
    }

    // The piece of an obelisk in its cell: `under` cells of its pile are below it (World/Shapes.hpp).
    void obeliskFaces(const BlockInfo &b, int under, int whole, std::vector<Face> &faces) {
        const float base = static_cast<float>(under), neck = static_cast<float>(whole) - 0.5f;
        // From a height of the pile to another, both in this cell: four sides that lean in.
        const auto sides = [&](float from, float to) {
            const float w0 = obeliskHalf(from, whole), w1 = obeliskHalf(to, whole), y0 = from - base, y1 = to - base, lean = w0 - w1;
            const float c = 0.5f;
            flat(b, vec3(to - from, lean, 0), {vec3(c + w0, y0, c - w0), vec3(c + w0, y0, c + w0), vec3(c + w1, y1, c + w1), vec3(c + w1, y1, c - w1)}, faces);
            flat(b, vec3(from - to, lean, 0), {vec3(c - w0, y0, c - w0), vec3(c - w0, y0, c + w0), vec3(c - w1, y1, c + w1), vec3(c - w1, y1, c - w1)}, faces);
            flat(b, vec3(0, lean, to - from), {vec3(c - w0, y0, c + w0), vec3(c + w0, y0, c + w0), vec3(c + w1, y1, c + w1), vec3(c - w1, y1, c + w1)}, faces);
            flat(b, vec3(0, lean, from - to), {vec3(c - w0, y0, c - w0), vec3(c + w0, y0, c - w0), vec3(c + w1, y1, c - w1), vec3(c - w1, y1, c - w1)}, faces);
        };
        if (base + 1.f <= neck) {
            sides(base, base + 1.f);
        } else {
            sides(base, neck);
            sides(neck, static_cast<float>(whole));
        }
        if (under == 0) {
            const float w = obeliskHalf(0.f, whole);
            flat(b, vec3(0, -1, 0), {vec3(0.5f - w, 0, 0.5f - w), vec3(0.5f + w, 0, 0.5f - w), vec3(0.5f + w, 0, 0.5f + w), vec3(0.5f - w, 0, 0.5f + w)}, faces);
        }
    }

    // A bracket in the cell facing north (the wall at +Z): a slab on its side whose underside
    // sweeps from the foot of the wall out to a nose under the shelf it carries.
    void bracketFaces(const BlockInfo &b, std::vector<Face> &faces) {
        constexpr float REACH = 0.78f, FOOT = 0.08f, NOSE = 0.84f;
        constexpr int STEPS = 7;
        // Drawn along X from the wall (x = 0) to the nose, then turned to stand out of the wall.
        std::vector<float> xs, under, top;
        for (int i = 0; i <= STEPS; i++) {
            const float t = static_cast<float>(i) / STEPS;
            xs.push_back(REACH * t);
            under.push_back(FOOT + (NOSE - FOOT) * std::pow(t, 1.7f));
            top.push_back(1.f);
        }
        std::vector<Face> drawn;
        slice(b, xs, under, top, 0.36f, 0.64f, SLICE_ALL, true, false, drawn);
        for (Face f : drawn) {
            for (int i = 0; i < f.count; i++) {
                f.p[i] = turn(f.p[i], 3);
                f.n[i] = turnNormal(f.n[i], 3);
            }
            f.normal = turnNormal(f.normal, 3);
            if (!f.smooth) {
                for (int i = 0; i < f.count; i++) { f.st[i] = lie(f.p[i], f.normal); }
            }
            if (f.count == 3) {
                f.p[3] = f.p[2];
                f.st[3] = f.st[2];
                f.n[3] = f.n[2];
            }
            faces.push_back(f);
        }
    }

} // namespace

void cellFaces(const Around &around, const Cell &cell, std::vector<Face> &faces, uint32_t jitter) {
    const BlockInfo &b = Blocks::info(cell.kind);
    const Shape shape = cell.shape();
    int turns = static_cast<int>(cell.facing());
    // Flip (upside down) mirrors the height and the winding; the facing turns the rest.
    bool flip = cell.flipped() && Blocks::shape(shape).flips;
    uint8_t tiles[6];
    materialTiles(b, tiles);
    const Pass pass = b.pass;
    // A figure of many cells: the piece of it in this cell, or — a cell its figure does not
    // reach — a plain block (World/Figures.hpp).
    if (Blocks::shape(shape).figure != FigureKind::None) {
        if (!figureFaces(around, cell, faces)) { boxFaces(vec3(0), vec3(1), tiles, true, pass, 0, faces); }
        return;
    }
    if (facadeFaces(around, cell, faces)) { return; }
    // A stair and a roof take the form their neighbours give them.
    const StairForm form = stairFormOf(cell, [&](ivec3 offset) { return around(offset); });
    std::vector<Face> canonical;
    switch (shape) {
        case Shape::Cube: boxFaces(vec3(0), vec3(1), tiles, true, pass, 0, canonical); break;
        case Shape::Slab: boxFaces(vec3(0), vec3(1, 0.5f, 1), tiles, true, pass, 0, canonical); break;
        case Shape::Stair:
            // The low half, and what of the upper half the form leaves high (World/Shapes.hpp).
            boxFaces(vec3(0), vec3(1, 0.5f, 1), tiles, true, pass, 0, canonical);
            switch (form) {
                case StairForm::Straight: boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical); break;
                case StairForm::OuterLeft: boxFaces(vec3(0.5f, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical); break;
                case StairForm::OuterRight: boxFaces(vec3(0, 0.5f, 0.5f), vec3(0.5f, 1, 1), tiles, true, pass, 0, canonical); break;
                case StairForm::InnerLeft:
                    boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical);
                    boxFaces(vec3(0.5f, 0.5f, 0), vec3(1, 1, 0.5f), tiles, true, pass, 0, canonical);
                    break;
                case StairForm::InnerRight:
                    boxFaces(vec3(0, 0.5f, 0.5f), vec3(1, 1, 1), tiles, true, pass, 0, canonical);
                    boxFaces(vec3(0, 0.5f, 0), vec3(0.5f, 1, 0.5f), tiles, true, pass, 0, canonical);
                    break;
            }
            break;
        case Shape::Slope: slopeFaces(b, form, canonical); break;
        case Shape::Corner: slopeFaces(b, StairForm::OuterRight, canonical); break;
        case Shape::Panel: {
            // A thin wall joins its neighbours like a fence, at its full height, in the
            // directions of the world (World/Shapes.hpp). With no world around it — the
            // picture of the shape on a button — it is a piece of a row.
            std::vector<Box> boxes;
            wallBoxes(!around.alone() ? wallJoinsOf([&](ivec3 offset) { return around(offset); }) : WallJoin::ROW, boxes);
            for (const Box &box : boxes) { boxFaces(box.min, box.max, tiles, true, pass, 0, faces); }
            break;
        }
        case Shape::Cornice: {
            // The steps of the molding (World/Shapes.hpp), and the row of teeth on the third:
            // four to a cell, so cells in a row make one even row of them. Around a corner
            // the teeth close into a plain step.
            std::vector<Box> boxes;
            for (const CorniceBand &band : CORNICE_BANDS) { bandBoxes(form, band, boxes); }
            if (form == StairForm::Straight) {
                for (int i = 0; i < 4; i++) {
                    const float x = 0.0625f + 0.25f * static_cast<float>(i);
                    boxes.push_back({vec3(x, CORNICE_TEETH.y0, 1.f - CORNICE_TEETH.depth),
                                     vec3(x + 0.125f, CORNICE_TEETH.y1, 1.f - CORNICE_BANDS[2].depth)});
                }
            } else {
                bandBoxes(form, {CORNICE_TEETH.y0, CORNICE_TEETH.y1, (CORNICE_TEETH.depth + CORNICE_BANDS[2].depth) * 0.5f}, boxes);
            }
            for (const Box &box : boxes) { boxFaces(box.min, box.max, tiles, true, pass, 0, canonical); }
            break;
        }
        case Shape::Column:
        case Shape::ColumnDoric:
        case Shape::ColumnIonic:
        case Shape::ColumnCorinthian:
        case Shape::ColumnBulb:
            // The shaft; where the column stands on something that is not this column it has its
            // foot, where nothing of it is over it — its capital. One cell alone, and the picture
            // of the shape, has both. The scrolls of an Ionic capital look where the cell faces.
            columnFaces(b, shape, !stackedOn(cell, around, -1), !stackedOn(cell, around, 1), canonical);
            if (cell.engaged()) {
                // A half column: its upright lies in the wall behind the cell (at +Z in the cell
                // facing north), and what of it is in the cell stands out of the wall.
                for (Face &f : canonical) {
                    for (int i = 0; i < 4; i++) { f.p[i].z += 0.5f; }
                }
                trim(canonical, 0, 2, 1.f, true);
            }
            break;
        case Shape::Pier: {
            // A square pillar: a plinth where it begins, an impost — the slab an arch springs
            // from — where it ends.
            const bool base = !stackedOn(cell, around, -1), capital = !stackedOn(cell, around, 1);
            box(b, vec3(0.19f, base ? 0.14f : 0.f, 0.19f), vec3(0.81f, capital ? 0.86f : 1.f, 0.81f), AROUND, faces);
            if (base) {
                box(b, vec3(0.10f, 0, 0.10f), vec3(0.90f, 0.08f, 0.90f), ALL, faces);
                box(b, vec3(0.14f, 0.08f, 0.14f), vec3(0.86f, 0.14f, 0.86f), AROUND | PY, faces);
            }
            if (capital) {
                box(b, vec3(0.14f, 0.86f, 0.14f), vec3(0.86f, 0.91f, 0.86f), AROUND | NY, faces);
                box(b, vec3(0.08f, 0.91f, 0.08f), vec3(0.92f, 1, 0.92f), ALL, faces);
            }
            break;
        }
        case Shape::Pilaster: {
            // A flat column that stands out of the wall behind it (at +Z in the cell facing north).
            const bool base = !stackedOn(cell, around, -1), capital = !stackedOn(cell, around, 1);
            box(b, vec3(0.20f, base ? 0.15f : 0.f, 0.80f), vec3(0.80f, capital ? 0.85f : 1.f, 1), AROUND, canonical);
            if (base) {
                box(b, vec3(0.13f, 0, 0.73f), vec3(0.87f, 0.09f, 1), ALL, canonical);
                box(b, vec3(0.17f, 0.09f, 0.77f), vec3(0.83f, 0.15f, 1), ALL & ~NY, canonical);
            }
            if (capital) {
                box(b, vec3(0.17f, 0.85f, 0.77f), vec3(0.83f, 0.91f, 1), ALL & ~PY, canonical);
                box(b, vec3(0.11f, 0.91f, 0.71f), vec3(0.89f, 1, 1), ALL, canonical);
            }
            break;
        }
        case Shape::Pedestal: {
            // A die between a plinth and a cap; stacked, the die goes on through the cells.
            const bool base = !stackedOn(cell, around, -1), capital = !stackedOn(cell, around, 1);
            std::vector<Band> bands;
            if (base) {
                bands.push_back({0.f, 0.14f, 0.f});
                bands.push_back({0.14f, 0.20f, 0.04f});
            }
            bands.push_back({base ? 0.20f : 0.f, capital ? 0.80f : 1.f, 0.09f});
            if (capital) {
                bands.push_back({0.80f, 0.86f, 0.04f});
                bands.push_back({0.86f, 1.f, 0.f});
            }
            banded(b, bands.data(), static_cast<int>(bands.size()), dressedJoinsOf(cell, around), faces);
            break;
        }
        case Shape::Architrave: banded(b, ARCHITRAVE, 4, dressedJoinsOf(cell, around), faces); break;
        case Shape::Frieze: {
            // The band, and on each free side a triglyph: three bars from the foot to the molding on top.
            const uint8_t joins = dressedJoinsOf(cell, around);
            banded(b, FRIEZE, 2, joins, faces);
            const float out = 0.03f, in = FRIEZE[0].inset, top = FRIEZE[0].y1, wide = 0.09f;
            for (float u : {0.30f, 0.455f, 0.61f}) {
                if ((joins & WallJoin::NORTH) == 0) { box(b, vec3(u, 0, out), vec3(u + wide, top, in), NZ | PX | NX | NY, faces); }
                if ((joins & WallJoin::SOUTH) == 0) { box(b, vec3(u, 0, 1.f - in), vec3(u + wide, top, 1.f - out), PZ | PX | NX | NY, faces); }
                if ((joins & WallJoin::WEST) == 0) { box(b, vec3(out, 0, u), vec3(in, top, u + wide), NX | PZ | NZ | NY, faces); }
                if ((joins & WallJoin::EAST) == 0) { box(b, vec3(1.f - in, 0, u), vec3(1.f - out, top, u + wide), PX | PZ | NZ | NY, faces); }
            }
            break;
        }
        case Shape::Rustic: rusticFaces(b, dressedJoinsOf(cell, around), faces); break;
        case Shape::Belt: {
            // A run that stops shows its section: where the cell beside it does not carry it on.
            const auto goesOn = [&](float side) {
                const Cell n = around(ivec3(glm::round(turnNormal(vec3(side, 0, 0), turns))));
                return !n.isAir() && (n.shape() == Shape::Belt || n.shape() == Shape::Cornice) && n.flipped() == cell.flipped();
            };
            molding(b, form, BELT, static_cast<int>(std::size(BELT)), !goesOn(-1.f), !goesOn(1.f), canonical);
            break;
        }
        case Shape::Bracket: bracketFaces(b, canonical); break;
        case Shape::Urn: lathe(b, 0.5f, 0.5f, URN, static_cast<int>(std::size(URN)), 12, faces); break;
        case Shape::Ball: ballFaces(b, faces); break;
        case Shape::Obelisk: {
            int under = 0, whole = 1;
            pileOf(cell, around, under, whole);
            obeliskFaces(b, under, whole, faces);
            break;
        }
        case Shape::Balustrade: {
            // A rail above, a rail below and little pillars between them, toward every
            // neighbour a rail can end at — in the directions of the world, like a fence. A
            // row passes through a cell; where it ends, turns or meets another, a post stands.
            const uint8_t joins = !around.alone() ? railJoinsOf([&](ivec3 offset) { return around(offset); }) : WallJoin::ROW;
            if (!railPasses(joins)) { boxFaces(vec3(0.3125f, 0, 0.3125f), vec3(0.6875f, 1, 0.6875f), tiles, true, pass, 0, faces); }
            for (int side = 0; side < 4; side++) {
                if ((joins & (1 << side)) == 0) { continue; }
                // A place of the arm: `along` from the side of the cell (0) to its middle
                // (0.5), `across` from the middle line of the rail.
                const auto place = [&](float along, float across, float y) {
                    switch (side) {
                        case 0: return vec3(0.5f + across, y, along);
                        case 1: return vec3(1.f - along, y, 0.5f + across);
                        case 2: return vec3(0.5f + across, y, 1.f - along);
                        default: return vec3(along, y, 0.5f + across);
                    }
                };
                const auto box = [&](float along0, float along1, float half, float y0, float y1, bool ends) {
                    const vec3 a = place(along0, -half, y0), c = place(along1, half, y1);
                    if (ends) {
                        boxFaces(glm::min(a, c), glm::max(a, c), tiles, true, pass, 0, faces);
                    } else {
                        sideFaces(glm::min(a, c), glm::max(a, c), tiles, pass, faces);
                    }
                };
                box(0.f, 0.5f, 0.11f, 0.86f, 1.f, true);  // the rail a hand lies on
                box(0.f, 0.5f, 0.10f, 0.f, 0.1f, true);   // the one the pillars stand on
                for (float along : {0.125f, 0.375f}) {
                    box(along - 0.035f, along + 0.035f, 0.035f, 0.1f, 0.86f, false);
                    box(along - 0.065f, along + 0.065f, 0.065f, 0.2f, 0.46f, true); // the belly of a pillar
                }
            }
            break;
        }
        case Shape::Lattice: {
            // A grid of slats toward every neighbour a thin wall would join — in the directions
            // of the world (World/Shapes.hpp): slats across at four heights and upright ones
            // inside them, a quarter of a cell apart, so the grid goes on evenly into the
            // cells beside it and over it. Where a row ends, turns or meets another, a thin
            // post stands. An end of a slat is drawn only where nothing of a lattice goes on.
            const auto lattice = [&](ivec3 offset) {
                const Cell n = around(offset);
                return !around.alone() && !n.isAir() && n.shape() == Shape::Lattice;
            };
            // A bar: a box, with its two ends across `axis` only when asked for.
            const auto bar = [&](vec3 a, vec3 c, int axis, bool lowEnd, bool highEnd) {
                std::vector<Face> box;
                boxFaces(glm::min(a, c), glm::max(a, c), tiles, true, pass, 0, box);
                for (int i = 0; i < 6; i++) {
                    if ((i == axis * 2 && !highEnd) || (i == axis * 2 + 1 && !lowEnd)) { continue; }
                    faces.push_back(box[static_cast<size_t>(i)]);
                }
            };
            const uint8_t joins = !around.alone() ? latticeJoinsOf(cell, [&](ivec3 offset) { return around(offset); }) : WallJoin::ROW;
            const bool below = lattice(ivec3(0, -1, 0)), above = lattice(ivec3(0, 1, 0));
            const float s = LATTICE_SLAT, u = LATTICE_UPRIGHT;
            if (!railPasses(joins)) { bar(vec3(0.5f - s, 0, 0.5f - s), vec3(0.5f + s, 1, 0.5f + s), 1, !below, !above); }
            for (int side = 0; side < 4; side++) {
                if ((joins & (1 << side)) == 0) { continue; }
                // A place of the arm: `along` from the side of the cell (0) to its middle
                // (0.5), `across` from the middle line of the lattice.
                const auto place = [&](float along, float across, float y) {
                    switch (side) {
                        case 0: return vec3(0.5f + across, y, along);
                        case 1: return vec3(1.f - along, y, 0.5f + across);
                        case 2: return vec3(0.5f + across, y, 1.f - along);
                        default: return vec3(along, y, 0.5f + across);
                    }
                };
                const int run = (side & 1) != 0 ? 0 : 2; // the axis the arm runs along
                for (float y : {0.125f, 0.375f, 0.625f, 0.875f}) { bar(place(0.f, -s, y - s), place(0.5f, s, y + s), run, false, false); }
                for (float along : {0.125f, 0.375f}) { bar(place(along - u, -u, 0.f), place(along + u, u, 1.f), 1, !below, !above); }
            }
            break;
        }
        case Shape::Post: boxFaces(vec3(0.3125f, 0, 0.3125f), vec3(0.6875f, 1, 0.6875f), tiles, true, pass, 0, canonical); break;
        case Shape::Beam: boxFaces(vec3(0.3125f, 0.3125f, 0), vec3(0.6875f, 0.6875f, 1), tiles, true, pass, 0, canonical); break;
        case Shape::Carpet: boxFaces(vec3(0), vec3(1, 0.0625f, 1), tiles, true, pass, 0, canonical); break;
        case Shape::Fence: {
            boxFaces(vec3(0.375f, 0, 0.375f), vec3(0.625f, 1, 0.625f), tiles, true, pass, 0, canonical);
            // Rails to the neighbours, in world directions: the fence does not turn.
            const ivec3 dirs[4] = {ivec3(0, 0, -1), ivec3(1, 0, 0), ivec3(0, 0, 1), ivec3(-1, 0, 0)};
            for (int d = 0; d < 4; d++) {
                if (!joinsRail(around(dirs[d]), d)) { continue; } // what a rail ends at, a fence does too
                for (float y : {0.3f, 0.7f}) {
                    vec3 mn(0.4375f, y, 0.f), mx(0.5625f, y + 0.15f, 0.375f);
                    if (d == 1) { mn = vec3(0.625f, y, 0.4375f), mx = vec3(1.f, y + 0.15f, 0.5625f); }
                    if (d == 2) { mn = vec3(0.4375f, y, 0.625f), mx = vec3(0.5625f, y + 0.15f, 1.f); }
                    if (d == 3) { mn = vec3(0.f, y, 0.4375f), mx = vec3(0.375f, y + 0.15f, 0.5625f); }
                    boxFaces(mn, mx, tiles, true, pass, 0, faces);
                }
            }
            break;
        }
        case Shape::Cross: plantFaces(b, jitter, faces); return;
        case Shape::Model: return; // a model is not faces of the atlas: Builder::model
        default: break;
    }
    for (Face f : canonical) {
        if (flip) {
            for (int i = 0; i < f.count; i++) {
                f.p[i].y = 1.f - f.p[i].y;
                f.n[i].y = -f.n[i].y;
            }
            f.normal.y = -f.normal.y;
            if (f.count == 4) {
                std::swap(f.p[1], f.p[3]);
                std::swap(f.st[1], f.st[3]);
                std::swap(f.n[1], f.n[3]);
            } else {
                std::swap(f.p[1], f.p[2]);
                std::swap(f.st[1], f.st[2]);
                std::swap(f.n[1], f.n[2]);
            }
        }
        if (shape != Shape::Fence) {
            for (int i = 0; i < f.count; i++) {
                f.p[i] = turn(f.p[i], turns);
                f.n[i] = turnNormal(f.n[i], turns);
            }
            f.normal = turnNormal(f.normal, turns);
        }
        if (f.count == 3) {
            f.p[3] = f.p[2];
            f.n[3] = f.n[2];
        }
        faces.push_back(f);
    }
}

} // namespace nl
