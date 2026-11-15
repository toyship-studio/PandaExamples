#pragma once

#include "World/Blocks.hpp"

#include <glm/glm.hpp>

#include <vector>

namespace nl {

struct Box {
    glm::vec3 min;
    glm::vec3 max;
};

// The models of the furniture: their triangles as the files of Assets/Models hold them, turned
// into the space of a cell (0..1, the front at z = 0). The game reads the files at its start and
// gives the triangles here; the mesher puts them into the meshes of the chunks — a model takes
// the light of its cell like a block does — and the shapes take their bounds from them.
namespace Models {

    // How the game treats a face of a model: the alpha of its vertex color in the file. A flame
    // (Fire) is there, shining, only while the thing burns.
    enum class Part : uint8_t { Fixed, Paint, Glow, Glass, Fire };
    Part partOf(float alpha);

    struct Vertex {
        glm::vec3 position;
        glm::vec3 normal;
        glm::vec3 color; // linear
        Part part = Part::Fixed;
        // The face shows a tile of the atlas — the canvas of a painting, the front of a door —
        // at this place of the tile (0..1, v down); Atlas::WHITE — a face of a flat color.
        uint8_t tile = Atlas::WHITE;
        glm::vec2 uv{0.f};
        // How light a painted face is among the painted faces of its model, 0..1: a painted thing
        // has the color of the paint times this — the paint, not a tint over the color it had.
        float tone = 1.f;
    };

    struct Data {
        std::vector<Vertex> vertices;
        std::vector<uint32_t> indices;
        Box bounds{glm::vec3(0.f), glm::vec3(1.f)};
    };

    // The tile and the place in it a vertex of a file names by its texture coordinates: the whole
    // part of u is the number of the tile among Model::PICTURES (Tools/modelkit.py).
    void pictureOf(float u, float v, uint8_t &tile, glm::vec2 &uv);
    // The triangles of a model as its file holds them (glTF: centered, the front toward +Z).
    void set(Model::Id id, std::vector<Vertex> fileVertices, std::vector<uint32_t> indices);
    const Data &get(Model::Id id); // empty until the game gave it
    // What a cell of a kind takes of its model: the bounds of the model inside that cell.
    Box cellBounds(Kind kind);

} // namespace Models

} // namespace nl
