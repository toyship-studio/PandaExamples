#pragma once

#include <PandaUI/PandaUI.hpp>

#include <functional>
#include <memory>

// What lies over the stage: a card with the name of the view, the arrows to the next one and the
// light. A drag anywhere else looks around: a mouse and a finger are the same pointer here.
class Guide final : public PandaUI::View {
public:
    Guide();

    std::function<void(int step)> onStep;
    std::function<void(int index)> onLight;
    std::function<void(PandaUI::Point points)> onDrag;
    std::function<void(float points)> onScroll;

    void showStop(int index);
    void showLight(int index);

    bool pointerDown(PandaUI::PointerEvent &event) override;
    bool pointerMove(PandaUI::PointerEvent &event) override;
    bool pointerUp(PandaUI::PointerEvent &event) override;
    bool scroll(PandaUI::ScrollEvent &event) override;

private:
    std::shared_ptr<PandaUI::View> makeCard();
    std::shared_ptr<PandaUI::View> makeArrow(const char *sign, int step);

    std::shared_ptr<PandaUI::Label> m_title;
    std::shared_ptr<PandaUI::Label> m_caption;
    std::shared_ptr<PandaUI::SegmentedControl> m_light;
    bool m_dragging = false;
};
