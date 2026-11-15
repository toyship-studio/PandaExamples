#pragma once

#include <Bamboo/Base.hpp>
#include <Bamboo/Components/SpriteRendererComponentAPI.hpp>

namespace pf {

// The frames of a sheet shown one after another on a sprite: a row of cells, played in a loop.
class SpriteAnimation final {
public:
    SpriteAnimation() = default;
    SpriteAnimation(Bamboo::TextureHandle sheet, int frames, float frameTime)
        : m_sheet(sheet)
        , m_frames(frames)
        , m_frameTime(frameTime) {}

    void restart() {
        m_time = 0.f;
    }

    // Shows the frame of this moment on the sprite of the entity.
    void play(Bamboo::EntityHandle sprite, float deltaTime) {
        m_time += deltaTime;
        show(sprite, static_cast<int>(m_time / m_frameTime) % m_frames);
    }

    void show(Bamboo::EntityHandle sprite, int frame) const {
        Bamboo::SpriteRendererComponentAPI::setTexture(sprite, m_sheet);
        Bamboo::SpriteRendererComponentAPI::setCell(sprite, m_frames, 1, frame);
    }

private:
    Bamboo::TextureHandle m_sheet;
    int m_frames = 1;
    float m_frameTime = 0.1f;
    float m_time = 0.f;
};

} // namespace pf
