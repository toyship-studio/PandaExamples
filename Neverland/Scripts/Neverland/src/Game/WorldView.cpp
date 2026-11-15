#include "Game/WorldView.hpp"

#include <Bamboo/Assets/AssetManagerAPI.hpp>
#include <Bamboo/Assets/MaterialAPI.hpp>
#include <Bamboo/Assets/MeshAPI.hpp>
#include <Bamboo/Components/MeshComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/EntityAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <chrono>
#include <cmath>

namespace nl {

namespace {
    int chunkIndex(int cx, int cy, int cz) {
        return (cy * VoxelWorld::CHUNKS_Z + cz) * VoxelWorld::CHUNKS_X + cx;
    }
} // namespace

void WorldView::initialize(VoxelWorld &world, const Materials &materials) {
    m_world = &world;
    m_materials = materials;
    m_chunks.assign(static_cast<size_t>(VoxelWorld::CHUNKS_X) * VoxelWorld::CHUNKS_Y * VoxelWorld::CHUNKS_Z, ChunkMeshes());
    m_outline = Bamboo::WorldAPI::createEntity("Outline");
    Bamboo::EntityAPI::addComponent(m_outline, Bamboo::ComponentType::MESH_COMPONENT);
    m_outlineMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshComponentAPI::setMaterial(m_outline, m_materials.outline.id() ? m_materials.outline : m_materials.opaque);
    Bamboo::TransformComponentAPI::setPosition(m_outline, Bamboo::Vec3(0.f, -1000.f, 0.f));
}

void WorldView::setWorld(VoxelWorld &world) {
    m_world = &world;
    m_world->markAllDirty();
    showOutline(false, glm::ivec3(0));
}

void WorldView::shutdown() {
    for (ChunkMeshes &chunk : m_chunks) {
        for (size_t p = 0; p < chunk.meshes.size(); p++) {
            if (chunk.meshes[p].id()) { Bamboo::AssetManagerAPI::deleteMesh(chunk.meshes[p]); }
        }
    }
    m_chunks.clear();
    if (m_outlineMesh.id()) { Bamboo::AssetManagerAPI::deleteMesh(m_outlineMesh); }
}

Bamboo::MaterialHandle WorldView::materialOf(Pass pass) const {
    switch (pass) {
        case Pass::Opaque:
        case Pass::Models: return m_materials.opaque;
        case Pass::Cutout: return m_materials.cutout.id() ? m_materials.cutout : m_materials.opaque;
        case Pass::Glass: return m_materials.glass.id() ? m_materials.glass : m_materials.opaque;
        case Pass::Count: break;
    }
    return m_materials.opaque;
}

void WorldView::remesh(int cx, int cy, int cz) {
    Mesher::meshChunk(*m_world, cx, cy, cz, m_scratch);
    ChunkMeshes &chunk = m_chunks[static_cast<size_t>(chunkIndex(cx, cy, cz))];
    for (size_t p = 0; p < static_cast<size_t>(Pass::Count); p++) {
        Bamboo::MeshData &data = m_scratch[p];
        if (data.vertices.empty()) {
            // Nothing to draw: the entity goes, so the frame does not walk an empty mesh.
            if (chunk.entities[p].isValid()) {
                Bamboo::WorldAPI::destroyEntity(chunk.entities[p]);
                chunk.entities[p] = Bamboo::EntityHandle();
            }
            if (chunk.meshes[p].id()) {
                Bamboo::AssetManagerAPI::deleteMesh(chunk.meshes[p]);
                chunk.meshes[p] = Bamboo::MeshHandle();
            }
            chunk.vertices[p] = 0;
            continue;
        }
        if (!chunk.entities[p].isValid()) {
            chunk.entities[p] = Bamboo::WorldAPI::createEntity("Chunk");
            Bamboo::EntityAPI::addComponent(chunk.entities[p], Bamboo::ComponentType::MESH_COMPONENT);
            chunk.meshes[p] = Bamboo::AssetManagerAPI::createMesh();
            Bamboo::TransformComponentAPI::setPosition(
                chunk.entities[p],
                Bamboo::Vec3(static_cast<float>(cx * VoxelWorld::CHUNK), static_cast<float>(cy * VoxelWorld::CHUNK),
                             static_cast<float>(cz * VoxelWorld::CHUNK))
            );
            Bamboo::MeshComponentAPI::setMaterial(chunk.entities[p], materialOf(static_cast<Pass>(p)));
        }
        Bamboo::MeshAPI::update(chunk.meshes[p], data);
        Bamboo::MeshComponentAPI::setMesh(chunk.entities[p], chunk.meshes[p]);
        chunk.vertices[p] = data.vertices.size();
    }
}

void WorldView::setNight(float night) {
    if (std::abs(night - m_night) < 0.004f) { return; }
    m_night = night;
    const float intensity = lampIntensity(night);
    for (Bamboo::MaterialHandle material : {m_materials.opaque, m_materials.cutout}) {
        if (material.id()) { Bamboo::MaterialAPI::setFloat(material, "lampIntensity", intensity); }
    }
}

void WorldView::update(float budgetMilliseconds, glm::vec3 viewer, bool all) {
    if (m_world == nullptr) { return; }
    m_world->updateLight();
    m_world->setFocus(static_cast<int>(viewer.x), static_cast<int>(viewer.y), static_cast<int>(viewer.z));
    int cx = 0, cy = 0, cz = 0;
    // What an edit touched is meshed at once: the block is there in the frame it is put.
    while (m_world->takeDirtyChunk(cx, cy, cz, true)) { remesh(cx, cy, cz); }
    const auto start = std::chrono::steady_clock::now();
    while (m_world->takeDirtyChunk(cx, cy, cz)) {
        remesh(cx, cy, cz);
        if (all) { continue; }
        const float elapsed = std::chrono::duration<float, std::milli>(std::chrono::steady_clock::now() - start).count();
        if (elapsed > budgetMilliseconds) { break; }
    }
}

void WorldView::showOutline(bool visible, glm::ivec3 cell, glm::vec3 boxMin, glm::vec3 boxMax, const Land::Top *top) {
    if (!visible) {
        if (m_outlineVisible) {
            Bamboo::TransformComponentAPI::setPosition(m_outline, Bamboo::Vec3(0.f, -1000.f, 0.f));
            m_outlineVisible = false;
        }
        return;
    }
    // How high the frame is at its four upright edges.
    const Land::Top high = top != nullptr ? *top : Land::Top{boxMax.y, boxMax.y, boxMax.y, boxMax.y};
    if (!m_outlineVisible || cell != m_outlineCell || boxMin != m_outlineMin || boxMax != m_outlineMax || high != m_outlineTop) {
        Bamboo::MeshData data;
        const float pad = 0.004f;
        glm::vec3 corners[8];
        for (int i = 0; i < 8; i++) {
            corners[i] = glm::vec3((i & 1) != 0 ? boxMax.x + pad : boxMin.x - pad, (i & 4) != 0 ? high[static_cast<size_t>(i & 3)] + pad : boxMin.y - pad,
                                   (i & 2) != 0 ? boxMax.z + pad : boxMin.z - pad);
        }
        Mesher::meshOutline(corners, 0.008f, data);
        Bamboo::MeshAPI::update(m_outlineMesh, data);
        Bamboo::MeshComponentAPI::setMesh(m_outline, m_outlineMesh);
        m_outlineCell = cell;
        m_outlineMin = boxMin;
        m_outlineMax = boxMax;
        m_outlineTop = high;
    }
    Bamboo::TransformComponentAPI::setPosition(m_outline, Bamboo::Vec3(static_cast<float>(cell.x), static_cast<float>(cell.y), static_cast<float>(cell.z)));
    m_outlineVisible = true;
}

size_t WorldView::vertexCount() const {
    size_t total = 0;
    for (const ChunkMeshes &chunk : m_chunks) {
        for (size_t v : chunk.vertices) { total += v; }
    }
    return total;
}

} // namespace nl
