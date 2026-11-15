#pragma once

#include "World/VoxelWorld.hpp"

#include <Bamboo/Assets/MeshAPI.hpp>

#include <glm/glm.hpp>

#include <array>
#include <vector>

namespace nl {

// The geometry of a chunk, one mesh per pass (opaque, cutout, glass, and the models of the
// furniture that stand in its cells), in the coordinates of the chunk. A face between two cells is
// drawn only when the cell next to it does not hide it. Every vertex carries the light of its
// place, as the shader of the blocks reads it (Assets/Shaders/blocks): the color is the paint of
// the cell times the shade of its corner — the corners next to walls are darker —, the alpha of
// the color is how much of the lamps reaches it and `light` how much of the sky: a room under a
// roof is dimmer than a meadow, and lit where its lamps are.
class Mesher final {
public:
    using Meshes = std::array<Bamboo::MeshData, static_cast<size_t>(Pass::Count)>;

    static void meshChunk(const VoxelWorld &world, int cx, int cy, int cz, Meshes &out);
    // One cell alone, at the origin, lit evenly: the held block, the preview of a placement.
    static void meshCell(const Cell &cell, Meshes &out);
    // A few cells that stand together, each where its edit says, lit evenly: the picture of a
    // shape that is made by its neighbours — an arch of two cells.
    static void meshScene(const std::vector<CellEdit> &cells, Meshes &out);
    // A frame of thin bars along the edges of a box whose corners are given — the low four, then
    // the high four, each four in the order (x, z), (x + 1, z), (x, z + 1), (x + 1, z + 1) —, for
    // the cell a player points at: a cell of the ground is framed as its skin lies.
    static void meshOutline(const glm::vec3 corners[8], float thickness, Bamboo::MeshData &out);

    // The light at a point of the world, as the vertices of the blocks carry it: the share of the
    // sky and of the lamps, each 0..1. For what moves over the island on the material of the
    // blocks — the figures of the players, the cat.
    static void lightAt(const VoxelWorld &world, glm::vec3 point, float &sky, float &lamp);

    // The UV rectangle of a tile in the atlas.
    static void tileRect(uint8_t tile, float &u0, float &v0, float &u1, float &v1);
};

} // namespace nl
