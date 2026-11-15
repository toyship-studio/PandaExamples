#pragma once

#include "World/Shapes.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

// One face of the geometry of a cell, in the space of the cell (0..1): what the mesher lights and
// puts into the mesh of a chunk, and what a picture of a block is drawn from.
struct Face {
    int count; // 3 — a triangle, 4 — a quad
    glm::vec3 p[4];
    glm::vec2 st[4]; // where each corner lies on the tile, 0..1
    glm::vec3 normal;
    uint8_t tile;
    bool paint;
    Pass pass;
    int half;
    // A round surface — the shaft of a column, the underside of an arch: each corner has a normal
    // of its own and the light runs smoothly around it. The light of the cells is still taken by
    // `normal`.
    bool smooth = false;
    glm::vec3 n[4] = {};
    // ≥ 0 — the face has this paint, whatever the paint of its cell is: a piece of the body in
    // the cell next to it, drawn here (World/FigureFaces.cpp).
    int paintIndex = -1;
    // How a quad is split into its two triangles: 0 — from its first corner to its third, 1 —
    // from its second to its fourth; −1 — as its light says (World/Mesher.cpp). A top of the
    // ground is folded where a body walks on it (World/Land.hpp).
    int split = -1;
};

// Points turned around the middle of the cell: 90° clockwise seen from above, `turns` times.
glm::vec3 turn(glm::vec3 p, int turns);
glm::vec3 turnNormal(glm::vec3 n, int turns);

// The six faces of a box (cell units, 0..1). tiles: +X, −X, +Y, −Y, +Z, −Z.
void boxFaces(glm::vec3 mn, glm::vec3 mx, const uint8_t tiles[6], bool paint, Pass pass, int half, std::vector<Face> &faces);

// The faces of a cell in its own space, turned and flipped already, as the cells around it make
// it: the corner of a stair, the joins of a wall, the base of a column. `jitter` varies a plant.
void cellFaces(const Around &around, const Cell &cell, std::vector<Face> &faces, uint32_t jitter);

} // namespace nl
