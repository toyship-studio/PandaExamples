#pragma once

#include "World/Land.hpp"
#include "World/Mesher.hpp"

#include <Bamboo/Base.hpp>

#include <glm/glm.hpp>

#include <array>
#include <vector>

namespace nl {

// The world on screen: an entity with a mesh for every chunk and pass that has something to draw,
// remeshed when its cells change. The materials are the project's (fields of the game script):
// opaque — the blocks and, a mesh of their own, the models of the furniture —, cutout (leaves,
// flowers) and glass.
class WorldView final {
public:
    struct Materials {
        Bamboo::MaterialHandle opaque;
        Bamboo::MaterialHandle cutout;
        Bamboo::MaterialHandle glass;
        Bamboo::MaterialHandle outline;
    };

    void initialize(VoxelWorld &world, const Materials &materials);
    void shutdown();
    // Another island in the place of the last: every chunk is meshed again from it (the entities
    // stay where a chunk still has something to draw).
    void setWorld(VoxelWorld &world);
    // Remeshes what changed. The chunks an edit touched are meshed at once — a block is there in
    // the frame it is put —, the chunks whose light only changed within a budget of milliseconds,
    // the nearest to the viewer first (everything when `all`).
    void update(float budgetMilliseconds, glm::vec3 viewer, bool all = false);
    // How bright the lamps of the island are: the light the cells hold from them is one for all
    // the lamps, the materials of the blocks say how much it is. 0 by day .. 1 at night.
    void setNight(float night);
    // How bright the lamps are at that much of the night: by day a lamp is a warm touch on the
    // wall next to it, at night it is the light of the room.
    static float lampIntensity(float night) {
        return 0.45f + 1.25f * night;
    }

    // The frame around the cell a player points at; hidden — no cell. `top` — the cell is one
    // of the ground with a top of its own: the frame goes over its skin (World/Land.hpp).
    void showOutline(
        bool visible, glm::ivec3 cell, glm::vec3 boxMin = glm::vec3(0.f), glm::vec3 boxMax = glm::vec3(1.f), const Land::Top *top = nullptr
    );
    // A ghost of the block about to be placed, over the outline.
    size_t vertexCount() const;

private:
    struct ChunkMeshes {
        std::array<Bamboo::EntityHandle, static_cast<size_t>(Pass::Count)> entities{};
        std::array<Bamboo::MeshHandle, static_cast<size_t>(Pass::Count)> meshes{};
        std::array<size_t, static_cast<size_t>(Pass::Count)> vertices{};
    };
    void remesh(int cx, int cy, int cz);
    Bamboo::MaterialHandle materialOf(Pass pass) const;

    VoxelWorld *m_world = nullptr;
    Materials m_materials;
    std::vector<ChunkMeshes> m_chunks;
    Mesher::Meshes m_scratch;
    Bamboo::EntityHandle m_outline;
    Bamboo::MeshHandle m_outlineMesh;
    glm::ivec3 m_outlineCell{-9999};
    glm::vec3 m_outlineMin{0.f}, m_outlineMax{0.f};
    Land::Top m_outlineTop{};
    bool m_outlineVisible = false;
    float m_night = -1.f;
};

} // namespace nl
