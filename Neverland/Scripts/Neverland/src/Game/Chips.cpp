#include "Game/Chips.hpp"

#include "Generated/Packs.hpp"

#include "World/Mesher.hpp"
#include "World/Models.hpp"

#include <Bamboo/Components/ParticleEmitterComponentAPI.hpp>
#include <Bamboo/WorldAPI.hpp>

#include <algorithm>
#include <cmath>
#include <string>

namespace nl {

namespace {
    constexpr int PER_BLOCK = 14;   // chips of one block
    constexpr int PER_FRAME = 160;  // chips of one frame: an area gives fewer per block
    constexpr float BIT = 0.25f;    // the side of a chip, in tiles: a sixteenth of the picture
    const glm::vec3 LAMP(1.f, 0.86f, 0.66f); // the color of the lamps, as the material of the blocks has it

    glm::vec3 linear(const Palette::Color &c) {
        return glm::vec3(std::pow(c.r, 2.2f), std::pow(c.g, 2.2f), std::pow(c.b, 2.2f));
    }
} // namespace

void Chips::initialize() {
    m_emitters.clear();
    for (int pack = 0; pack < Packs::COUNT; pack++) {
        const std::string tag = pack == 0 ? std::string("Chips") : "Chips " + std::to_string(pack);
        m_emitters.push_back(Bamboo::WorldAPI::findByTag(tag.c_str()));
    }
    m_emitter = m_emitters.front();
    m_left = PER_FRAME;
}

void Chips::setPack(int pack) {
    // A world written before the look came (no emitter of its own): the chips of the first one.
    const bool there = pack >= 0 && pack < static_cast<int>(m_emitters.size()) && m_emitters[static_cast<size_t>(pack)].isValid();
    m_emitter = there ? m_emitters[static_cast<size_t>(pack)] : m_emitters.front();
}

void Chips::update() {
    m_left = PER_FRAME;
}

float Chips::random() {
    m_random = m_random * 1664525u + 1013904223u;
    return static_cast<float>(m_random >> 8) / static_cast<float>(1u << 24);
}

void Chips::burst(const VoxelWorld &world, glm::ivec3 cell, const Cell &was, glm::vec3 skyLight, float lampLight) {
    if (!m_emitter.isValid() || was.isAir() || m_left <= 0) { return; }
    const BlockInfo &info = Blocks::info(was.kind);
    // The light of the place: the brightest of the cell and the cells around it — a block that
    // filled its cell had none of its own.
    int sky = 0, lamp = 0;
    const glm::ivec3 around[7] = {{0, 0, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
    for (const glm::ivec3 &offset : around) {
        const Cell near = world.get(cell.x + offset.x, cell.y + offset.y, cell.z + offset.z);
        sky = std::max(sky, static_cast<int>(near.sky));
        lamp = std::max(lamp, static_cast<int>(near.lamp));
    }
    const glm::vec3 light = skyLight * (static_cast<float>(sky) / 15.f) + LAMP * (lampLight * static_cast<float>(lamp) / 15.f);
    // A painted thing breaks into chips of its paint (the twin of its tile, as the mesher draws it).
    const bool painted = was.paint != 0 && info.paintable;
    const glm::vec3 paint = painted ? linear(Palette::color(was.paint)) : glm::vec3(1.f);

    // What the thing is made of: the tiles of a block, or — furniture — the colors of its model
    // over the white tile.
    const Models::Data *model = info.shape == Shape::Model ? &Models::get(info.model) : nullptr;
    if (model != nullptr && model->vertices.empty()) { model = nullptr; }
    // The chips fill the box of the thing: a slab gives them from its half, a flower from its stem.
    Box box{glm::vec3(0.1f), glm::vec3(0.9f)};
    if (info.shape == Shape::Model) {
        box = Models::cellBounds(was.kind);
    } else if (was.shape() == Shape::Slab || was.shape() == Shape::Carpet) {
        const float height = was.shape() == Shape::Slab ? 0.5f : 0.1f;
        box.min.y = was.flipped() ? 1.f - height : 0.f;
        box.max.y = was.flipped() ? 1.f : height;
    }

    const int count = std::min(m_left, info.shape == Shape::Cross ? PER_BLOCK / 2 : PER_BLOCK);
    m_left -= count;
    for (int i = 0; i < count; i++) {
        const glm::vec3 at = glm::vec3(cell) + glm::mix(box.min, box.max, glm::vec3(random(), random(), random()));
        glm::vec3 color = paint;
        uint8_t tile = Atlas::WHITE;
        float bit = 0.f; // the white tile is one color: its middle
        if (model != nullptr) {
            const Models::Vertex &vertex = model->vertices[static_cast<size_t>(random() * static_cast<float>(model->vertices.size())) % model->vertices.size()];
            const bool takesPaint = painted && vertex.part == Models::Part::Paint;
            color = takesPaint ? paint * vertex.tone : vertex.color;
            if (vertex.tile != Atlas::WHITE) {
                // A bit of the picture the face shows: of the canvas, of the door.
                tile = takesPaint ? Atlas::PAINT_TWIN[vertex.tile] : vertex.tile;
                bit = BIT;
                if (!takesPaint) { color = glm::vec3(1.f); }
            }
        } else {
            // Mostly the sides, now and then the top: grass breaks into earth with some green.
            tile = random() < 0.3f ? info.top : info.side;
            if (painted) { tile = Atlas::PAINT_TWIN[tile]; }
            bit = BIT;
        }
        float u0, v0, u1, v1;
        Mesher::tileRect(tile, u0, v0, u1, v1);
        Bamboo::ParticleEmitterComponentAPI::TextureRect rect;
        rect.width = (u1 - u0) * bit;
        rect.height = (v1 - v0) * bit;
        rect.x = bit > 0.f ? u0 + (u1 - u0) * (1.f - bit) * random() : (u0 + u1) * 0.5f;
        rect.y = bit > 0.f ? v0 + (v1 - v0) * (1.f - bit) * random() : (v0 + v1) * 0.5f;
        const glm::vec3 tint = color * light;
        Bamboo::ParticleEmitterComponentAPI::emitAt(m_emitter, Bamboo::Vec3(at.x, at.y, at.z), 1, Bamboo::Vec4(tint.x, tint.y, tint.z, 1.f), rect);
    }
}

} // namespace nl
