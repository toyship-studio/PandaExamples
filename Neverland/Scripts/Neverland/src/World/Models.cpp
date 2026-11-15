#include "World/Models.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace nl::Models {

namespace {
    std::array<Data, Model::COUNT> &store() {
        static std::array<Data, Model::COUNT> data;
        return data;
    }
} // namespace

Part partOf(float alpha) {
    if (alpha >= 0.9f) { return Part::Fixed; }
    if (alpha >= 0.6f) { return Part::Paint; }
    if (alpha >= 0.35f) { return Part::Glow; }
    if (alpha >= 0.18f) { return Part::Glass; }
    return Part::Fire;
}

void pictureOf(float u, float v, uint8_t &tile, glm::vec2 &uv) {
    const int number = static_cast<int>(std::floor(u));
    if (number <= 0 || number >= Model::PICTURE_COUNT) {
        tile = Atlas::WHITE;
        uv = glm::vec2(0.f);
        return;
    }
    tile = Model::PICTURES[number];
    uv = glm::vec2(u - static_cast<float>(number), std::clamp(v, 0.f, 1.f));
}

void set(Model::Id id, std::vector<Vertex> fileVertices, std::vector<uint32_t> indices) {
    if (id < 0 || id >= Model::COUNT) { return; }
    Data &data = store()[static_cast<size_t>(id)];
    glm::vec3 mn(1e9f), mx(-1e9f);
    // The lightest of the flat painted colors of the model is the paint itself; the others are
    // its shades. A picture that takes paint has its light and dark in the tile.
    const auto lightness = [](const Vertex &v) { return std::max(v.color.r, std::max(v.color.g, v.color.b)); };
    float lightest = 0.f;
    for (const Vertex &v : fileVertices) {
        if (v.part == Part::Paint && v.tile == Atlas::WHITE) { lightest = std::max(lightest, lightness(v)); }
    }
    for (Vertex &v : fileVertices) {
        // The file → the cell: half a turn around the vertical axis and half a cell aside.
        v.position = glm::vec3(0.5f - v.position.x, v.position.y, 0.5f - v.position.z);
        v.normal = glm::vec3(-v.normal.x, v.normal.y, -v.normal.z);
        v.tone = v.part == Part::Paint && v.tile == Atlas::WHITE && lightest > 0.f ? lightness(v) / lightest : 1.f;
        mn = glm::min(mn, v.position);
        mx = glm::max(mx, v.position);
    }
    data.vertices = std::move(fileVertices);
    data.indices = std::move(indices);
    data.bounds = data.vertices.empty() ? Box{glm::vec3(0.f), glm::vec3(1.f)} : Box{mn, mx};
}

const Data &get(Model::Id id) {
    static const Data empty;
    if (id < 0 || id >= Model::COUNT) { return empty; }
    return store()[static_cast<size_t>(id)];
}

Box cellBounds(Kind kind) {
    const BlockInfo &info = Blocks::info(kind);
    Box box = get(info.model).bounds;
    const glm::vec3 shift(0.f, static_cast<float>(info.partY), static_cast<float>(info.partZ));
    box.min = glm::clamp(box.min - shift, glm::vec3(0.f), glm::vec3(1.f));
    box.max = glm::clamp(box.max - shift, glm::vec3(0.f), glm::vec3(1.f));
    // A model that is not there, or does not reach this cell: the whole cell, so it can be taken away.
    if (box.max.x - box.min.x < 0.02f || box.max.y - box.min.y < 0.02f || box.max.z - box.min.z < 0.02f) {
        return {glm::vec3(0.f), glm::vec3(1.f)};
    }
    return box;
}

} // namespace nl::Models
