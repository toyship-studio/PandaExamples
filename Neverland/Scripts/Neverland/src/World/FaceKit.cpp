#include "World/FaceKit.hpp"

#include <algorithm>
#include <cmath>

namespace nl::kit {

using glm::ivec3;
using glm::vec2;
using glm::vec3;

void materialTiles(const BlockInfo &b, uint8_t tiles[6]) {
    tiles[0] = tiles[1] = tiles[4] = tiles[5] = b.side;
    tiles[2] = b.top;
    tiles[3] = b.bottom;
}


// Where a point of a face lies on its tile: by its place in the cell, seen along the normal —
// the tile goes on from cell to cell, as on the faces of a box.
vec2 lie(vec3 p, vec3 n) {
    const vec3 a = glm::abs(n);
    if (a.y >= a.x && a.y >= a.z) { return n.y > 0 ? vec2(p.x, p.z) : vec2(p.x, 1.f - p.z); }
    if (a.x >= a.z) { return n.x > 0 ? vec2(1.f - p.z, 1.f - p.y) : vec2(p.z, 1.f - p.y); }
    return n.z > 0 ? vec2(p.x, 1.f - p.y) : vec2(1.f - p.x, 1.f - p.y);
}

uint8_t tileToward(const BlockInfo &b, vec3 n) {
    return n.y > 0.7f ? b.top : n.y < -0.7f ? b.bottom : b.side;
}

// A flat face of three or four corners, given in any winding: it is wound for its outward
// normal. Corners that fall together are dropped — a quad that ends in a point is a triangle,
// one without an area is nothing. false — nothing was added.
bool flat(const BlockInfo &b, vec3 normal, const vec3 *corners, int count, std::vector<Face> &faces) {
    Face f{};
    f.count = 0;
    for (int i = 0; i < count; i++) {
        const vec3 p = corners[i];
        const bool same = (f.count > 0 && glm::distance(f.p[f.count - 1], p) < 1e-4f) ||
                          (i == count - 1 && f.count > 0 && glm::distance(f.p[0], p) < 1e-4f);
        if (!same) { f.p[f.count++] = p; }
    }
    if (f.count < 3) { return false; }
    vec3 around(0.f);
    for (int i = 0; i < f.count; i++) { around += glm::cross(f.p[i] - f.p[0], f.p[(i + 1) % f.count] - f.p[0]); }
    if (glm::length(around) < 1e-6f) { return false; }
    if (glm::dot(around, normal) < 0.f) { std::swap(f.p[1], f.p[f.count - 1]); }
    f.normal = glm::normalize(normal);
    f.tile = tileToward(b, f.normal);
    f.paint = true;
    f.pass = b.pass;
    f.half = 0;
    for (int i = 0; i < f.count; i++) { f.st[i] = lie(f.p[i], f.normal); }
    if (f.count == 3) {
        f.p[3] = f.p[2];
        f.st[3] = f.st[2];
    }
    faces.push_back(f);
    return true;
}
bool flat(const BlockInfo &b, vec3 normal, std::initializer_list<vec3> corners, std::vector<Face> &faces) {
    return flat(b, normal, corners.begin(), static_cast<int>(corners.size()), faces);
}

// The normals of the corners of the face added last: a round surface. They are given for the
// corners in the order `flat` got them and found by where the corners are.
void smoothLast(std::vector<Face> &faces, const vec3 *corners, const vec3 *normals, int count) {
    Face &f = faces.back();
    f.smooth = true;
    for (int i = 0; i < f.count; i++) {
        f.n[i] = f.normal;
        for (int k = 0; k < count; k++) {
            if (glm::distance(f.p[i], corners[k]) < 1e-4f && glm::length(normals[k]) > 1e-5f) {
                f.n[i] = glm::normalize(normals[k]);
                break;
            }
        }
    }
    if (f.count == 3) { f.n[3] = f.n[2]; }
}

void box(const BlockInfo &b, vec3 mn, vec3 mx, int sides, std::vector<Face> &faces) {
    uint8_t tiles[6];
    materialTiles(b, tiles);
    std::vector<Face> six;
    boxFaces(mn, mx, tiles, true, b.pass, 0, six);
    for (int i = 0; i < 6; i++) {
        if ((sides & (1 << i)) != 0) { faces.push_back(six[static_cast<size_t>(i)]); }
    }
}

// The surface the rings make around the upright through (cx, cz), from the first to the last:
// the shaft of a column, the rolls of its base, the bell of its capital. A ring of no radius
// closes an end. Where a ring is cut the faces keep their own normals — the light breaks on
// the edges of the grooves —, elsewhere it runs smoothly around. `turn` turns the corners
// around the upright, in corners.
void lathe(const BlockInfo &b, float cx, float cz, const Ring *rings, int count, int sides, std::vector<Face> &faces, float turn) {
    const auto angle = [&](int corner) { return (static_cast<float>(corner) + turn) * TAU / static_cast<float>(sides); };
    const auto point = [&](int corner, const Ring &ring) {
        const float r = ring.radius * ((corner & 1) != 0 ? 1.f - ring.cut : 1.f);
        const float a = angle(corner);
        return vec3(cx + r * std::cos(a), ring.y, cz + r * std::sin(a));
    };
    for (int k = 0; k + 1 < count; k++) {
        const Ring &low = rings[k], &high = rings[k + 1];
        const float dr = high.radius - low.radius, dy = high.y - low.y;
        if (std::abs(dr) < 1e-5f && std::abs(dy) < 1e-5f) { continue; }
        const bool cut = low.cut > 0.f || high.cut > 0.f;
        for (int i = 0; i < sides; i++) {
            const vec3 corners[4] = {point(i + 1, low), point(i, low), point(i, high), point(i + 1, high)};
            // Outward: away from the upright, and up where the surface narrows upward.
            const float middle = (angle(i) + angle(i + 1)) * 0.5f;
            const vec3 outward(std::cos(middle) * dy, -dr, std::sin(middle) * dy);
            vec3 normal = outward;
            if (cut) {
                normal = glm::cross(corners[1] - corners[0], corners[2] - corners[0]);
                if (glm::length(normal) < 1e-7f) { normal = glm::cross(corners[2] - corners[0], corners[3] - corners[0]); }
                if (glm::dot(normal, outward) < 0.f) { normal = -normal; }
            }
            if (!flat(b, normal, corners, 4, faces)) { continue; }
            Face &f = faces.back();
            if (std::abs(dy) > 1e-5f) {
                // The tile goes once around the upright.
                const float u0 = 1.f - static_cast<float>(i + 1) / static_cast<float>(sides), u1 = 1.f - static_cast<float>(i) / static_cast<float>(sides);
                for (int c = 0; c < f.count; c++) {
                    const bool first = glm::distance(f.p[c], corners[1]) < 1e-4f || glm::distance(f.p[c], corners[2]) < 1e-4f;
                    f.st[c] = vec2(first ? u1 : u0, 1.f - f.p[c].y);
                }
                if (f.count == 3) { f.st[3] = f.st[2]; }
                f.tile = b.side;
            }
            if (!cut) {
                const vec3 n0(std::cos(angle(i + 1)) * dy, -dr, std::sin(angle(i + 1)) * dy), n1(std::cos(angle(i)) * dy, -dr, std::sin(angle(i)) * dy);
                const vec3 normals[4] = {n0, n1, n1, n0};
                smoothLast(faces, corners, normals, 4);
            }
        }
    }
}

// A roll that lies along Z between z0 and z1, with its two round ends: a scroll of an Ionic capital.
void roll(const BlockInfo &b, float cx, float cy, float radius, float z0, float z1, int sides, std::vector<Face> &faces) {
    const auto angle = [&](int corner) { return (static_cast<float>(corner) + 0.5f) * TAU / static_cast<float>(sides); };
    const auto point = [&](int corner, float z) { return vec3(cx + radius * std::cos(angle(corner)), cy + radius * std::sin(angle(corner)), z); };
    for (int i = 0; i < sides; i++) {
        const vec3 corners[4] = {point(i, z0), point(i + 1, z0), point(i + 1, z1), point(i, z1)};
        const float middle = (angle(i) + angle(i + 1)) * 0.5f;
        if (flat(b, vec3(std::cos(middle), std::sin(middle), 0), corners, 4, faces)) {
            const vec3 n0(std::cos(angle(i)), std::sin(angle(i)), 0), n1(std::cos(angle(i + 1)), std::sin(angle(i + 1)), 0);
            const vec3 normals[4] = {n0, n1, n1, n0};
            smoothLast(faces, corners, normals, 4);
        }
        flat(b, vec3(0, 0, -1), {vec3(cx, cy, z0), point(i, z0), point(i + 1, z0)}, faces);
        flat(b, vec3(0, 0, 1), {vec3(cx, cy, z1), point(i, z1), point(i + 1, z1)}, faces);
    }
}

// A molding along a wall, in the cell facing north (the wall at +Z, the left of one who looks
// at it from the front at +X), in the form its neighbours give it — the one of a stair in its
// place: around an outer corner the two runs meet on the diagonal of the cell, in an inner one
// too. `ends` — a run that stops here shows its section.
void molding(const BlockInfo &b, StairForm form, const Outline *outline, int count, bool endWest, bool endEast, std::vector<Face> &faces) {
    const bool right = form == StairForm::OuterRight || form == StairForm::InnerRight;
    std::vector<Face> out;
    float lowest = 1.f, highest = 0.f;
    for (int k = 0; k + 1 < count; k++) {
        const float y0 = outline[k].y, y1 = outline[k + 1].y, d0 = outline[k].depth, d1 = outline[k + 1].depth;
        lowest = std::min({lowest, y0, y1});
        highest = std::max({highest, y0, y1});
        const float dy = y1 - y0, dd = d1 - d0;
        if (std::abs(dy) < 1e-5f && std::abs(dd) < 1e-5f) { continue; }
        // The face of this piece of the outline that looks north, and the one that looks west.
        const vec3 north(0, -dd, -dy), west(-dy, -dd, 0);
        const float a0 = 1.f - d0, a1 = 1.f - d1; // where the outline is, from the front of the cell
        switch (form) {
            case StairForm::Straight:
                flat(b, north, {vec3(1, y0, a0), vec3(0, y0, a0), vec3(0, y1, a1), vec3(1, y1, a1)}, out);
                if (endWest) { flat(b, vec3(-1, 0, 0), {vec3(0, y0, a0), vec3(0, y0, 1), vec3(0, y1, 1), vec3(0, y1, a1)}, out); }
                if (endEast) { flat(b, vec3(1, 0, 0), {vec3(1, y0, a0), vec3(1, y0, 1), vec3(1, y1, 1), vec3(1, y1, a1)}, out); }
                break;
            case StairForm::OuterLeft:
            case StairForm::OuterRight:
                // The corner of the two walls is behind the corner (1, 1) of the cell.
                flat(b, north, {vec3(1, y0, a0), vec3(a0, y0, a0), vec3(a1, y1, a1), vec3(1, y1, a1)}, out);
                flat(b, west, {vec3(a0, y0, a0), vec3(a0, y0, 1), vec3(a1, y1, 1), vec3(a1, y1, a1)}, out);
                break;
            case StairForm::InnerLeft:
            case StairForm::InnerRight:
                // One wall at +Z, the other at +X.
                flat(b, north, {vec3(a0, y0, a0), vec3(0, y0, a0), vec3(0, y1, a1), vec3(a1, y1, a1)}, out);
                flat(b, west, {vec3(a0, y0, 0), vec3(a0, y0, a0), vec3(a1, y1, a1), vec3(a1, y1, 0)}, out);
                break;
        }
    }
    // Its back, where no wall hides it.
    if (form == StairForm::Straight) { flat(b, vec3(0, 0, 1), {vec3(0, lowest, 1), vec3(1, lowest, 1), vec3(1, highest, 1), vec3(0, highest, 1)}, out); }
    if (form == StairForm::InnerLeft || form == StairForm::InnerRight) {
        flat(b, vec3(0, 0, 1), {vec3(0, lowest, 1), vec3(1, lowest, 1), vec3(1, highest, 1), vec3(0, highest, 1)}, out);
        flat(b, vec3(1, 0, 0), {vec3(1, lowest, 0), vec3(1, lowest, 1), vec3(1, highest, 1), vec3(1, highest, 0)}, out);
    }
    for (Face f : out) {
        if (right) {
            for (int i = 0; i < f.count; i++) { f.p[i].x = 1.f - f.p[i].x; }
            f.normal.x = -f.normal.x;
            std::swap(f.p[1], f.p[f.count - 1]);
            for (int i = 0; i < f.count; i++) { f.st[i] = lie(f.p[i], f.normal); }
            if (f.count == 3) {
                f.p[3] = f.p[2];
                f.st[3] = f.st[2];
            }
        }
        faces.push_back(f);
    }
}

// A dressed block as bands one on another, in the directions of the world: on a side that is
// joined (WallJoin) a band reaches the side of the cell and has no face there.
void banded(const BlockInfo &b, const Band *bands, int count, uint8_t joins, std::vector<Face> &faces) {
    const bool north = joins & WallJoin::NORTH, east = joins & WallJoin::EAST, south = joins & WallJoin::SOUTH, west = joins & WallJoin::WEST;
    for (int k = 0; k < count; k++) {
        const Band &band = bands[k];
        const float i = band.inset;
        int sides = (north ? 0 : NZ) | (east ? 0 : PX) | (south ? 0 : PZ) | (west ? 0 : NX);
        // A shelf shows where the band over it, or under it, lies deeper; the ends of the block always.
        if (k + 1 == count || bands[k + 1].inset > i) { sides |= PY; }
        if (k == 0 || bands[k - 1].inset > i) { sides |= NY; }
        box(b, vec3(west ? 0.f : i, band.y0, north ? 0.f : i), vec3(east ? 1.f : 1.f - i, band.y1, south ? 1.f : 1.f - i), sides, faces);
    }
}

// What of the cell lies between two lines that cross it from its west side to its east one —
// `lower` and `upper`, the heights at the same points `xs` —, from z0 to z1 through it: a piece
// of an arch (between its curve and the top of the cell), of a gable (between the floor and
// its slope). `faces` names what is drawn of it; a round line is lit smoothly along itself.
void slice(const BlockInfo &b, const std::vector<float> &xs, const std::vector<float> &lower, const std::vector<float> &upper, float z0, float z1,
           int which, bool roundLower, bool roundUpper, std::vector<Face> &faces, float corner) {
    const size_t count = xs.size();
    if (count < 2) { return; }
    const auto thick = [&](size_t i) { return upper[i] - lower[i] > 1e-4f; };
    // The tile lies along a round line by its length — once from one side of the cell to the
    // other —, so it does not turn where the line gets steep.
    const auto lengths = [&](const std::vector<float> &line) {
        std::vector<float> along(count, 0.f);
        for (size_t i = 1; i < count; i++) { along[i] = along[i - 1] + glm::length(vec2(xs[i] - xs[i - 1], line[i] - line[i - 1])); }
        const float whole = std::max(along[count - 1], 1e-4f);
        for (float &value : along) { value /= whole; }
        return along;
    };
    const std::vector<float> alongLower = roundLower ? lengths(lower) : std::vector<float>(), alongUpper = roundUpper ? lengths(upper) : std::vector<float>();
    const auto wrap = [&](const std::vector<float> &along, size_t k, const vec3 *corners) {
        Face &f = faces.back();
        for (int c = 0; c < f.count; c++) {
            const bool first = glm::distance(f.p[c], corners[0]) < 1e-4f || glm::distance(f.p[c], corners[3]) < 1e-4f;
            f.st[c] = vec2(f.p[c].z, first ? along[k] : along[k + 1]);
        }
        if (f.count == 3) { f.st[3] = f.st[2]; }
        f.tile = b.side;
    };
    // The normal of a piece of a line, and of a point of a round line: the mean of the pieces
    // that meet in it and are bent, not lying on the floor or the ceiling of the cell.
    const auto pieceNormal = [&](const std::vector<float> &line, size_t k, float sign) {
        return glm::normalize(vec3(-(line[k + 1] - line[k]) * sign, (xs[k + 1] - xs[k]) * sign, 0));
    };
    const auto pointNormal = [&](const std::vector<float> &line, size_t i, size_t piece, float sign) {
        const auto bent = [&](size_t k) { return !(line[k] == line[k + 1] && (line[k] <= 0.f || line[k] >= 1.f)); };
        vec3 sum(0.f);
        if (i > 0 && bent(i - 1)) { sum += pieceNormal(line, i - 1, sign); }
        if (i + 1 < count && bent(i)) { sum += pieceNormal(line, i, sign); }
        // Where the line has a corner — the point of a pointed arch — the light breaks on it.
        if (corner >= 0.f && std::abs(xs[i] - corner) < 1e-3f) { return pieceNormal(line, piece, sign); }
        return glm::length(sum) > 1e-5f && bent(piece) ? glm::normalize(sum) : pieceNormal(line, piece, sign);
    };
    for (size_t k = 0; k + 1 < count; k++) {
        if (!thick(k) && !thick(k + 1)) { continue; }
        const float xa = xs[k], xb = xs[k + 1];
        const float la = lower[k], lb = lower[k + 1], ua = std::max(upper[k], la), ub = std::max(upper[k + 1], lb);
        if ((which & SLICE_FRONT) != 0) { flat(b, vec3(0, 0, -1), {vec3(xa, la, z0), vec3(xb, lb, z0), vec3(xb, ub, z0), vec3(xa, ua, z0)}, faces); }
        if ((which & SLICE_BACK) != 0) { flat(b, vec3(0, 0, 1), {vec3(xa, la, z1), vec3(xb, lb, z1), vec3(xb, ub, z1), vec3(xa, ua, z1)}, faces); }
        if ((which & SLICE_UPPER) != 0) {
            const vec3 corners[4] = {vec3(xa, ua, z0), vec3(xb, ub, z0), vec3(xb, ub, z1), vec3(xa, ua, z1)};
            if (flat(b, pieceNormal(upper, k, 1.f), corners, 4, faces) && roundUpper) {
                const vec3 na = pointNormal(upper, k, k, 1.f), nb = pointNormal(upper, k + 1, k, 1.f);
                const vec3 normals[4] = {na, nb, nb, na};
                smoothLast(faces, corners, normals, 4);
                wrap(alongUpper, k, corners);
            }
        }
        if ((which & SLICE_LOWER) != 0) {
            const vec3 corners[4] = {vec3(xa, la, z0), vec3(xb, lb, z0), vec3(xb, lb, z1), vec3(xa, la, z1)};
            if (flat(b, pieceNormal(lower, k, -1.f), corners, 4, faces) && roundLower) {
                const vec3 na = pointNormal(lower, k, k, -1.f), nb = pointNormal(lower, k + 1, k, -1.f);
                const vec3 normals[4] = {na, nb, nb, na};
                smoothLast(faces, corners, normals, 4);
                wrap(alongLower, k, corners);
            }
        }
    }
    if ((which & SLICE_WEST) != 0 && thick(0)) {
        flat(b, vec3(-1, 0, 0), {vec3(xs[0], lower[0], z0), vec3(xs[0], lower[0], z1), vec3(xs[0], upper[0], z1), vec3(xs[0], upper[0], z0)}, faces);
    }
    if ((which & SLICE_EAST) != 0 && thick(count - 1)) {
        const size_t e = count - 1;
        flat(b, vec3(1, 0, 0), {vec3(xs[e], lower[e], z0), vec3(xs[e], lower[e], z1), vec3(xs[e], upper[e], z1), vec3(xs[e], upper[e], z0)}, faces);
    }
}

// ---- pieces of a body that is larger than a cell

void cut(Poly &poly, int axis, float at, bool below) {
    Poly out;
    for (int i = 0; i < poly.count; i++) {
        const int j = (i + 1) % poly.count;
        const float a = poly.p[i][axis] - at, c = poly.p[j][axis] - at;
        const bool inA = below ? a <= 1e-6f : a >= -1e-6f, inC = below ? c <= 1e-6f : c >= -1e-6f;
        if (inA) { out.add(poly.p[i], poly.n[i], poly.st[i]); }
        if (inA != inC) {
            const float t = a / (a - c);
            vec3 p = glm::mix(poly.p[i], poly.p[j], t);
            p[axis] = at;
            out.add(p, glm::mix(poly.n[i], poly.n[j], t), glm::mix(poly.st[i], poly.st[j], t));
        }
    }
    poly = out;
}

bool cutToCell(Poly &poly) {
    for (int axis = 0; axis < 3; axis++) {
        float low = poly.p[0][axis], high = low;
        for (int i = 1; i < poly.count; i++) {
            low = std::min(low, poly.p[i][axis]);
            high = std::max(high, poly.p[i][axis]);
        }
        if (high < -1e-6f || low > 1.f + 1e-6f) { return false; }
        if (low < -1e-6f) { cut(poly, axis, 0.f, false); }
        if (high > 1.f + 1e-6f) { cut(poly, axis, 1.f, true); }
        if (poly.count < 3) { return false; }
    }
    return true;
}

namespace {

    // The corners of a piece without those that fall together.
    Poly distinct(const Poly &poly) {
        Poly clean;
        for (int i = 0; i < poly.count; i++) {
            if (clean.count > 0 && glm::distance(clean.p[clean.count - 1], poly.p[i]) < 1e-4f) { continue; }
            clean.add(poly.p[i], poly.n[i], poly.st[i]);
        }
        while (clean.count > 1 && glm::distance(clean.p[0], clean.p[clean.count - 1]) < 1e-4f) { clean.count--; }
        return clean;
    }

    // A piece as quads — and a triangle, when its corners are odd — around its first corner,
    // each a copy of `like` with its own corners.
    void fan(const Poly &poly, vec3 normal, bool lies, const Face &like, std::vector<Face> &faces) {
        const Poly clean = distinct(poly);
        if (clean.count < 3 || glm::length(normal) < 1e-6f) { return; }
        vec3 around(0.f);
        for (int i = 1; i + 1 < clean.count; i++) { around += glm::cross(clean.p[i] - clean.p[0], clean.p[i + 1] - clean.p[0]); }
        if (glm::length(around) < 1e-7f) { return; }
        const bool reverse = glm::dot(around, normal) < 0.f;
        const auto at = [&](int k) { return reverse ? (clean.count - k) % clean.count : k; };
        const vec3 unit = glm::normalize(normal);
        for (int k = 1; k + 1 < clean.count; k += 2) {
            Face f = like;
            const bool quad = k + 2 < clean.count;
            const int corners[4] = {at(0), at(k), at(k + 1), at(quad ? k + 2 : k + 1)};
            f.count = quad ? 4 : 3;
            f.normal = unit;
            for (int c = 0; c < 4; c++) {
                const int i = corners[c];
                f.p[c] = clean.p[i];
                f.st[c] = lies ? lie(clean.p[i], unit) : clean.st[i];
                f.n[c] = f.smooth && glm::length(clean.n[i]) > 1e-5f ? glm::normalize(clean.n[i]) : unit;
            }
            faces.push_back(f);
        }
    }

} // namespace

void put(const BlockInfo &b, const Poly &poly, vec3 normal, bool smooth, bool lies, std::vector<Face> &faces, int tile) {
    if (glm::length(normal) < 1e-6f) { return; }
    Face like{};
    like.tile = tile >= 0 ? static_cast<uint8_t>(tile) : tileToward(b, glm::normalize(normal));
    like.paint = true;
    like.pass = b.pass;
    like.half = 0;
    like.smooth = smooth;
    fan(poly, normal, lies, like, faces);
}

bool wheelSector(const Wheel &wheel, int &first, int &last) {
    const float delta = TAU / static_cast<float>(wheel.sides), phase = wheel.faceted ? delta * 0.5f : 0.f;
    const vec2 m = wheel.middle;
    // The upright stands in the cell, or on its side: all the way around.
    if (m.x > -1e-3f && m.x < 1.001f && m.y > -1e-3f && m.y < 1.001f) {
        first = 0;
        last = wheel.sides;
        return true;
    }
    const float toward = std::atan2(0.5f - m.y, 0.5f - m.x);
    float low = 0.f, high = 0.f;
    for (float x : {0.f, 1.f}) {
        for (float z : {0.f, 1.f}) {
            float d = std::atan2(z - m.y, x - m.x) - toward;
            while (d > TAU * 0.5f) { d -= TAU; }
            while (d < -TAU * 0.5f) { d += TAU; }
            low = std::min(low, d);
            high = std::max(high, d);
        }
    }
    first = static_cast<int>(std::floor((toward + low - phase) / delta - 1e-3f));
    last = static_cast<int>(std::ceil((toward + high - phase) / delta + 1e-3f));
    return last > first;
}

void revolve(const BlockInfo &b, const Wheel &wheel, const Turned &a, const Turned &c, bool smooth, std::vector<Face> &faces) {
    if (std::max(a.r, c.r) < 1e-5f || (std::abs(a.r - c.r) < 1e-6f && std::abs(a.y - c.y) < 1e-6f)) { return; }
    if (std::max(a.y, c.y) < -1e-6f || std::min(a.y, c.y) > 1.f + 1e-6f) { return; }
    const float delta = TAU / static_cast<float>(wheel.sides), phase = wheel.faceted ? delta * 0.5f : 0.f;
    // The corners of flat sides lie outside the circle the sides touch. So do those of a surface
    // that looks to the upright — the inside of a round wall: its flat pieces must not lie nearer
    // to the upright than its circle, in cells the body has no piece in.
    const float grow = wheel.faceted || a.n.x + c.n.x < 0.f ? 1.f / std::cos(delta * 0.5f) : 1.f;
    float nearest = 0.f, farthest = 0.f;
    wheelReach(wheel, nearest, farthest);
    if (std::max(a.r, c.r) * grow < nearest - 1e-4f || std::min(a.r, c.r) > farthest + 1e-4f) { return; }
    int first = 0, last = 0;
    if (!wheelSector(wheel, first, last)) { return; }
    const vec2 m = wheel.middle;
    for (int j = first; j < last; j++) {
        // The same number for the side two pieces share: they meet without a crack.
        const float t0 = phase + static_cast<float>(j) * delta, t1 = phase + static_cast<float>(j + 1) * delta, mid = (t0 + t1) * 0.5f;
        const int k = ((j % wheel.perTile) + wheel.perTile) % wheel.perTile;
        const float u0 = 1.f - static_cast<float>(k) / static_cast<float>(wheel.perTile), u1 = u0 - 1.f / static_cast<float>(wheel.perTile);
        Poly poly;
        const auto corner = [&](const Turned &t, float angle, float u) {
            const float look = wheel.faceted ? mid : angle;
            poly.add(vec3(m.x + t.r * grow * std::cos(angle), t.y, m.y + t.r * grow * std::sin(angle)),
                     vec3(std::cos(look) * t.n.x, t.n.y, std::sin(look) * t.n.x), vec2(u, t.v));
        };
        corner(a, t0, u0);
        corner(a, t1, u1);
        corner(c, t1, u1);
        corner(c, t0, u0);
        if (!cutToCell(poly)) { continue; }
        const vec2 n = a.n + c.n;
        put(b, poly, vec3(std::cos(mid) * n.x, n.y, std::sin(mid) * n.x), smooth && !wheel.faceted, wheel.faceted, faces, b.side);
    }
}

void washer(const BlockInfo &b, const Wheel &wheel, float r0, float r1, float y, bool up, std::vector<Face> &faces, bool wide0, bool wide1) {
    if (r1 - r0 < 1e-5f || y < -1e-6f || y > 1.f + 1e-6f) { return; }
    const float delta = TAU / static_cast<float>(wheel.sides), phase = wheel.faceted ? delta * 0.5f : 0.f;
    const float out = 1.f / std::cos(delta * 0.5f);
    const float grow0 = wheel.faceted || wide0 ? out : 1.f, grow1 = wheel.faceted || wide1 ? out : 1.f;
    float nearest = 0.f, farthest = 0.f;
    wheelReach(wheel, nearest, farthest);
    if (r1 * grow1 < nearest - 1e-4f || r0 > farthest + 1e-4f) { return; }
    int first = 0, last = 0;
    if (!wheelSector(wheel, first, last)) { return; }
    const vec2 m = wheel.middle;
    for (int j = first; j < last; j++) {
        const float t0 = phase + static_cast<float>(j) * delta, t1 = phase + static_cast<float>(j + 1) * delta;
        Poly poly;
        const auto corner = [&](float r, float angle) { poly.add(vec3(m.x + r * std::cos(angle), y, m.y + r * std::sin(angle))); };
        corner(r0 * grow0, t0);
        corner(r1 * grow1, t0);
        corner(r1 * grow1, t1);
        corner(r0 * grow0, t1);
        if (!cutToCell(poly)) { continue; }
        put(b, poly, vec3(0, up ? 1.f : -1.f, 0), false, true, faces);
    }
}

namespace {

    // A side of the cell as relief sees it: a corner of it, the directions of u and v across
    // it, and where it looks.
    struct Side {
        vec3 origin, u, v, normal;
    };
    const Side SIDES[6] = {
        {vec3(1, 0, 0), vec3(-1, 0, 0), vec3(0, 1, 0), vec3(0, 0, -1)}, // north
        {vec3(1, 0, 1), vec3(0, 0, -1), vec3(0, 1, 0), vec3(1, 0, 0)},  // east
        {vec3(0, 0, 1), vec3(1, 0, 0), vec3(0, 1, 0), vec3(0, 0, 1)},   // south
        {vec3(0, 0, 0), vec3(0, 0, 1), vec3(0, 1, 0), vec3(-1, 0, 0)},  // west
        {vec3(0, 1, 0), vec3(1, 0, 0), vec3(0, 0, 1), vec3(0, 1, 0)},   // the top
        {vec3(0, 0, 0), vec3(1, 0, 0), vec3(0, 0, 1), vec3(0, -1, 0)},  // the bottom
    };

} // namespace

vec3 reliefPoint(int side, float u, float v, float depth) {
    const Side &s = SIDES[side];
    return s.origin + s.u * u + s.v * v - s.normal * depth;
}

ivec3 reliefStep(int side, bool alongV) {
    return ivec3(alongV ? SIDES[side].v : SIDES[side].u);
}

void relief(const BlockInfo &b, int side, const float *us, int nu, const float *vs, int nv, const float *depth, std::vector<Face> &faces) {
    const Side &s = SIDES[side];
    const int wide = nu - 1, high = nv - 1;
    const auto at = [&](int i, int j) { return depth[j * wide + i]; };
    const auto point = [&](int i, int j, float d) { return reliefPoint(side, us[i], vs[j], d); };
    // The fields: those of one depth that lie together are one face.
    std::vector<uint8_t> done(static_cast<size_t>(wide * high), 0);
    for (int j = 0; j < high; j++) {
        for (int i = 0; i < wide; i++) {
            if (done[static_cast<size_t>(j * wide + i)] != 0) { continue; }
            const float d = at(i, j);
            int i1 = i + 1;
            while (i1 < wide && done[static_cast<size_t>(j * wide + i1)] == 0 && at(i1, j) == d) { i1++; }
            int j1 = j + 1;
            for (; j1 < high; j1++) {
                bool same = true;
                for (int k = i; k < i1 && same; k++) { same = done[static_cast<size_t>(j1 * wide + k)] == 0 && at(k, j1) == d; }
                if (!same) { break; }
            }
            for (int jj = j; jj < j1; jj++) {
                for (int k = i; k < i1; k++) { done[static_cast<size_t>(jj * wide + k)] = 1; }
            }
            flat(b, s.normal, {point(i, j, d), point(i1, j, d), point(i1, j1, d), point(i, j1, d)}, faces);
        }
    }
    // The steps between fields beside each other and between fields one over another: a step
    // looks toward the deeper field.
    for (int i = 1; i < wide; i++) {
        for (int j = 0; j < high;) {
            const float d = at(i - 1, j), e = at(i, j);
            int j1 = j + 1;
            while (j1 < high && at(i - 1, j1) == d && at(i, j1) == e) { j1++; }
            if (d != e) { flat(b, d < e ? s.u : -s.u, {point(i, j, d), point(i, j1, d), point(i, j1, e), point(i, j, e)}, faces); }
            j = j1;
        }
    }
    for (int j = 1; j < high; j++) {
        for (int i = 0; i < wide;) {
            const float d = at(i, j - 1), e = at(i, j);
            int i1 = i + 1;
            while (i1 < wide && at(i1, j - 1) == d && at(i1, j) == e) { i1++; }
            if (d != e) { flat(b, d < e ? s.v : -s.v, {point(i, j, d), point(i1, j, d), point(i1, j, e), point(i, j, e)}, faces); }
            i = i1;
        }
    }
}

void settle(std::vector<Face> &faces, size_t from, int turns, bool flip) {
    for (size_t k = from; k < faces.size(); k++) {
        Face &f = faces[k];
        if (flip) {
            // Upside down mirrors the height and the winding.
            for (int i = 0; i < f.count; i++) {
                f.p[i].y = 1.f - f.p[i].y;
                f.n[i].y = -f.n[i].y;
            }
            f.normal.y = -f.normal.y;
            const int last = f.count == 4 ? 3 : 2;
            std::swap(f.p[1], f.p[last]);
            std::swap(f.st[1], f.st[last]);
            std::swap(f.n[1], f.n[last]);
        }
        for (int i = 0; i < f.count; i++) {
            f.p[i] = turn(f.p[i], turns);
            f.n[i] = turnNormal(f.n[i], turns);
        }
        f.normal = turnNormal(f.normal, turns);
        if (f.count == 3) {
            f.p[3] = f.p[2];
            f.st[3] = f.st[2];
            f.n[3] = f.n[2];
        }
    }
}

void dropOn(std::vector<Face> &faces, size_t from, int axis, float plane) {
    const auto lies = [&](const Face &f) {
        if (std::abs(std::abs(f.normal[axis]) - 1.f) > 1e-3f || (f.normal[axis] > 0.f) != (plane > 0.5f)) { return false; }
        for (int i = 0; i < f.count; i++) {
            if (std::abs(f.p[i][axis] - plane) > 1e-4f) { return false; }
        }
        return true;
    };
    faces.erase(std::remove_if(faces.begin() + static_cast<std::ptrdiff_t>(from), faces.end(), lies), faces.end());
}

void trim(std::vector<Face> &faces, size_t from, int axis, float at, bool below) {
    std::vector<Face> kept;
    for (size_t k = from; k < faces.size(); k++) {
        const Face &f = faces[k];
        Poly poly;
        for (int i = 0; i < f.count; i++) { poly.add(f.p[i], f.smooth ? f.n[i] : f.normal, f.st[i]); }
        cut(poly, axis, at, below);
        if (poly.count >= 3) { fan(poly, f.normal, false, f, kept); }
    }
    faces.resize(from);
    faces.insert(faces.end(), kept.begin(), kept.end());
}

} // namespace nl::kit
