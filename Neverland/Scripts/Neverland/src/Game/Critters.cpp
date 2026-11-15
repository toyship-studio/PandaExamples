#include "Game/Critters.hpp"

#include "World/Mesher.hpp"

#include <Bamboo/Assets/AssetManagerAPI.hpp>
#include <Bamboo/Assets/MeshAPI.hpp>
#include <Bamboo/Components/MeshComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/EntityAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <cmath>

namespace nl {

namespace {
    constexpr int FIREFLIES = 28;
    constexpr int BUTTERFLIES = 10;
    constexpr float RING = 16.f;     // how far around the player they live
    constexpr float NEAR_RING = 9.f; // the butterflies keep nearer: they are small

    // A box in meters, colored by its vertices over the white tile of the atlas.
    void box(Bamboo::MeshData &data, glm::vec3 mn, glm::vec3 mx, glm::vec3 color) {
        float u0, v0, u1, v1;
        Mesher::tileRect(Atlas::WHITE, u0, v0, u1, v1);
        const Bamboo::Vec2 uv((u0 + u1) * 0.5f, (v0 + v1) * 0.5f);
        const glm::vec3 c(std::pow(color.x, 2.2f), std::pow(color.y, 2.2f), std::pow(color.z, 2.2f));
        const glm::vec3 corners[8] = {{mn.x, mn.y, mn.z}, {mx.x, mn.y, mn.z}, {mx.x, mx.y, mn.z}, {mn.x, mx.y, mn.z},
                                      {mn.x, mn.y, mx.z}, {mx.x, mn.y, mx.z}, {mx.x, mx.y, mx.z}, {mn.x, mx.y, mx.z}};
        const int faces[6][4] = {{1, 2, 6, 5}, {4, 7, 3, 0}, {3, 7, 6, 2}, {0, 1, 5, 4}, {4, 5, 6, 7}, {1, 0, 3, 2}};
        const glm::vec3 normals[6] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (int f = 0; f < 6; f++) {
            const uint32_t base = static_cast<uint32_t>(data.vertices.size());
            for (int i = 0; i < 4; i++) {
                Bamboo::Vertex v;
                const glm::vec3 p = corners[faces[f][i]];
                v.pos = Bamboo::Vec3(p.x, p.y, p.z);
                v.uv = uv;
                v.normal = Bamboo::Vec3(normals[f].x, normals[f].y, normals[f].z);
                v.color = Bamboo::Vec4(c.x, c.y, c.z, 0.f); // the light of the day: none of the lamps
                v.light = 1.f;
                v.id = 0;
                data.vertices.push_back(v);
            }
            data.indices.insert(data.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
        }
    }

    // A flat quad of four corners in order, seen from both sides (the material is double-sided).
    void quad(Bamboo::MeshData &data, const glm::vec3 (&p)[4], glm::vec3 color) {
        float u0, v0, u1, v1;
        Mesher::tileRect(Atlas::WHITE, u0, v0, u1, v1);
        const Bamboo::Vec2 uv((u0 + u1) * 0.5f, (v0 + v1) * 0.5f);
        const glm::vec3 c(std::pow(color.x, 2.2f), std::pow(color.y, 2.2f), std::pow(color.z, 2.2f));
        const glm::vec3 n = glm::normalize(glm::cross(p[1] - p[0], p[2] - p[0]));
        const uint32_t base = static_cast<uint32_t>(data.vertices.size());
        for (int i = 0; i < 4; i++) {
            Bamboo::Vertex v;
            v.pos = Bamboo::Vec3(p[i].x, p[i].y, p[i].z);
            v.uv = uv;
            v.normal = Bamboo::Vec3(n.x, n.y, n.z);
            v.color = Bamboo::Vec4(c.x, c.y, c.z, 0.f);
            v.light = 1.f;
            v.id = 0;
            data.vertices.push_back(v);
        }
        data.indices.insert(data.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    }

    Bamboo::EntityHandle critter(const char *name, Bamboo::MeshHandle mesh, Bamboo::MaterialHandle material) {
        Bamboo::EntityHandle e = Bamboo::WorldAPI::createEntity(name);
        Bamboo::EntityAPI::addComponent(e, Bamboo::ComponentType::MESH_COMPONENT);
        Bamboo::MeshComponentAPI::setMaterial(e, material);
        Bamboo::MeshComponentAPI::setMesh(e, mesh);
        Bamboo::TransformComponentAPI::setPosition(e, Bamboo::Vec3(0.f, -1000.f, 0.f));
        return e;
    }
} // namespace

float Critters::random() {
    m_seed = m_seed * 1664525u + 1013904223u;
    return static_cast<float>(m_seed >> 8) / static_cast<float>(1u << 24);
}

void Critters::initialize(Bamboo::MaterialHandle glowing, Bamboo::MaterialHandle wings) {
    Bamboo::MeshData spark;
    box(spark, glm::vec3(-0.035f), glm::vec3(0.035f), {1.f, 0.95f, 0.6f});
    m_fireflyMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(m_fireflyMesh, spark);
    // Butterflies of a few colors: two thin wings on a dark body.
    const glm::vec3 colors[] = {{1.f, 0.82f, 0.4f}, {0.75f, 0.85f, 1.f}, {1.f, 0.7f, 0.82f}, {1.f, 1.f, 0.92f}};
    for (const glm::vec3 &color : colors) {
        Bamboo::MeshData data;
        box(data, {-0.025f, -0.025f, -0.09f}, {0.025f, 0.025f, 0.09f}, {0.25f, 0.2f, 0.2f});
        // The wings stand up in a V, as a resting butterfly holds them: seen from the side too.
        const float span = 0.19f, up = 0.7f; // radians from the flat
        const float x = span * std::cos(up), y = span * std::sin(up);
        const glm::vec3 right[4] = {{0.02f, 0.f, -0.08f}, {0.02f, 0.f, 0.12f}, {0.02f + x, y, 0.14f}, {0.02f + x, y, -0.06f}};
        const glm::vec3 left[4] = {{-0.02f, 0.f, 0.12f}, {-0.02f, 0.f, -0.08f}, {-0.02f - x, y, -0.06f}, {-0.02f - x, y, 0.14f}};
        quad(data, right, color);
        quad(data, left, color);
        Bamboo::MeshHandle mesh = Bamboo::AssetManagerAPI::createMesh();
        Bamboo::MeshAPI::update(mesh, data);
        m_wingMeshes.push_back(mesh);
    }
    for (int i = 0; i < FIREFLIES; i++) {
        Critter c;
        c.firefly = true;
        c.phase = random() * 20.f;
        c.entity = critter("Firefly", m_fireflyMesh, glowing);
        m_critters.push_back(c);
    }
    for (int i = 0; i < BUTTERFLIES; i++) {
        Critter c;
        c.firefly = false;
        c.phase = random() * 20.f;
        c.entity = critter("Butterfly", m_wingMeshes[static_cast<size_t>(i) % m_wingMeshes.size()], wings);
        m_critters.push_back(c);
    }
}

void Critters::shutdown() {
    for (Critter &c : m_critters) {
        if (c.entity.isValid()) { Bamboo::WorldAPI::destroyEntity(c.entity); }
    }
    m_critters.clear();
    if (m_fireflyMesh.id()) { Bamboo::AssetManagerAPI::deleteMesh(m_fireflyMesh); }
    for (Bamboo::MeshHandle mesh : m_wingMeshes) { Bamboo::AssetManagerAPI::deleteMesh(mesh); }
    m_wingMeshes.clear();
    m_fireflyMesh = Bamboo::MeshHandle();
}

void Critters::respawn(Critter &c, const VoxelWorld &world, glm::vec3 player) {
    const float angle = random() * 6.2831853f;
    const float ring = c.firefly ? RING : NEAR_RING;
    const float distance = 2.5f + random() * (ring - 2.5f);
    c.position = player + glm::vec3(std::cos(angle) * distance, 0.f, std::sin(angle) * distance);
    const int ground = world.surfaceY(static_cast<int>(std::floor(c.position.x)), static_cast<int>(std::floor(c.position.z)));
    c.height = c.firefly ? 0.4f + random() * 2.2f : 0.6f + random() * 1.4f;
    c.position.y = static_cast<float>(ground + 1) + c.height;
    c.velocity = glm::vec3(random() - 0.5f, 0.f, random() - 0.5f);
    c.placed = ground >= 0;
}

void Critters::update(const VoxelWorld &world, glm::vec3 player, float night, float time, float deltaTime) {
    for (Critter &c : m_critters) {
        // The fireflies show from the evening on, the butterflies until it.
        const float presence = c.firefly ? std::fmax(0.f, (night - 0.5f) * 2.f) : std::fmax(0.f, 1.f - night * 1.6f);
        const glm::vec3 offset = c.position - player;
        const float ring = c.firefly ? RING : NEAR_RING;
        if (!c.placed || glm::dot(glm::vec2(offset.x, offset.z), glm::vec2(offset.x, offset.z)) > ring * ring * 1.3f) {
            respawn(c, world, player);
        }
        if (!c.placed || presence <= 0.01f) {
            Bamboo::TransformComponentAPI::setPosition(c.entity, Bamboo::Vec3(0.f, -1000.f, 0.f));
            continue;
        }
        c.phase += deltaTime;
        // A slow wander: the heading turns by a smooth noise of its own.
        const float turn = std::sin(c.phase * 0.7f) * 1.3f + std::sin(c.phase * 1.9f + 1.f) * 0.6f;
        const float speed = c.firefly ? 0.35f : 0.9f;
        glm::vec2 heading(c.velocity.x, c.velocity.z);
        if (glm::length(heading) < 0.01f) { heading = glm::vec2(1.f, 0.f); }
        heading = glm::normalize(heading);
        const float a = turn * deltaTime;
        heading = glm::vec2(heading.x * std::cos(a) - heading.y * std::sin(a), heading.x * std::sin(a) + heading.y * std::cos(a));
        c.velocity = glm::vec3(heading.x, 0.f, heading.y);
        c.position += c.velocity * speed * deltaTime;
        const int ground = world.surfaceY(static_cast<int>(std::floor(c.position.x)), static_cast<int>(std::floor(c.position.z)));
        const float bob = c.firefly ? std::sin(c.phase * 1.3f) * 0.25f : std::abs(std::sin(c.phase * 5.f)) * 0.18f;
        const float targetY = static_cast<float>(ground + 1) + c.height + bob;
        c.position.y += (targetY - c.position.y) * std::fmin(1.f, deltaTime * 2.f);
        Bamboo::TransformComponentAPI::setPosition(c.entity, Bamboo::Vec3(c.position.x, c.position.y, c.position.z));
        if (c.firefly) {
            // A firefly blinks: bright for a while, then almost out.
            const float blink = 0.25f + 0.75f * std::pow(0.5f + 0.5f * std::sin(c.phase * 2.1f + time * 0.3f), 3.f);
            const float s = presence * blink;
            Bamboo::TransformComponentAPI::setScale(c.entity, Bamboo::Vec3(s, s, s));
        } else {
            // The wings beat: the butterfly is flattened across and opened again.
            const float flap = 0.25f + 0.75f * std::abs(std::sin(c.phase * 14.f));
            const float yaw = std::atan2(c.velocity.x, c.velocity.z);
            const glm::quat q = glm::angleAxis(yaw, glm::vec3(0, 1, 0));
            Bamboo::TransformComponentAPI::setRotation(c.entity, Bamboo::Quat(q.x, q.y, q.z, q.w));
            Bamboo::TransformComponentAPI::setScale(c.entity, Bamboo::Vec3(flap * presence, presence, presence));
        }
    }
}

} // namespace nl
