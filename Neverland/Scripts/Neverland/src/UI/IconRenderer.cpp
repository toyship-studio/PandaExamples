#include "UI/IconRenderer.hpp"

#include "World/Figures.hpp"
#include "World/IslandGenerator.hpp"
#include "World/Mesher.hpp"
#include "World/Shapes.hpp"

#include <Bamboo/Assets/TextureAPI.hpp>
#include <Bamboo/UI/TextureAPI.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <map>

namespace nl {

namespace {
    constexpr int SUPER = 2;        // the icon is drawn at twice its size and averaged: smooth edges
    constexpr float FILL = 0.84f;   // a block fills this much of its icon
    constexpr float SCENE_FILL = 0.96f; // and an island of its picture
} // namespace

namespace {
    std::shared_ptr<const IconRenderer::AtlasPixels> pixelsOf(const Bamboo::TextureAPI::TexturePixelsRGBA8 &texture) {
        auto atlas = std::make_shared<IconRenderer::AtlasPixels>();
        atlas->pixels = texture.pixels;
        atlas->width = texture.width;
        atlas->height = texture.height;
        return atlas;
    }
} // namespace

bool IconRenderer::initialize(Bamboo::TextureHandle atlas, Bamboo::TextureHandle sheet) {
    const Bamboo::TextureAPI::TexturePixelsRGBA8 blocks = Bamboo::TextureAPI::readPixelsRGBA8(atlas);
    if (blocks) { m_atlas = pixelsOf(blocks); }
    const Bamboo::TextureAPI::TexturePixelsRGBA8 signs = Bamboo::TextureAPI::readPixelsRGBA8(sheet);
    if (signs) {
        m_sheetWidth = signs.width;
        m_sheetHeight = signs.height;
        m_sheet = signs.pixels;
    }
    return blocks && signs;
}

bool IconRenderer::setAtlas(Bamboo::TextureHandle atlas) {
    const Bamboo::TextureAPI::TexturePixelsRGBA8 blocks = Bamboo::TextureAPI::readPixelsRGBA8(atlas);
    if (!blocks) { return false; }
    // A picture of an island that is being drawn keeps the atlas it began with.
    m_atlas = pixelsOf(blocks);
    for (auto &[key, texture] : m_icons) { Bamboo::UI::destroyTexture(texture); }
    m_icons.clear();
    return true;
}

PandaUI::TextureHandle IconRenderer::iconWith(Bamboo::TextureHandle atlas, const Cell &cell) {
    const uint64_t key = (static_cast<uint64_t>(atlas.id()) << 32) | static_cast<uint64_t>(cell.kind) |
                         (static_cast<uint64_t>(cell.shapeId) << 8) | (static_cast<uint64_t>(cell.paint) << 16);
    const auto found = m_others.find(key);
    if (found != m_others.end()) { return found->second; }
    const Bamboo::TextureAPI::TexturePixelsRGBA8 blocks = Bamboo::TextureAPI::readPixelsRGBA8(atlas);
    if (!blocks) { return PandaUI::TextureHandle(); }
    // Drawn as every picture of a block is, from the other atlas.
    std::vector<uint8_t> pixels;
    rasterize(*pixelsOf(blocks), cell, pixels);
    PandaUI::TextureHandle texture = Bamboo::UI::createTextureRGBA8(pixels.data(), SIZE, SIZE);
    m_others[key] = texture;
    return texture;
}

void IconRenderer::shutdown() {
    for (auto &[key, texture] : m_others) { Bamboo::UI::destroyTexture(texture); }
    m_others.clear();
    for (auto &[key, texture] : m_icons) { Bamboo::UI::destroyTexture(texture); }
    m_icons.clear();
    for (auto &[key, texture] : m_signs) { Bamboo::UI::destroyTexture(texture); }
    m_signs.clear();
}

PandaUI::TextureHandle IconRenderer::sign(Icon::Id id, float side) {
    // A texture three times the points of the picture is enough for the densest screen: 128
    // pixels of the cell, or half of it, or a quarter.
    const int shrink = side <= 10.f ? 4 : side <= 21.f ? 2 : 1;
    const uint32_t key = static_cast<uint32_t>(id) | (static_cast<uint32_t>(shrink) << 8);
    const auto found = m_signs.find(key);
    if (found != m_signs.end()) { return found->second; }
    const int column = static_cast<int>(id) % Icon::COLUMNS, row = static_cast<int>(id) / Icon::COLUMNS;
    if (id >= Icon::COUNT || static_cast<uint32_t>((column + 1) * Icon::CELL) > m_sheetWidth ||
        static_cast<uint32_t>((row + 1) * Icon::CELL) > m_sheetHeight) {
        return PandaUI::TextureHandle();
    }
    const int size = Icon::CELL / shrink;
    std::vector<uint8_t> pixels(static_cast<size_t>(size) * size * 4, 0);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            // The mean of the texels a pixel covers, weighed by how much of each is there.
            float sum[4] = {0.f, 0.f, 0.f, 0.f};
            for (int sy = 0; sy < shrink; sy++) {
                for (int sx = 0; sx < shrink; sx++) {
                    const size_t at = (static_cast<size_t>(row * Icon::CELL + y * shrink + sy) * m_sheetWidth +
                                       static_cast<size_t>(column * Icon::CELL + x * shrink + sx)) * 4;
                    const float a = static_cast<float>(m_sheet[at + 3]);
                    for (int i = 0; i < 3; i++) { sum[i] += static_cast<float>(m_sheet[at + i]) * a; }
                    sum[3] += a;
                }
            }
            uint8_t *out = &pixels[(static_cast<size_t>(y) * size + static_cast<size_t>(x)) * 4];
            for (int i = 0; i < 3; i++) { out[i] = sum[3] > 0.f ? static_cast<uint8_t>(sum[i] / sum[3] + 0.5f) : 0; }
            out[3] = static_cast<uint8_t>(sum[3] / static_cast<float>(shrink * shrink) + 0.5f);
        }
    }
    PandaUI::TextureHandle texture = Bamboo::UI::createTextureRGBA8(pixels.data(), static_cast<uint16_t>(size), static_cast<uint16_t>(size));
    m_signs[key] = texture;
    return texture;
}

PandaUI::TextureHandle IconRenderer::icon(const Cell &cell) {
    const uint32_t key = static_cast<uint32_t>(cell.kind) | (static_cast<uint32_t>(cell.shapeId) << 8) |
                         (static_cast<uint32_t>(cell.paint) << 16);
    const auto found = m_icons.find(key);
    if (found != m_icons.end()) { return found->second; }
    std::vector<uint8_t> pixels;
    rasterize(*m_atlas, cell, pixels);
    PandaUI::TextureHandle texture = Bamboo::UI::createTextureRGBA8(pixels.data(), SIZE, SIZE);
    m_icons[key] = texture;
    return texture;
}

void IconRenderer::rasterize(const AtlasPixels &atlas, const Cell &cell, std::vector<uint8_t> &out) {
    // A shape that is made by its row is shown as the figure: an arch, a gable (World/Figures.hpp).
    Mesher::Meshes meshes;
    std::vector<CellEdit> scene;
    pictureOf(cell, scene);
    if (scene.size() > 1) {
        Mesher::meshScene(scene, meshes);
    } else {
        Mesher::meshCell(cell, meshes);
    }
    draw(atlas, meshes, SIZE, SIZE, 0.f, FILL, out);
}

IconRenderer::Picture IconRenderer::scene(const AtlasPixels &atlas, const std::vector<CellEdit> &built) {
    // The picture is of where most is built — the busiest spot of the island and what stands
    // near it —, so a house is a house in it and not a dot on a long lawn. What is built as
    // densely next to it belongs to the picture too: the whole of a temple hill, not a corner of it.
    constexpr int REACH = 8, SPOT = 8; // cells around the middle that are always shown; the side of a spot
    constexpr int SHARE = 6;           // a spot next to the picture joins it when it holds this part of the fullest spot
    constexpr int MOST = 48;           // and no cell farther than this from the middle of the picture
    constexpr int EDGE = 1, LEAST = 4; // the lawn reaches this far around them, and is this wide each way at least
    std::vector<CellEdit> all;
    std::map<std::pair<int, int>, int> spots;
    int fullest = 0;
    for (const CellEdit &edit : built) {
        if (edit.cell.isAir() || !Blocks::exists(edit.cell.kind)) { continue; }
        all.push_back(edit);
        fullest = std::max(fullest, ++spots[{edit.x / SPOT, edit.z / SPOT}]);
    }
    std::pair<int, int> busiest{IslandGenerator::CENTER_X / SPOT, IslandGenerator::CENTER_Z / SPOT};
    int most = 0;
    for (const auto &[spot, count] : spots) {
        // A spot with its neighbours: a house that lies across the line between two is one house.
        int around = 0;
        for (int dz = -1; dz <= 1; dz++) {
            for (int dx = -1; dx <= 1; dx++) {
                const auto near = spots.find({spot.first + dx, spot.second + dz});
                if (near != spots.end()) { around += near->second; }
            }
        }
        if (around > most) {
            most = around;
            busiest = spot;
        }
    }
    // The spots of the picture: the busiest, and from it on every neighbour that is full enough.
    std::vector<std::pair<int, int>> shown = {busiest};
    for (size_t i = 0; i < shown.size(); i++) {
        for (int dz = -1; dz <= 1; dz++) {
            for (int dx = -1; dx <= 1; dx++) {
                const std::pair<int, int> next{shown[i].first + dx, shown[i].second + dz};
                const auto found = spots.find(next);
                if (found == spots.end() || found->second * SHARE < fullest || std::find(shown.begin(), shown.end(), next) != shown.end()) { continue; }
                shown.push_back(next);
            }
        }
    }
    const auto inShown = [&](const CellEdit &edit) { return std::find(shown.begin(), shown.end(), std::pair<int, int>{edit.x / SPOT, edit.z / SPOT}) != shown.end(); };
    glm::ivec2 from(1 << 20), to(-(1 << 20));
    for (const CellEdit &edit : all) {
        if (!inShown(edit)) { continue; }
        from = glm::min(from, glm::ivec2(edit.x, edit.z));
        to = glm::max(to, glm::ivec2(edit.x, edit.z));
    }
    const glm::ivec2 middle = from.x <= to.x ? (from + to) / 2 : glm::ivec2(IslandGenerator::CENTER_X, IslandGenerator::CENTER_Z);
    std::vector<CellEdit> cells;
    for (const CellEdit &edit : all) {
        const glm::ivec2 away = glm::abs(glm::ivec2(edit.x, edit.z) - middle);
        const int far = std::max(away.x, away.y);
        if (far <= REACH || (far <= MOST && inShown(edit))) { cells.push_back(edit); }
    }
    Mesher::Meshes meshes;
    Mesher::meshScene(cells, meshes);
    // The lawn they stand on: the meadow of an island, as far as they reach and a little farther.
    const int ground = IslandGenerator::GROUND;
    glm::ivec2 lo = middle - glm::ivec2(LEAST), hi = middle + glm::ivec2(LEAST);
    CellMap floor;
    for (const CellEdit &edit : cells) {
        lo = glm::min(lo, glm::ivec2(edit.x, edit.z) - glm::ivec2(EDGE));
        hi = glm::max(hi, glm::ivec2(edit.x, edit.z) + glm::ivec2(EDGE));
        if (edit.y == ground && Blocks::isFullOpaque(edit.cell.kind, edit.cell.shape())) { floor[cellKey(glm::ivec3(edit.x, 0, edit.z))] = edit.cell; }
    }
    Bamboo::MeshData &lawn = meshes[static_cast<size_t>(Pass::Opaque)];
    const auto quad = [&](glm::vec3 a, glm::vec3 b, glm::vec3 c, glm::vec3 d, glm::vec3 normal, uint8_t tile) {
        float u0 = 0.f, v0 = 0.f, u1 = 0.f, v1 = 0.f;
        Mesher::tileRect(tile, u0, v0, u1, v1);
        const glm::vec3 corners[4] = {a, b, c, d};
        const glm::vec2 uvs[4] = {glm::vec2(u0, v1), glm::vec2(u1, v1), glm::vec2(u1, v0), glm::vec2(u0, v0)};
        const uint32_t base = static_cast<uint32_t>(lawn.vertices.size());
        for (int i = 0; i < 4; i++) {
            Bamboo::Vertex v;
            v.pos = Bamboo::Vec3(corners[i].x, corners[i].y, corners[i].z);
            v.uv = Bamboo::Vec2(uvs[i].x, uvs[i].y);
            v.normal = Bamboo::Vec3(normal.x, normal.y, normal.z);
            v.color = Bamboo::Vec4(1.f, 1.f, 1.f, 0.f);
            v.light = 1.f;
            v.id = 0;
            lawn.vertices.push_back(v);
        }
        lawn.indices.insert(lawn.indices.end(), {base, base + 1, base + 2, base, base + 2, base + 3});
    };
    const float top = static_cast<float>(ground + 1), low = top - 0.6f;
    for (int z = lo.y; z <= hi.y; z++) {
        for (int x = lo.x; x <= hi.x; x++) {
            const float fx = static_cast<float>(x), fz = static_cast<float>(z);
            // A floor or a path laid into the ground is there in the place of the grass.
            if (floor.count(cellKey(glm::ivec3(x, 0, z))) == 0) {
                quad(glm::vec3(fx, top, fz + 1), glm::vec3(fx + 1, top, fz + 1), glm::vec3(fx + 1, top, fz), glm::vec3(fx, top, fz), glm::vec3(0, 1, 0), Atlas::GRASS_TOP);
            }
            // The edge of the piece: a little of the earth under it.
            if (z == hi.y) { quad(glm::vec3(fx, low, fz + 1), glm::vec3(fx + 1, low, fz + 1), glm::vec3(fx + 1, top, fz + 1), glm::vec3(fx, top, fz + 1), glm::vec3(0, 0, 1), Atlas::GRASS_SIDE); }
            if (z == lo.y) { quad(glm::vec3(fx + 1, low, fz), glm::vec3(fx, low, fz), glm::vec3(fx, top, fz), glm::vec3(fx + 1, top, fz), glm::vec3(0, 0, -1), Atlas::GRASS_SIDE); }
            if (x == hi.x) { quad(glm::vec3(fx + 1, low, fz + 1), glm::vec3(fx + 1, low, fz), glm::vec3(fx + 1, top, fz), glm::vec3(fx + 1, top, fz + 1), glm::vec3(1, 0, 0), Atlas::GRASS_SIDE); }
            if (x == lo.x) { quad(glm::vec3(fx, low, fz), glm::vec3(fx, low, fz + 1), glm::vec3(fx, top, fz + 1), glm::vec3(fx, top, fz), glm::vec3(-1, 0, 0), Atlas::GRASS_SIDE); }
        }
    }
    Picture picture;
    picture.width = SCENE_WIDTH;
    picture.height = SCENE_HEIGHT;
    // Seen from the south: a house that begins an island has its door there.
    draw(atlas, meshes, SCENE_WIDTH, SCENE_HEIGHT, glm::radians(180.f), SCENE_FILL, picture.pixels);
    return picture;
}

void IconRenderer::draw(const AtlasPixels &atlas, const Mesher::Meshes &meshes, int width, int height, float turn, float fill, std::vector<uint8_t> &out) {
    const int columns = width * SUPER, rows = height * SUPER;
    std::vector<float> color(static_cast<size_t>(columns) * rows * 4, 0.f);
    std::vector<float> depth(static_cast<size_t>(columns) * rows, -1e9f);
    out.assign(static_cast<size_t>(width) * height * 4, 0);
    if (atlas.pixels.empty()) { return; }

    // The middle of what is drawn: the view turns around it.
    glm::vec3 low(1e9f), high(-1e9f);
    for (const auto &mesh : meshes) {
        for (const Bamboo::Vertex &v : mesh.vertices) {
            low = glm::min(low, glm::vec3(v.pos.x, v.pos.y, v.pos.z));
            high = glm::max(high, glm::vec3(v.pos.x, v.pos.y, v.pos.z));
        }
    }
    // One cell — a block of the tray — turns around the middle of its cell, whatever it fills of it.
    const glm::vec3 pivot = turn == 0.f ? glm::vec3(0.5f) : (low + high) * 0.5f;
    // The view: turned 45° around the vertical and tilted 30° down, looking at the middle.
    const glm::mat4 view = glm::rotate(glm::mat4(1.f), glm::radians(30.f), glm::vec3(1, 0, 0)) *
                           glm::rotate(glm::mat4(1.f), glm::radians(-45.f) + turn, glm::vec3(0, 1, 0)) *
                           glm::translate(glm::mat4(1.f), -pivot);
    // The picture fills the icon whatever the size of the thing: a lamp is as big as a house block.
    glm::vec2 lo(1e9f), hi(-1e9f);
    for (const auto &mesh : meshes) {
        for (const Bamboo::Vertex &v : mesh.vertices) {
            const glm::vec4 p = view * glm::vec4(v.pos.x, v.pos.y, v.pos.z, 1.f);
            lo = glm::min(lo, glm::vec2(p.x, p.y));
            hi = glm::max(hi, glm::vec2(p.x, p.y));
        }
    }
    if (lo.x > hi.x) { return; }
    const float scale = fill * std::min(static_cast<float>(columns) / std::max(hi.x - lo.x, 0.2f), static_cast<float>(rows) / std::max(hi.y - lo.y, 0.2f));
    const glm::vec2 center = (lo + hi) * 0.5f;
    const glm::vec3 sun = glm::normalize(glm::vec3(-0.35f, 1.f, 0.55f));

    const auto sample = [&](float u, float v, float rgba[4]) {
        const int x = std::clamp(static_cast<int>(u * static_cast<float>(atlas.width)), 0, static_cast<int>(atlas.width) - 1);
        const int y = std::clamp(static_cast<int>(v * static_cast<float>(atlas.height)), 0, static_cast<int>(atlas.height) - 1);
        const uint8_t *p = &atlas.pixels[(static_cast<size_t>(y) * atlas.width + static_cast<size_t>(x)) * 4];
        for (int i = 0; i < 4; i++) { rgba[i] = static_cast<float>(p[i]) / 255.f; }
    };

    for (size_t pass = 0; pass < meshes.size(); pass++) {
        const Bamboo::MeshData &mesh = meshes[pass];
        const bool glass = pass == static_cast<size_t>(Pass::Glass);
        for (size_t t = 0; t + 2 < mesh.indices.size(); t += 3) {
            const Bamboo::Vertex *v[3] = {&mesh.vertices[mesh.indices[t]], &mesh.vertices[mesh.indices[t + 1]],
                                          &mesh.vertices[mesh.indices[t + 2]]};
            glm::vec3 s[3];
            for (int i = 0; i < 3; i++) {
                const glm::vec4 p = view * glm::vec4(v[i]->pos.x, v[i]->pos.y, v[i]->pos.z, 1.f);
                s[i] = glm::vec3((p.x - center.x) * scale + static_cast<float>(columns) * 0.5f,
                                 -(p.y - center.y) * scale + static_cast<float>(rows) * 0.5f, p.z);
            }
            const float area = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[1].y - s[0].y) * (s[2].x - s[0].x);
            if (std::abs(area) < 1e-6f) { continue; }
            // The light of each corner: a round surface — a column — is shaded smoothly around.
            glm::vec3 normal(0.f);
            float lit[3];
            for (int i = 0; i < 3; i++) {
                const glm::vec3 n(v[i]->normal.x, v[i]->normal.y, v[i]->normal.z);
                normal += n;
                lit[i] = 0.58f + 0.42f * std::max(0.f, glm::dot(n, sun)) + (n.y > 0.5f ? 0.08f : 0.f);
            }
            // Faces turned away are not drawn, except of what is seen from both sides (leaves, glass).
            const glm::vec3 viewNormal = glm::mat3(view) * glm::normalize(normal);
            if (viewNormal.z < -0.05f && (pass == static_cast<size_t>(Pass::Opaque) || pass == static_cast<size_t>(Pass::Models))) { continue; }
            const int x0 = std::max(0, static_cast<int>(std::floor(std::min({s[0].x, s[1].x, s[2].x}))));
            const int x1 = std::min(columns - 1, static_cast<int>(std::ceil(std::max({s[0].x, s[1].x, s[2].x}))));
            const int y0 = std::max(0, static_cast<int>(std::floor(std::min({s[0].y, s[1].y, s[2].y}))));
            const int y1 = std::min(rows - 1, static_cast<int>(std::ceil(std::max({s[0].y, s[1].y, s[2].y}))));
            for (int y = y0; y <= y1; y++) {
                for (int x = x0; x <= x1; x++) {
                    const float px = static_cast<float>(x) + 0.5f, py = static_cast<float>(y) + 0.5f;
                    float w0 = (s[2].x - s[1].x) * (py - s[1].y) - (s[2].y - s[1].y) * (px - s[1].x);
                    float w1 = (s[0].x - s[2].x) * (py - s[2].y) - (s[0].y - s[2].y) * (px - s[2].x);
                    float w2 = (s[1].x - s[0].x) * (py - s[0].y) - (s[1].y - s[0].y) * (px - s[0].x);
                    if (area < 0) {
                        w0 = -w0;
                        w1 = -w1;
                        w2 = -w2;
                    }
                    if (w0 < 0 || w1 < 0 || w2 < 0) { continue; }
                    const float sum = w0 + w1 + w2;
                    w0 /= sum;
                    w1 /= sum;
                    w2 /= sum;
                    const float z = s[0].z * w0 + s[1].z * w1 + s[2].z * w2;
                    const float light = lit[0] * w0 + lit[1] * w1 + lit[2] * w2;
                    const size_t k = static_cast<size_t>(y) * columns + static_cast<size_t>(x);
                    if (z <= depth[k] && !glass) { continue; }
                    const float u = v[0]->uv.x * w0 + v[1]->uv.x * w1 + v[2]->uv.x * w2;
                    const float vv = v[0]->uv.y * w0 + v[1]->uv.y * w1 + v[2]->uv.y * w2;
                    float texel[4];
                    sample(u, vv, texel);
                    if (texel[3] == 0.f || (!glass && texel[3] < 0.5f)) { continue; }
                    // The atlas is sRGB; the paint is linear: the paint goes back to sRGB to tint.
                    const float tint[3] = {std::pow(v[0]->color.x, 1.f / 2.2f), std::pow(v[0]->color.y, 1.f / 2.2f),
                                           std::pow(v[0]->color.z, 1.f / 2.2f)};
                    float *c = &color[k * 4];
                    if (glass) {
                        const float a = 0.45f;
                        for (int i = 0; i < 3; i++) { c[i] = c[i] * (1.f - a) + texel[i] * tint[i] * light * a; }
                        c[3] = std::max(c[3], a);
                        continue;
                    }
                    depth[k] = z;
                    for (int i = 0; i < 3; i++) { c[i] = std::min(1.f, texel[i] * tint[i] * light); }
                    c[3] = 1.f;
                }
            }
        }
    }
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            float acc[4] = {0, 0, 0, 0};
            for (int sy = 0; sy < SUPER; sy++) {
                for (int sx = 0; sx < SUPER; sx++) {
                    const float *c = &color[(static_cast<size_t>(y * SUPER + sy) * columns + static_cast<size_t>(x * SUPER + sx)) * 4];
                    for (int i = 0; i < 3; i++) { acc[i] += c[i] * c[3]; }
                    acc[3] += c[3];
                }
            }
            uint8_t *o = &out[(static_cast<size_t>(y) * width + static_cast<size_t>(x)) * 4];
            const float a = acc[3] / static_cast<float>(SUPER * SUPER);
            for (int i = 0; i < 3; i++) { o[i] = static_cast<uint8_t>(std::clamp(acc[3] > 0 ? acc[i] / acc[3] : 0.f, 0.f, 1.f) * 255.f + 0.5f); }
            o[3] = static_cast<uint8_t>(std::clamp(a, 0.f, 1.f) * 255.f + 0.5f);
        }
    }
}

} // namespace nl
