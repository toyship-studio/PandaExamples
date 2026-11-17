#pragma once

#include "Generated/Icons.hpp"
#include "World/VoxelWorld.hpp"

#include <Bamboo/Base.hpp>
#include <PandaUI/PandaUI.hpp>

#include <cstdint>
#include <map>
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
    // false — a texture is not there; the pictures it would give are empty.
    bool initialize(Bamboo::TextureHandle atlas, Bamboo::TextureHandle sheet);
    void shutdown();
    PandaUI::TextureHandle icon(const Cell &cell);
    // A sign of the sheet, for a picture of `side` points: a small one gets a smaller texture, so
    // that it is not a few texels of a big one.
    PandaUI::TextureHandle sign(Icon::Id id, float side = 32.f);

    static constexpr int SIZE = 96;

private:
    void rasterize(const Cell &cell, std::vector<uint8_t> &out);

    std::vector<uint8_t> m_atlas;
    uint32_t m_width = 0, m_height = 0;
    std::vector<uint8_t> m_sheet;
    uint32_t m_sheetWidth = 0, m_sheetHeight = 0;
    std::map<uint32_t, PandaUI::TextureHandle> m_icons;
    std::map<uint32_t, PandaUI::TextureHandle> m_signs;
};

} // namespace nl
