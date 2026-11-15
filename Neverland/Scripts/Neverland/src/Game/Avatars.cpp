#include "Game/Avatars.hpp"

#include "Game/Player.hpp"
#include "World/Mesher.hpp"

#include <Bamboo/Assets/AssetManagerAPI.hpp>
#include <Bamboo/Assets/MeshAPI.hpp>
#include <Bamboo/Components/MeshComponentAPI.hpp>
#include <Bamboo/Components/TransformComponentAPI.hpp>
#include <Bamboo/EntityAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <glm/gtc/quaternion.hpp>

#include <algorithm>
#include <cmath>
#include <utility>

namespace nl {

namespace Animals {
    const char *name(uint8_t animal) {
        static const char *names[COUNT] = {"Bunny", "Fox", "Bear", "Cat", "Owl", "Deer"};
        if (animal == PET) { return "Tomi"; }
        return animal < COUNT ? names[animal] : "Friend";
    }
} // namespace Animals

namespace {

    struct Look {
        glm::vec3 fur;
        glm::vec3 belly;
        glm::vec3 ear;
    };

    Look lookOf(uint8_t animal) {
        switch (animal) {
            case 0: return {{0.97f, 0.93f, 0.92f}, {1.f, 1.f, 1.f}, {0.98f, 0.72f, 0.78f}};    // bunny
            case 1: return {{0.93f, 0.52f, 0.25f}, {1.f, 0.95f, 0.88f}, {0.98f, 0.86f, 0.76f}}; // fox
            case 2: return {{0.58f, 0.40f, 0.28f}, {0.80f, 0.64f, 0.50f}, {0.46f, 0.31f, 0.21f}}; // bear
            case 3: return {{0.72f, 0.70f, 0.74f}, {0.96f, 0.93f, 0.90f}, {0.95f, 0.70f, 0.72f}}; // cat
            case 4: return {{0.78f, 0.66f, 0.50f}, {0.97f, 0.91f, 0.78f}, {0.55f, 0.43f, 0.31f}}; // owl
            default: return {{0.80f, 0.58f, 0.38f}, {0.98f, 0.92f, 0.82f}, {0.95f, 0.88f, 0.75f}}; // deer
        }
    }

    glm::vec3 linear(glm::vec3 c) {
        return glm::vec3(std::pow(c.x, 2.2f), std::pow(c.y, 2.2f), std::pow(c.z, 2.2f));
    }

    // Boxes in meters, colored by their vertices over the white tile of the atlas.
    class BoxMesh {
    public:
        void box(glm::vec3 mn, glm::vec3 mx, glm::vec3 color) {
            float u0, v0, u1, v1;
            Mesher::tileRect(Atlas::WHITE, u0, v0, u1, v1);
            const Bamboo::Vec2 uv((u0 + u1) * 0.5f, (v0 + v1) * 0.5f);
            const glm::vec3 c = linear(color);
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
                    // The light of the place: none of the lamps, all of the sky, until told.
                    v.color = Bamboo::Vec4(c.x, c.y, c.z, lamp);
                    v.light = 1.f;
                    v.id = 0;
                    data.vertices.push_back(v);
                }
                data.indices.insert(data.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
            }
        }
        Bamboo::MeshData data;
        float lamp = 0.f;
    };

    void relight(Bamboo::MeshData &data, float sky, float lamp) {
        for (Bamboo::Vertex &v : data.vertices) {
            v.color.w = lamp;
            v.light = sky;
        }
    }

    Bamboo::EntityHandle part(const char *name, Bamboo::MeshHandle mesh, Bamboo::MaterialHandle material) {
        Bamboo::EntityHandle e = Bamboo::WorldAPI::createEntity(name);
        Bamboo::EntityAPI::addComponent(e, Bamboo::ComponentType::MESH_COMPONENT);
        Bamboo::MeshComponentAPI::setMaterial(e, material);
        Bamboo::MeshComponentAPI::setMesh(e, mesh);
        return e;
    }

    void place(Bamboo::EntityHandle e, glm::vec3 position, glm::quat rotation) {
        Bamboo::TransformComponentAPI::setPosition(e, Bamboo::Vec3(position.x, position.y, position.z));
        Bamboo::TransformComponentAPI::setRotation(e, Bamboo::Quat(rotation.x, rotation.y, rotation.z, rotation.w));
    }

} // namespace

void Avatars::initialize(Bamboo::MaterialHandle material) {
    m_material = material;
    // What rises over a head is a picture of little cubes, seven across, facing +Z: `X` a cube
    // of its color, `o` one of its shine.
    const auto pixels = [](const char *const *rows, int count, glm::vec3 color, glm::vec3 shine) {
        BoxMesh mesh;
        mesh.lamp = 0.6f; // it glows a little by itself: it is seen at night too
        const float pixel = 0.055f;
        for (int r = 0; r < count; r++) {
            for (int c = 0; c < 7; c++) {
                if (rows[r][c] == '.') { continue; }
                const float x = (static_cast<float>(c) - 3.5f) * pixel, y = (static_cast<float>(count) * 0.5f - 0.5f - static_cast<float>(r)) * pixel;
                mesh.box({x, y, -pixel * 0.5f}, {x + pixel, y + pixel, pixel * 0.5f}, rows[r][c] == 'o' ? shine : color);
            }
        }
        const Bamboo::MeshHandle handle = Bamboo::AssetManagerAPI::createMesh();
        Bamboo::MeshAPI::update(handle, mesh.data);
        return handle;
    };
    static const char *const heart[6] = {".XX.XX.", "XooXXXX", "XoXXXXX", ".XXXXX.", "..XXX..", "...X..."};
    m_heartMesh = pixels(heart, 6, glm::vec3(0.96f, 0.36f, 0.5f), glm::vec3(1.f, 0.8f, 0.86f));
    static const char *const star[7] = {"...X...", "...o...", "XooXXXX", ".XXXXX.", "..XXX..", ".XX.XX.", ".X...X."};
    m_starMesh = pixels(star, 7, glm::vec3(1.f, 0.78f, 0.26f), glm::vec3(1.f, 0.93f, 0.62f));
}

void Avatars::shutdown() {
    for (Figure &f : m_figures) { destroy(f); }
    m_figures.clear();
    for (Risen &r : m_risen) { Bamboo::WorldAPI::destroyEntity(r.entity); }
    m_risen.clear();
    for (Bamboo::MeshHandle *mesh : {&m_heartMesh, &m_starMesh}) {
        if (mesh->id()) { Bamboo::AssetManagerAPI::deleteMesh(*mesh); }
        *mesh = Bamboo::MeshHandle();
    }
}

void Avatars::rise(uint8_t player, Rising what) {
    for (int i = 0; i < 3; i++) {
        Risen r;
        r.player = player;
        r.age = -0.25f * static_cast<float>(i);
        r.drift = (static_cast<float>(i) - 1.f) * 0.25f;
        r.entity = what == Rising::Heart ? part("Heart", m_heartMesh, m_material) : part("Star", m_starMesh, m_material);
        Bamboo::TransformComponentAPI::setPosition(r.entity, Bamboo::Vec3(0.f, -1000.f, 0.f));
        m_risen.push_back(r);
    }
}

void Avatars::destroy(Figure &figure) {
    for (Bamboo::EntityHandle e : {figure.body, figure.legLeft, figure.legRight, figure.armLeft, figure.armRight}) {
        if (e.isValid()) { Bamboo::WorldAPI::destroyEntity(e); }
    }
    for (Bamboo::MeshHandle m : {figure.bodyMesh, figure.legMesh, figure.armMesh}) {
        if (m.id()) { Bamboo::AssetManagerAPI::deleteMesh(m); }
    }
    figure = Figure();
}

void Avatars::buildPet(Figure &figure) {
    // Tomi: a black cat with long soft fur and amber eyes, on four legs, looking at −Z. He is
    // black all over, so his shape is told by his fur: the ruff around his neck, his cheeks, the
    // long hair of his belly and the plume of his tail are a shade lighter than the coat.
    const glm::vec3 coat(0.15f, 0.135f, 0.14f), fluff(0.25f, 0.222f, 0.228f), deep(0.085f, 0.078f, 0.082f),
        amber(0.96f, 0.72f, 0.16f), pupil(0.02f, 0.02f, 0.02f), glint(1.f, 1.f, 1.f), ear(0.3f, 0.2f, 0.22f), nose(0.2f, 0.15f, 0.15f);
    BoxMesh body;
    body.box({-0.125f, 0.14f, -0.2f}, {0.125f, 0.34f, 0.22f}, coat);   // the body
    body.box({-0.137f, 0.115f, -0.15f}, {0.137f, 0.21f, 0.19f}, fluff); // the long hair of the belly and the sides
    body.box({-0.105f, 0.34f, -0.14f}, {0.105f, 0.365f, 0.18f}, coat);  // the back, a little round
    body.box({-0.155f, 0.19f, -0.26f}, {0.155f, 0.4f, -0.17f}, fluff);  // the ruff around the neck
    body.box({-0.11f, 0.125f, -0.29f}, {0.11f, 0.27f, -0.2f}, fluff);   // the chest
    body.box({-0.14f, 0.24f, -0.45f}, {0.14f, 0.47f, -0.23f}, coat);    // the head
    body.box({-0.168f, 0.25f, -0.43f}, {-0.14f, 0.35f, -0.27f}, fluff); // the cheeks
    body.box({0.14f, 0.25f, -0.43f}, {0.168f, 0.35f, -0.27f}, fluff);
    body.box({-0.055f, 0.265f, -0.462f}, {0.055f, 0.33f, -0.45f}, deep); // the muzzle
    body.box({-0.016f, 0.31f, -0.468f}, {0.016f, 0.332f, -0.462f}, nose);
    for (const float side : {-1.f, 1.f}) {
        // An eye: amber, with a wide dark pupil and a spark of light in it.
        const auto x = [side](float a, float b) { return std::pair<float, float>(std::min(side * a, side * b), std::max(side * a, side * b)); };
        const auto [e0, e1] = x(0.034f, 0.108f);
        body.box({e0, 0.345f, -0.456f}, {e1, 0.412f, -0.45f}, amber);
        const auto [p0, p1] = x(0.056f, 0.088f);
        body.box({p0, 0.35f, -0.459f}, {p1, 0.407f, -0.456f}, pupil);
        const auto [g0, g1] = x(0.076f, 0.09f);
        body.box({g0, 0.39f, -0.461f}, {g1, 0.403f, -0.459f}, glint);
        // An ear: wide below, a point above, a tuft of hair in it.
        const auto [a0, a1] = x(0.045f, 0.138f);
        body.box({a0, 0.47f, -0.38f}, {a1, 0.525f, -0.3f}, coat);
        const auto [b0, b1] = x(0.07f, 0.128f);
        body.box({b0, 0.525f, -0.37f}, {b1, 0.57f, -0.31f}, coat);
        const auto [c0, c1] = x(0.066f, 0.118f);
        body.box({c0, 0.478f, -0.386f}, {c1, 0.53f, -0.38f}, ear);
        const auto [d0, d1] = x(0.05f, 0.075f);
        body.box({d0, 0.47f, -0.392f}, {d1, 0.505f, -0.386f}, fluff);
    }
    // The tail: a plume, up and a little back.
    body.box({-0.045f, 0.25f, 0.2f}, {0.045f, 0.36f, 0.33f}, coat);
    body.box({-0.06f, 0.33f, 0.28f}, {0.06f, 0.5f, 0.41f}, coat);
    body.box({-0.07f, 0.47f, 0.31f}, {0.07f, 0.62f, 0.45f}, fluff);
    body.box({-0.05f, 0.6f, 0.34f}, {0.05f, 0.67f, 0.43f}, coat);
    BoxMesh leg;
    leg.box({-0.045f, -0.14f, -0.045f}, {0.045f, 0.f, 0.045f}, coat);
    leg.box({-0.05f, -0.14f, -0.06f}, {0.05f, -0.105f, 0.045f}, fluff); // a paw
    figure.bodyData = std::move(body.data);
    figure.legData = std::move(leg.data);
    figure.bodyMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(figure.bodyMesh, figure.bodyData);
    figure.legMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(figure.legMesh, figure.legData);
    figure.body = part("Pet", figure.bodyMesh, m_material);
    figure.legLeft = part("Pet Leg", figure.legMesh, m_material);
    figure.legRight = part("Pet Leg", figure.legMesh, m_material);
    figure.armLeft = part("Pet Leg", figure.legMesh, m_material);
    figure.armRight = part("Pet Leg", figure.legMesh, m_material);
}

void Avatars::build(Figure &figure, uint8_t animal) {
    const uint8_t id = figure.id;
    destroy(figure);
    figure.id = id;
    figure.animal = animal;
    if (animal == Animals::PET) {
        buildPet(figure);
        return;
    }
    const Look look = lookOf(animal);
    const glm::vec3 dark(0.16f, 0.12f, 0.12f), blush(1.f, 0.66f, 0.7f);
    // The body and the head, looking at −Z; the feet at the origin.
    BoxMesh body;
    body.box({-0.24f, 0.46f, -0.16f}, {0.24f, 1.02f, 0.16f}, look.fur);
    body.box({-0.16f, 0.52f, -0.17f}, {0.16f, 0.9f, -0.16f}, look.belly);
    body.box({-0.25f, 1.02f, -0.22f}, {0.25f, 1.48f, 0.22f}, look.fur);
    body.box({-0.15f, 1.06f, -0.235f}, {0.15f, 1.2f, -0.22f}, look.belly); // the muzzle
    body.box({-0.13f, 1.26f, -0.235f}, {-0.07f, 1.33f, -0.22f}, dark);    // the eyes
    body.box({0.07f, 1.26f, -0.235f}, {0.13f, 1.33f, -0.22f}, dark);
    body.box({-0.03f, 1.17f, -0.245f}, {0.03f, 1.21f, -0.235f}, dark); // the nose
    body.box({-0.22f, 1.14f, -0.232f}, {-0.15f, 1.19f, -0.22f}, blush);
    body.box({0.15f, 1.14f, -0.232f}, {0.22f, 1.19f, -0.22f}, blush);
    switch (animal) {
        case 0: // long ears
            body.box({-0.17f, 1.48f, -0.04f}, {-0.07f, 1.86f, 0.05f}, look.fur);
            body.box({0.07f, 1.48f, -0.04f}, {0.17f, 1.86f, 0.05f}, look.fur);
            body.box({-0.15f, 1.52f, -0.05f}, {-0.09f, 1.82f, -0.04f}, look.ear);
            body.box({0.09f, 1.52f, -0.05f}, {0.15f, 1.82f, -0.04f}, look.ear);
            body.box({-0.08f, 0.55f, 0.16f}, {0.08f, 0.7f, 0.26f}, look.belly); // a round tail
            break;
        case 1: // pointy ears with dark tips and a big tail
            body.box({-0.24f, 1.48f, -0.05f}, {-0.1f, 1.62f, 0.06f}, look.fur);
            body.box({0.1f, 1.48f, -0.05f}, {0.24f, 1.62f, 0.06f}, look.fur);
            body.box({-0.21f, 1.62f, -0.04f}, {-0.13f, 1.7f, 0.05f}, {0.3f, 0.2f, 0.16f});
            body.box({0.13f, 1.62f, -0.04f}, {0.21f, 1.7f, 0.05f}, {0.3f, 0.2f, 0.16f});
            body.box({-0.2f, 1.5f, -0.06f}, {-0.14f, 1.58f, -0.05f}, look.ear);
            body.box({0.14f, 1.5f, -0.06f}, {0.2f, 1.58f, -0.05f}, look.ear);
            body.box({-0.1f, 0.5f, 0.16f}, {0.1f, 0.7f, 0.5f}, look.fur);
            body.box({-0.08f, 0.52f, 0.5f}, {0.08f, 0.68f, 0.6f}, look.belly);
            break;
        case 2: // round ears
            body.box({-0.26f, 1.42f, -0.03f}, {-0.12f, 1.56f, 0.06f}, look.ear);
            body.box({0.12f, 1.42f, -0.03f}, {0.26f, 1.56f, 0.06f}, look.ear);
            break;
        case 3: // triangle ears and a thin tail
            body.box({-0.22f, 1.48f, -0.04f}, {-0.1f, 1.6f, 0.05f}, look.fur);
            body.box({0.1f, 1.48f, -0.04f}, {0.22f, 1.6f, 0.05f}, look.fur);
            body.box({-0.04f, 0.55f, 0.16f}, {0.04f, 0.63f, 0.46f}, look.fur);
            body.box({-0.04f, 0.63f, 0.4f}, {0.04f, 0.95f, 0.46f}, look.fur);
            break;
        case 4: // tufts and a wide belly
            body.box({-0.25f, 1.48f, -0.02f}, {-0.15f, 1.6f, 0.06f}, look.ear);
            body.box({0.15f, 1.48f, -0.02f}, {0.25f, 1.6f, 0.06f}, look.ear);
            body.box({-0.2f, 0.5f, -0.18f}, {0.2f, 0.95f, -0.16f}, look.belly);
            body.box({-0.04f, 1.18f, -0.25f}, {0.04f, 1.24f, -0.235f}, {0.95f, 0.75f, 0.3f}); // the beak
            break;
        default: // little antlers
            body.box({-0.2f, 1.48f, -0.02f}, {-0.16f, 1.72f, 0.02f}, look.ear);
            body.box({0.16f, 1.48f, -0.02f}, {0.2f, 1.72f, 0.02f}, look.ear);
            body.box({-0.3f, 1.62f, -0.02f}, {-0.16f, 1.66f, 0.02f}, look.ear);
            body.box({0.16f, 1.62f, -0.02f}, {0.3f, 1.66f, 0.02f}, look.ear);
            body.box({-0.26f, 1.38f, -0.03f}, {-0.2f, 1.46f, 0.05f}, look.fur);
            body.box({0.2f, 1.38f, -0.03f}, {0.26f, 1.46f, 0.05f}, look.fur);
            break;
    }
    // A leg hangs from the hip (its origin), an arm from the shoulder.
    BoxMesh leg;
    leg.box({-0.08f, -0.46f, -0.09f}, {0.08f, 0.f, 0.09f}, look.fur);
    leg.box({-0.085f, -0.46f, -0.11f}, {0.085f, -0.4f, 0.09f}, look.belly);
    BoxMesh arm;
    arm.box({-0.06f, -0.42f, -0.06f}, {0.06f, 0.f, 0.06f}, look.fur);
    arm.box({-0.065f, -0.42f, -0.065f}, {0.065f, -0.36f, 0.065f}, look.belly);

    figure.bodyData = std::move(body.data);
    figure.legData = std::move(leg.data);
    figure.armData = std::move(arm.data);
    figure.bodyMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(figure.bodyMesh, figure.bodyData);
    figure.legMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(figure.legMesh, figure.legData);
    figure.armMesh = Bamboo::AssetManagerAPI::createMesh();
    Bamboo::MeshAPI::update(figure.armMesh, figure.armData);
    figure.body = part("Avatar", figure.bodyMesh, m_material);
    figure.legLeft = part("Avatar Leg", figure.legMesh, m_material);
    figure.legRight = part("Avatar Leg", figure.legMesh, m_material);
    figure.armLeft = part("Avatar Arm", figure.armMesh, m_material);
    figure.armRight = part("Avatar Arm", figure.armMesh, m_material);
}

void Avatars::light(Figure &figure, const VoxelWorld &world, glm::vec3 chest, float deltaTime) {
    float sky = 1.f, lamp = 0.f;
    Mesher::lightAt(world, chest, sky, lamp);
    // The light follows the place softly — a step from the sun into a room is not a flick — and
    // goes into the meshes when it has moved enough to be seen.
    const float blend = figure.shownSky < 0.f ? 1.f : std::min(1.f, deltaTime * 6.f);
    figure.sky += (sky - figure.sky) * blend;
    figure.lamp += (lamp - figure.lamp) * blend;
    if (std::abs(figure.sky - figure.shownSky) < 0.03f && std::abs(figure.lamp - figure.shownLamp) < 0.03f) { return; }
    figure.shownSky = figure.sky;
    figure.shownLamp = figure.lamp;
    const std::pair<Bamboo::MeshHandle, Bamboo::MeshData *> meshes[] = {
        {figure.bodyMesh, &figure.bodyData}, {figure.legMesh, &figure.legData}, {figure.armMesh, &figure.armData}};
    for (const auto &[mesh, data] : meshes) {
        if (!mesh.id() || data->vertices.empty()) { continue; }
        relight(*data, figure.sky, figure.lamp);
        Bamboo::MeshAPI::update(mesh, *data);
    }
}

void Avatars::update(const VoxelWorld &world, const std::vector<RemotePlayer> &players, float time, float deltaTime, float viewerYaw) {
    // They rise from the head of their player over two seconds, swaying, and shrink away.
    for (Risen &h : m_risen) {
        h.age += deltaTime;
        const auto player = std::find_if(players.begin(), players.end(), [&](const RemotePlayer &p) { return p.id == h.player; });
        if (h.age < 0.f || player == players.end()) { continue; }
        const float t = h.age / 2.f;
        // Over the head: of a player — two meters up, of the cat — where a hand strokes him.
        const float head = player->avatar == Animals::PET ? 0.7f : 2.f;
        const glm::vec3 at = player->position + glm::vec3(h.drift + 0.08f * std::sin(t * 8.f + h.drift * 10.f), head + 1.4f * t, 0.f);
        const glm::quat facing = glm::angleAxis(viewerYaw, glm::vec3(0, 1, 0));
        place(h.entity, at, facing);
        const float s = std::max(0.05f, 1.f - t * t);
        Bamboo::TransformComponentAPI::setScale(h.entity, Bamboo::Vec3(s, s, s));
    }
    std::erase_if(m_risen, [](const Risen &h) {
        if (h.age < 2.f) { return false; }
        Bamboo::WorldAPI::destroyEntity(h.entity);
        return true;
    });
    // A figure per player; a player that left takes its figure along.
    for (auto it = m_figures.begin(); it != m_figures.end();) {
        const bool present = std::any_of(players.begin(), players.end(), [&](const RemotePlayer &p) { return p.id == it->id; });
        if (present) {
            ++it;
            continue;
        }
        destroy(*it);
        it = m_figures.erase(it);
    }
    for (const RemotePlayer &p : players) {
        auto it = std::find_if(m_figures.begin(), m_figures.end(), [&](const Figure &f) { return f.id == p.id; });
        if (it == m_figures.end()) {
            Figure f;
            f.id = p.id;
            m_figures.push_back(f);
            it = std::prev(m_figures.end());
        }
        if (it->animal != p.avatar) {
            build(*it, p.avatar);
            it->lastWalked = p.walked;
        }
        light(*it, world, p.position + glm::vec3(0.f, p.avatar == Animals::PET ? 0.3f : 0.9f, 0.f), deltaTime);
        // Walking swings the legs and the arms by the distance; standing still they come to rest.
        // A flying figure floats with its legs together.
        const float walked = p.walked - it->lastWalked;
        const float speed = deltaTime > 0.f ? walked / deltaTime : 0.f;
        it->lastWalked = p.walked;
        const float target = p.flying ? 0.f : std::min(1.f, speed / 2.5f);
        it->stride += (target - it->stride) * std::min(1.f, deltaTime * 8.f);
        // A run is longer and wider steps, not twice as many.
        const float run = std::clamp(speed / Player::WALK_SPEED - 1.f, 0.f, 1.f);
        const bool pet = p.avatar == Animals::PET;
        // Tomi takes quick small steps; past a trot they get longer, not quicker — a gallop.
        it->phase += pet ? walked * 9.f / std::max(1.f, speed / 3.2f) : walked * 5.f / (1.f + 0.5f * run);
        const float swing = std::sin(it->phase) * (0.6f + 0.25f * run) * it->stride;
        const float bob = p.flying ? std::sin(time * 2.f) * 0.05f
                          : pet    ? std::abs(std::sin(it->phase * 0.5f)) * 0.02f * it->stride
                                   : std::abs(std::sin(it->phase)) * 0.04f * it->stride;
        const glm::quat turn = glm::angleAxis(p.yaw, glm::vec3(0, 1, 0));
        const glm::vec3 base = p.position + glm::vec3(0.f, bob, 0.f);
        const auto at = [&](glm::vec3 local) { return base + turn * local; };
        if (pet) {
            if (p.resting) {
                // Asleep he is a loaf: on his belly, the legs under him, breathing.
                const float breath = 1.f + 0.04f * std::sin(time * 2.4f);
                place(it->body, base - glm::vec3(0.f, 0.12f, 0.f), turn);
                Bamboo::TransformComponentAPI::setScale(it->body, Bamboo::Vec3(1.f, breath, 1.f));
                for (Bamboo::EntityHandle leg : {it->legLeft, it->legRight, it->armLeft, it->armRight}) {
                    Bamboo::TransformComponentAPI::setPosition(leg, Bamboo::Vec3(0.f, -1000.f, 0.f));
                }
                continue;
            }
            Bamboo::TransformComponentAPI::setScale(it->body, Bamboo::Vec3(1.f, 1.f, 1.f));
            place(it->body, base, turn);
            // Four legs: the pairs across from each other step together.
            const float step = std::sin(it->phase) * 0.7f * it->stride;
            place(it->legLeft, at({-0.072f, 0.14f, 0.13f}), turn * glm::angleAxis(step, glm::vec3(1, 0, 0)));
            place(it->legRight, at({0.072f, 0.14f, 0.13f}), turn * glm::angleAxis(-step, glm::vec3(1, 0, 0)));
            place(it->armLeft, at({-0.072f, 0.14f, -0.13f}), turn * glm::angleAxis(-step, glm::vec3(1, 0, 0)));
            place(it->armRight, at({0.072f, 0.14f, -0.13f}), turn * glm::angleAxis(step, glm::vec3(1, 0, 0)));
            continue;
        }
        if (p.seat > 0.f) {
            // On a seat: the hips on it, the legs forward, the hands on the knees.
            const glm::vec3 seated = p.position + glm::vec3(0.f, p.seat - 0.46f, 0.f);
            const auto on = [&](glm::vec3 local) { return seated + turn * local; };
            const glm::quat forward = turn * glm::angleAxis(1.5707963f, glm::vec3(1, 0, 0));
            place(it->body, seated, turn);
            place(it->legLeft, on({-0.11f, 0.46f, 0.f}), forward);
            place(it->legRight, on({0.11f, 0.46f, 0.f}), forward);
            place(it->armLeft, on({-0.3f, 0.98f, 0.f}), turn * glm::angleAxis(0.5f, glm::vec3(1, 0, 0)));
            place(it->armRight, on({0.3f, 0.98f, 0.f}), turn * glm::angleAxis(0.5f, glm::vec3(1, 0, 0)));
            continue;
        }
        place(it->body, base, turn);
        place(it->legLeft, at({-0.11f, 0.46f, 0.f}), turn * glm::angleAxis(swing, glm::vec3(1, 0, 0)));
        place(it->legRight, at({0.11f, 0.46f, 0.f}), turn * glm::angleAxis(-swing, glm::vec3(1, 0, 0)));
        place(it->armLeft, at({-0.3f, 0.98f, 0.f}), turn * glm::angleAxis(-swing * 0.8f, glm::vec3(1, 0, 0)));
        place(it->armRight, at({0.3f, 0.98f, 0.f}), turn * glm::angleAxis(swing * 0.8f, glm::vec3(1, 0, 0)));
    }
}

} // namespace nl
