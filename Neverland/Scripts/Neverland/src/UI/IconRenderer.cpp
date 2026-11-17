#include "UI/IconRenderer.hpp"

#include "World/Mesher.hpp"

#include <Bamboo/Assets/TextureAPI.hpp>
#include <Bamboo/UI/TextureAPI.hpp>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

namespace nl {

namespace {
    constexpr int SUPER = 2; // the icon is drawn at twice its size and averaged: smooth edges
} // namespace

bool IconRenderer::initialize(Bamboo::TextureHandle atlas, Bamboo::TextureHandle sheet) {
    const Bamboo::TextureAPI::TexturePixelsRGBA8 blocks = Bamboo::TextureAPI::readPixelsRGBA8(atlas);
    if (blocks) {
        m_width = blocks.width;
        m_height = blocks.height;
        m_atlas = blocks.pixels;
    }
    const Bamboo::TextureAPI::TexturePixelsRGBA8 signs = Bamboo::TextureAPI::readPixelsRGBA8(sheet);
    if (signs) {
        m_sheetWidth = signs.width;
        m_sheetHeight = signs.height;
        m_sheet = signs.pixels;
    }
    return blocks && signs;
}

void IconRenderer::shutdown() {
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
    const uint32_t key = static_cast<uint32_t>(cell.kind) | (static_cast<uint32_t>(cell.form & 0x0F) << 8) |
                         (static_cast<uint32_t>(cell.paint) << 16);
    const auto found = m_icons.find(key);
    if (found != m_icons.end()) { return found->second; }
    std::vector<uint8_t> pixels;
    rasterize(cell, pixels);
    PandaUI::TextureHandle texture = Bamboo::UI::createTextureRGBA8(pixels.data(), SIZE, SIZE);
    m_icons[key] = texture;
    return texture;
}

void IconRenderer::rasterize(const Cell &cell, std::vector<uint8_t> &out) {
    const int big = SIZE * SUPER;
    std::vector<float> color(static_cast<size_t>(big) * big * 4, 0.f);
    std::vector<float> depth(static_cast<size_t>(big) * big, -1e9f);
    out.assign(static_cast<size_t>(SIZE) * SIZE * 4, 0);
    if (m_atlas.empty()) { return; }

    Mesher::Meshes meshes;
    Mesher::meshCell(cell, meshes);
    // The view: turned 45° around the vertical and tilted 30° down, looking at the middle of the cell.
    const glm::mat4 view = glm::rotate(glm::mat4(1.f), glm::radians(30.f), glm::vec3(1, 0, 0)) *
                           glm::rotate(glm::mat4(1.f), glm::radians(-45.f), glm::vec3(0, 1, 0)) *
                           glm::translate(glm::mat4(1.f), glm::vec3(-0.5f, -0.5f, -0.5f));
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
    const float extent = std::max(hi.x - lo.x, hi.y - lo.y);
    const float scale = static_cast<float>(big) * 0.84f / std::max(extent, 0.2f);
    const glm::vec2 center = (lo + hi) * 0.5f;
    const glm::vec3 sun = glm::normalize(glm::vec3(-0.35f, 1.f, 0.55f));

    const auto sample = [&](float u, float v, float rgba[4]) {
        const int x = std::clamp(static_cast<int>(u * static_cast<float>(m_width)), 0, static_cast<int>(m_width) - 1);
        const int y = std::clamp(static_cast<int>(v * static_cast<float>(m_height)), 0, static_cast<int>(m_height) - 1);
        const uint8_t *p = &m_atlas[(static_cast<size_t>(y) * m_width + static_cast<size_t>(x)) * 4];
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
                s[i] = glm::vec3((p.x - center.x) * scale + static_cast<float>(big) * 0.5f,
                                 -(p.y - center.y) * scale + static_cast<float>(big) * 0.5f, p.z);
            }
            const float area = (s[1].x - s[0].x) * (s[2].y - s[0].y) - (s[1].y - s[0].y) * (s[2].x - s[0].x);
            if (std::abs(area) < 1e-6f) { continue; }
            const glm::vec3 normal(v[0]->normal.x, v[0]->normal.y, v[0]->normal.z);
            // Faces turned away are not drawn, except of what is seen from both sides (leaves, glass).
            const glm::vec3 viewNormal = glm::mat3(view) * normal;
            if (viewNormal.z < -0.05f && (pass == static_cast<size_t>(Pass::Opaque) || pass == static_cast<size_t>(Pass::Models))) { continue; }
            const float light = 0.58f + 0.42f * std::max(0.f, glm::dot(normal, sun)) + (normal.y > 0.5f ? 0.08f : 0.f);
            const int x0 = std::max(0, static_cast<int>(std::floor(std::min({s[0].x, s[1].x, s[2].x}))));
            const int x1 = std::min(big - 1, static_cast<int>(std::ceil(std::max({s[0].x, s[1].x, s[2].x}))));
            const int y0 = std::max(0, static_cast<int>(std::floor(std::min({s[0].y, s[1].y, s[2].y}))));
            const int y1 = std::min(big - 1, static_cast<int>(std::ceil(std::max({s[0].y, s[1].y, s[2].y}))));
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
                    const size_t k = static_cast<size_t>(y) * big + static_cast<size_t>(x);
                    if (z <= depth[k] && !glass) { continue; }
                    const float u = v[0]->uv.x * w0 + v[1]->uv.x * w1 + v[2]->uv.x * w2;
                    const float vv = v[0]->uv.y * w0 + v[1]->uv.y * w1 + v[2]->uv.y * w2;
                    float texel[4];
                    sample(u, vv, texel);
                    if (texel[3] < 0.5f && !glass) { continue; }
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
    for (int y = 0; y < SIZE; y++) {
        for (int x = 0; x < SIZE; x++) {
            float acc[4] = {0, 0, 0, 0};
            for (int sy = 0; sy < SUPER; sy++) {
                for (int sx = 0; sx < SUPER; sx++) {
                    const float *c = &color[(static_cast<size_t>(y * SUPER + sy) * big + static_cast<size_t>(x * SUPER + sx)) * 4];
                    for (int i = 0; i < 3; i++) { acc[i] += c[i] * c[3]; }
                    acc[3] += c[3];
                }
            }
            uint8_t *o = &out[(static_cast<size_t>(y) * SIZE + static_cast<size_t>(x)) * 4];
            const float a = acc[3] / static_cast<float>(SUPER * SUPER);
            for (int i = 0; i < 3; i++) { o[i] = static_cast<uint8_t>(std::clamp(acc[3] > 0 ? acc[i] / acc[3] : 0.f, 0.f, 1.f) * 255.f + 0.5f); }
            o[3] = static_cast<uint8_t>(std::clamp(a, 0.f, 1.f) * 255.f + 0.5f);
        }
    }
}

} // namespace nl
