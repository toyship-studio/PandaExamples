#pragma once

#include "World/Figures.hpp"
#include "World/ShapeFaces.hpp"

#include <glm/glm.hpp>

#include <algorithm>
#include <cmath>
#include <initializer_list>
#include <vector>

// What the shapes are drawn with: flat faces, boxes, surfaces turned around an upright, moldings,
// slices between two lines, pieces of a large body cut to their cell. Everything is in the space
// of a cell (0..1), a face being what World/ShapeFaces.hpp says.
namespace nl::kit {

inline constexpr float TAU = 6.2831853f;

void materialTiles(const BlockInfo &b, uint8_t tiles[6]);
// Where a point of a face lies on its tile: by its place in the cell, seen along the normal — the
// tile goes on from cell to cell, as on the faces of a box.
glm::vec2 lie(glm::vec3 p, glm::vec3 n);
uint8_t tileToward(const BlockInfo &b, glm::vec3 n);

// A flat face of three or four corners, given in any winding: it is wound for its outward normal.
// Corners that fall together are dropped — a quad that ends in a point is a triangle, one without
// an area is nothing. false — nothing was added.
bool flat(const BlockInfo &b, glm::vec3 normal, const glm::vec3 *corners, int count, std::vector<Face> &faces);
bool flat(const BlockInfo &b, glm::vec3 normal, std::initializer_list<glm::vec3> corners, std::vector<Face> &faces);
// The normals of the corners of the face added last: a round surface. They are given for the
// corners in the order `flat` got them and found by where the corners are.
void smoothLast(std::vector<Face> &faces, const glm::vec3 *corners, const glm::vec3 *normals, int count);

// The faces of a box that `sides` names: bits 1 +X, 2 −X, 4 +Y, 8 −Y, 16 +Z, 32 −Z.
inline constexpr int PX = 1, NX = 2, PY = 4, NY = 8, PZ = 16, NZ = 32, AROUND = PX | NX | PZ | NZ, ALL = 63;
void box(const BlockInfo &b, glm::vec3 mn, glm::vec3 mx, int sides, std::vector<Face> &faces);

// A ring of the surface a line makes when it is turned around an upright: how far from the
// upright, at what height.
struct Ring {
    float radius, y;
    float cut = 0.f; // every other corner around lies this share of the radius deeper: a groove, the gap between two leaves
};
// The surface the rings make around the upright through (cx, cz), from the first to the last: the
// shaft of a column, the rolls of its base, the bell of its capital. A ring of no radius closes
// an end. Where a ring is cut the faces keep their own normals — the light breaks on the edges of
// the grooves —, elsewhere it runs smoothly around. `turn` turns the corners around the upright,
// in corners.
void lathe(const BlockInfo &b, float cx, float cz, const Ring *rings, int count, int sides, std::vector<Face> &faces, float turn = 0.5f);
// A roll that lies along Z between z0 and z1, with its two round ends: a scroll of an Ionic capital.
void roll(const BlockInfo &b, float cx, float cy, float radius, float z0, float z1, int sides, std::vector<Face> &faces);

// A point of the outline of a molding: at this height it stands this far out of the wall behind
// it. The outline goes from the foot of the wall up; what is solid is between it and the wall.
struct Outline {
    float y, depth;
};
// A molding along a wall, in the cell facing north (the wall at +Z, the left of one who looks at
// it from the front at +X), in the form its neighbours give it — the one of a stair in its place:
// around an outer corner the two runs meet on the diagonal of the cell, in an inner one too.
// `ends` — a run that stops here shows its section.
void molding(const BlockInfo &b, StairForm form, const Outline *outline, int count, bool endWest, bool endEast, std::vector<Face> &faces);

// The outline of a belt (Shape::Belt, Shape::RoundBelt): a fillet, a roll, a fillet — a quarter
// of a cell high and as deep (World/Shapes.hpp, BELT_HEIGHT, BELT_DEPTH).
inline constexpr Outline BELT[] = {{0.f, 0.f},     {0.f, 0.16f},   {0.06f, 0.16f}, {0.08f, 0.22f}, {0.125f, 0.25f},
                                   {0.17f, 0.22f}, {0.19f, 0.14f}, {0.25f, 0.14f}, {0.25f, 0.f}};

// A band of a dressed block: between two heights it lies this far inside the sides of the cell
// that are free.
struct Band {
    float y0, y1, inset;
};
// A dressed block as bands one on another, in the directions of the world: on a side that is
// joined (WallJoin) a band reaches the side of the cell and has no face there.
void banded(const BlockInfo &b, const Band *bands, int count, uint8_t joins, std::vector<Face> &faces);

// What of the cell lies between two lines that cross it from its west side to its east one —
// `lower` and `upper`, the heights at the same points `xs` —, from z0 to z1 through it: a piece
// of an arch (between its curve and the top of the cell), of a gable (between the floor and its
// slope). `which` names what is drawn of it; a round line is lit smoothly along itself, but for
// the place `corner` (an x), where it has a point.
inline constexpr int SLICE_FRONT = 1, SLICE_BACK = 2, SLICE_UPPER = 4, SLICE_LOWER = 8, SLICE_WEST = 16, SLICE_EAST = 32, SLICE_ALL = 63;
void slice(const BlockInfo &b, const std::vector<float> &xs, const std::vector<float> &lower, const std::vector<float> &upper, float z0, float z1,
           int which, bool roundLower, bool roundUpper, std::vector<Face> &faces, float corner = -1.f);

// ---- pieces of a body that is larger than a cell

// A flat or a bent piece of a surface: its corners in order, each with its normal and its place
// on the tile.
struct Poly {
    static constexpr int MAX = 12;
    int count = 0;
    glm::vec3 p[MAX];
    glm::vec3 n[MAX];
    glm::vec2 st[MAX];
    void add(glm::vec3 point, glm::vec3 normal = glm::vec3(0.f), glm::vec2 tile = glm::vec2(0.f)) {
        if (count == MAX) { return; }
        p[count] = point;
        n[count] = normal;
        st[count] = tile;
        count++;
    }
};
// What of the piece lies on one side of the plane across `axis` at `at`: below it or above.
void cut(Poly &poly, int axis, float at, bool below);
// What of it lies in the cell; false — nothing.
bool cutToCell(Poly &poly);
// The piece as faces that look along `normal`. `smooth` — lit by the normals of its corners;
// `lies` — the tile lies on it by where its corners are in the cell (kit::lie), else by the places
// its corners carry. `tile` < 0 — the tile of the material toward the normal.
void put(const BlockInfo &b, const Poly &poly, glm::vec3 normal, bool smooth, bool lies, std::vector<Face> &faces, int tile = -1);

// A point of an outline that is turned around the upright of a wheel: this far from the upright,
// at this height (in the cell: the upright and the outline are mostly outside it); where the
// surface looks there, in the plane of the outline — away from the upright, up —; and where the
// point lies on the tile, down the outline.
struct Turned {
    float r, y;
    glm::vec2 n;
    float v;
};
// The piece of the surface the line from `a` to `c` makes around the upright that falls into the
// cell. The tile goes around with the wheel, a whole number of times. The surface is flat pieces:
// one that looks away from the upright lies inside its circle, one that looks to it outside — on
// the side of the body either way, so no piece falls into a cell the body does not reach.
void revolve(const BlockInfo &b, const Wheel &wheel, const Turned &a, const Turned &c, bool smooth, std::vector<Face> &faces);
// The flat ring between two distances from the upright at a height, looking up or down: what of
// it falls into the cell. `wide0`, `wide1` — that edge of it meets a surface that looks to the
// upright (revolve): its corners lie outside its circle, as those of that surface do.
void washer(const BlockInfo &b, const Wheel &wheel, float r0, float r1, float y, bool up, std::vector<Face> &faces, bool wide0 = false,
            bool wide1 = false);
// The steps of the wheel that can reach into the cell: from `first` up to, not with, `last`.
bool wheelSector(const Wheel &wheel, int &first, int &last);

// What a side of the cell cuts out of a body around an upright: `extent(distance, low, high)`
// gives the heights the body takes at a distance from the upright, false where it is not. `side`
// is a Facing: 0 north (z = 0), 1 east (x = 1), 2 south (z = 1), 3 west (x = 0). `marks` are the
// distances at which the body begins and ends: the cut is exact there.
template<typename Extent>
void section(const BlockInfo &b, const Wheel &wheel, int side, Extent &&extent, std::initializer_list<float> marks, std::vector<Face> &faces) {
    const bool alongX = side == 0 || side == 2;
    const float fixed = side == 1 || side == 2 ? 1.f : 0.f;
    const glm::vec3 normal = side == 0 ? glm::vec3(0, 0, -1) : side == 1 ? glm::vec3(1, 0, 0) : side == 2 ? glm::vec3(0, 0, 1) : glm::vec3(-1, 0, 0);
    const auto place = [&](float t) { return alongX ? glm::vec2(t, fixed) : glm::vec2(fixed, t); };
    constexpr int STEPS = 8;
    std::vector<float> ts;
    for (int i = 0; i <= STEPS; i++) { ts.push_back(static_cast<float>(i) / STEPS); }
    if (!wheel.faceted) {
        const float across = (alongX ? wheel.middle.y : wheel.middle.x) - fixed, foot = alongX ? wheel.middle.x : wheel.middle.y;
        for (float mark : marks) {
            if (mark <= std::abs(across)) { continue; }
            const float reach = std::sqrt(mark * mark - across * across);
            for (float t : {foot - reach, foot + reach}) {
                if (t > 1e-3f && t < 1.f - 1e-3f) { ts.push_back(t); }
            }
        }
        std::sort(ts.begin(), ts.end());
    }
    for (size_t i = 0; i + 1 < ts.size(); i++) {
        const float ta = ts[i], tb = ts[i + 1];
        if (tb - ta < 1e-4f) { continue; }
        const float inset = std::min(1e-3f, (tb - ta) * 0.25f);
        float la = 0.f, ha = 0.f, lb = 0.f, hb = 0.f;
        const bool inA = extent(wheelDistance(wheel, place(ta + inset)), la, ha), inB = extent(wheelDistance(wheel, place(tb - inset)), lb, hb);
        if (!inA && !inB) { continue; }
        if (inA != inB) {
            // The body ends between the two: all of the piece, or none, by its middle.
            float lm = 0.f, hm = 0.f;
            if (!extent(wheelDistance(wheel, place((ta + tb) * 0.5f)), lm, hm)) { continue; }
            if (!inA) {
                la = lb;
                ha = hb;
            } else {
                lb = la;
                hb = ha;
            }
        }
        const glm::vec2 a = place(ta), c = place(tb);
        flat(b, normal, {glm::vec3(a.x, la, a.y), glm::vec3(c.x, lb, c.y), glm::vec3(c.x, hb, c.y), glm::vec3(a.x, ha, a.y)}, faces);
    }
}

// A side of a block as fields at different depths. `side`: 0 north, 1 east, 2 south, 3 west, 4
// the top, 5 the bottom. The side is cut into fields by `us` — from the left of one who looks at
// it; of the top and the bottom, along +X — and `vs` — from below; of the top and the bottom,
// along +Z —; depth[v * (nu − 1) + u] is how far inside the cell the field lies. The steps
// between the fields are drawn.
void relief(const BlockInfo &b, int side, const float *us, int nu, const float *vs, int nv, const float *depth, std::vector<Face> &faces);
// The point of a side at a place of it and a depth, and the cell that lies next to the side
// toward more u, toward more v: how relief counts.
glm::vec3 reliefPoint(int side, float u, float v, float depth);
glm::ivec3 reliefStep(int side, bool alongV);

// The faces from `from` on, as the cell stands: upside down, turned (World/ShapeFaces.hpp, turn).
void settle(std::vector<Face> &faces, size_t from, int turns, bool flip);
// Of the faces from `from` on, drops those that lie in the side of the cell where `axis` is
// `plane` (0 or 1): a side behind which the body goes on.
void dropOn(std::vector<Face> &faces, size_t from, int axis, float plane);
// Of the faces from `from` on, keeps what lies below — or above — the plane across `axis` at `at`.
void trim(std::vector<Face> &faces, size_t from, int axis, float at, bool below);

} // namespace nl::kit
