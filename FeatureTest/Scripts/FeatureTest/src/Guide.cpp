#include "Guide.hpp"

#include "Stops.hpp"

#include <string>
#include <vector>

using namespace PandaUI;

namespace {

const Color CARD(0.05f, 0.06f, 0.08f, 0.72f);
const Color BRIGHT(1.f, 1.f, 1.f);
const Color PALE(1.f, 1.f, 1.f, 0.72f);

std::shared_ptr<Label> makeLabel(Font font, Color color) {
    auto label = std::make_shared<Label>();
    label->setFont(font);
    label->setTextColor(color);
    label->setTextAlignment(TextAlignment::Center);
    return label;
}

} // namespace

Guide::Guide() {
    layout().setWidth(Length::percent(100.f));
    layout().setHeight(Length::percent(100.f));
    // The card stands at the bottom, clear of the notch and of the home indicator.
    auto screen = std::make_shared<SafeAreaView>();
    screen->layout().setJustifyContent(Justify::End);
    screen->layout().setAlignItems(Align::Center);
    screen->addSubview(makeCard());
    addSubview(screen);
}

std::shared_ptr<View> Guide::makeCard() {
    m_title = makeLabel(Font::boldSystemFont(20.f), BRIGHT);
    m_caption = makeLabel(Font(15.f), PALE);
    m_caption->setNumberOfLines(0);
    m_light = std::make_shared<SegmentedControl>(std::vector<std::string>(LIGHTS.begin(), LIGHTS.end()));
    m_light->setOnSelectionChanged([this](SegmentedControl &control) { onLight(control.selectedSegmentIndex()); });

    auto words = StackView::vertical(6.f);
    words->setAlignment(Align::Center);
    words->layout().setFlexGrow(1.f);
    words->layout().setFlexShrink(1.f);
    for (const std::shared_ptr<View> &row : {std::shared_ptr<View>(m_title), std::shared_ptr<View>(m_caption)}) {
        words->addArrangedSubview(row);
    }
    words->addArrangedSubview(m_light);

    auto card = StackView::horizontal(12.f);
    card->setAlignment(Align::Center);
    card->setBackgroundColor(CARD);
    card->layer().setCornerRadius(16.f);
    card->layout().setPadding(12.f);
    card->layout().setMargin(Edge::Bottom, 10.f);
    card->layout().setWidth(Length::points(560.f));
    card->layout().setMaxWidth(Length::percent(94.f));
    card->addArrangedSubview(makeArrow("←", -1));
    card->addArrangedSubview(words);
    card->addArrangedSubview(makeArrow("→", 1));
    return card;
}

std::shared_ptr<View> Guide::makeArrow(const char *sign, int step) {
    auto arrow = std::make_shared<Button>(sign);
    arrow->layout().setWidth(Length::points(44.f));
    arrow->layout().setHeight(Length::points(44.f));
    arrow->setOnClick([this, step](Button &) { onStep(step); });
    return arrow;
}

void Guide::showStop(int index) {
    if (index >= int(STOPS.size())) { return; }
    m_title->setText(STOPS[index].title);
    m_caption->setText(STOPS[index].caption);
}

void Guide::showLight(int index) {
    m_light->setSelectedSegmentIndex(index);
}

bool Guide::pointerDown(PointerEvent &event) {
    m_dragging = event.isPrimaryButton();
    return m_dragging;
}

bool Guide::pointerMove(PointerEvent &event) {
    if (m_dragging) { onDrag(event.delta); }
    return m_dragging;
}

bool Guide::pointerUp(PointerEvent &) {
    m_dragging = false;
    return true;
}

bool Guide::scroll(ScrollEvent &event) {
    onScroll(event.delta.y + event.magnification * 200.f);
    return true;
}
