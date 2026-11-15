#pragma once

#include "UI/IconRenderer.hpp"
#include "UI/Style.hpp"

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace nl {

// What the cards of the game are made of. The first screen of the game (`Title`) and the menu
// over the island (`Menu`) lay their pages out of the same pieces.
namespace Cards {
    inline constexpr float SIGN = 46.f; // a sign in the top row of a card: the place to touch
    // What a card takes of the screen at most, in percent, and the room it leaves around what is
    // on it, in points.
    inline constexpr float WIDE = 94.f, HIGH = 92.f;
    inline constexpr float PAD = 18.f, PAD_TOP = 10.f, GAP = 4.f;

    // A card `wide` points across — and no wider and no higher than the screen lets it be —,
    // what is on it in a column.
    std::shared_ptr<Surface> card(float wide);
    // The name of a card, for its top row.
    std::shared_ptr<PandaUI::Label> name(const std::string &text);
    // The top row of a card: the way back to the page before — when `back` is there —, its name,
    // what the page adds, and the way out — when `close` is there. A card whose name changes
    // makes the name itself and keeps it.
    std::shared_ptr<PandaUI::Panel> top(IconRenderer &icons, std::shared_ptr<PandaUI::Label> name, std::function<void()> back,
                                        std::function<void()> close, std::vector<std::shared_ptr<PandaUI::View>> extra = {});
    std::shared_ptr<PandaUI::Panel> top(IconRenderer &icons, const std::string &title, std::function<void()> back, std::function<void()> close,
                                        std::vector<std::shared_ptr<PandaUI::View>> extra = {});
    std::shared_ptr<PandaUI::Label> heading(const std::string &text);
    // Words that may take `count` lines.
    std::shared_ptr<PandaUI::Label> lines(const std::string &text, float size, PandaUI::Color color, int count);
    // A row of a list: a sign, words, and — where the row leads somewhere — an arrow.
    std::shared_ptr<Pill> row(IconRenderer &icons, Icon::Id sign, PandaUI::Color tint, const std::string &text, bool leads, std::function<void()> onTap);
} // namespace Cards

} // namespace nl
