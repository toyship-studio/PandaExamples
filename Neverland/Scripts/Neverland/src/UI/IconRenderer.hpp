#pragma once

#include "Generated/Icons.hpp"
#include "World/VoxelWorld.hpp"

#include <Bamboo/Base.hpp>
#include <PandaUI/PandaUI.hpp>

#include <Bamboo/Assets/MeshAPI.hpp>

#include <array>
#include <cstdint>
#include <map>
#include <memory>
#include <vector>

namespace nl {

// The pictures of the screen.
//
// A block is drawn by the CPU in an isometric view from the same geometry and the same atlas the
// world is drawn with, so a button always shows what it places — a chair as a chair, a roof as a
// roof, painted as it will be. Drawn once per look and kept.
//
// A sign — a tool, a kind of blocks, the face of an animal — is a cell of the sheet of icons
// (Tools/make_icons.py, Generated/Icons.hpp).
class IconRenderer final {
public:
    // The pixels of an atlas of blocks, as the pictures are drawn from them.
    struct AtlasPixels {
        std::vector<uint8_t> pixels;
        uint32_t width = 0, height = 0;
    };
    struct Picture {
        std::vector<uint8_t> pixels; // RGBA
        int width = 0, height = 0;
    };

    // false — a texture is not there; the pictures it would give are empty.
    bool initialize(Bamboo::TextureHandle atlas, Bamboo::TextureHandle sheet);
    void shutdown();
    // Another atlas — another look of the blocks: the pictures of the blocks are drawn anew when
    // they are asked for next. false — the texture is not there, and nothing changes.
    bool setAtlas(Bamboo::TextureHandle atlas);
    // A block as it looks with an atlas that is not the one of the game now: the picture of a
    // look to choose. Kept by the texture and the cell.
    PandaUI::TextureHandle iconWith(Bamboo::TextureHandle atlas, const Cell &cell);
    PandaUI::TextureHandle icon(const Cell &cell);
    // What is built on an island — its cells, each where it stands — as one picture on a piece of
    // lawn, drawn the way a block is: the island on the screen of the islands. Wider than high,
    // as a house on its lawn is. A big island is a long piece of work, and this reads nothing
    // but what it is given: it is made to run on a thread of its own, with the atlas that
    // `atlas` gave when it was asked for (the look may change meanwhile).
    static Picture scene(const AtlasPixels &atlas, const std::vector<CellEdit> &built);
    // The atlas the pictures are drawn from now.
    std::shared_ptr<const AtlasPixels> atlas() const {
        return m_atlas;
    }
    // A sign of the sheet, for a picture of `side` points: a small one gets a smaller texture, so
    // that it is not a few texels of a big one.
    PandaUI::TextureHandle sign(Icon::Id id, float side = 32.f);

    static constexpr int SIZE = 128;
    static constexpr int SCENE_WIDTH = 320, SCENE_HEIGHT = 220;

private:
    static void rasterize(const AtlasPixels &atlas, const Cell &cell, std::vector<uint8_t> &out);
    // The meshes as a picture of `width` by `height` pixels: seen from above at an angle, turned
    // by `turn` more around the upright, filling `fill` of the picture where they reach farthest.
    static void draw(const AtlasPixels &atlas, const std::array<Bamboo::MeshData, static_cast<size_t>(Pass::Count)> &meshes, int width, int height,
                     float turn, float fill, std::vector<uint8_t> &out);

    std::shared_ptr<const AtlasPixels> m_atlas = std::make_shared<AtlasPixels>();
    std::vector<uint8_t> m_sheet;
    uint32_t m_sheetWidth = 0, m_sheetHeight = 0;
    std::map<uint32_t, PandaUI::TextureHandle> m_icons;
    std::map<uint32_t, PandaUI::TextureHandle> m_signs;
    std::map<uint64_t, PandaUI::TextureHandle> m_others; // iconWith
};

} // namespace nl
