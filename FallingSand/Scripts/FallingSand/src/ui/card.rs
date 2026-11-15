use pandaui::*;

use super::style::{FAINT, Style, TEXT};
use crate::game::{Loss, Stage, Wish, Wishes};
use crate::level::{LEVELS, SANDBOX};

/// How the level ended, and where to go from here.
pub struct Card {
    pub view: StackView,
    title: Label,
    text: Label,
    go: Button,
    again: Button,
}

impl Card {
    pub fn new(style: &Style, wishes: &Wishes) -> Card {
        let go = style.main_button("");
        let again = style.button("Play again");
        go.set_on_click({
            let wishes = wishes.clone();
            move |_| wishes.ask(Wish::GoOn)
        });
        again.set_on_click({
            let wishes = wishes.clone();
            move |_| wishes.ask(Wish::StartOver)
        });
        let card = Card {
            view: StackView::vertical(8.0),
            title: style.label("", 36.0, TEXT),
            text: style.label("", 21.0, FAINT),
            go,
            again,
        };
        style.plate(&card.view);
        card.lay_out();
        card.view.set_hidden(true);
        card
    }

    fn lay_out(&self) {
        let buttons = StackView::horizontal(8.0);
        buttons.layout().set_margin_edge(Edge::Top, 6.0);
        buttons.add_arranged_subview(&self.go);
        buttons.add_arranged_subview(&self.again);

        let layout = self.view.layout();
        layout.set_position_type(PositionType::Absolute);
        layout.set_position(Edge::Top, Length::new(LengthUnit::Percent, 20.0));
        layout.set_align_self(Align::Center);
        layout.set_align_items(Align::Center);
        layout.set_padding_edge(Edge::Horizontal, 24.0);
        for view in [&*self.title, &*self.text, &*buttons] {
            self.view.add_arranged_subview(view);
        }
    }

    pub fn hide(&self) {
        self.view.set_hidden(true);
    }

    pub fn show(&self, stage: Stage, next: usize) {
        let (title, text) = match stage {
            Stage::Lost(Loss::Dry) => ("The water is gone", "What is left does not fill the bowl."),
            Stage::Lost(Loss::Harm) => ("Not a bath for a fish", "Lava or acid is in the bowl."),
            _ if next == SANDBOX => ("Every fish is home", "The sandbox is yours."),
            _ => ("The fish is home", "It thanks you with a dance."),
        };
        self.title.set_text(title);
        self.text.set_text(text);

        let won = stage == Stage::Won;
        let go = if won { LEVELS[next].name } else { "Try again" };
        self.go.set_title(go, ControlState::NORMAL);
        self.again.set_collapsed(!won);
        self.appear();
    }

    fn appear(&self) {
        self.view.set_hidden(false);
        without_animation(|| {
            self.view.set_alpha(0.0);
            self.view.set_scale(0.9);
        });
        animate(
            &Animation::spring(0.4, 0.3).delayed(0.4),
            || {
                self.view.set_alpha(1.0);
                self.view.set_scale(1.0);
            },
            None,
        );
    }
}
