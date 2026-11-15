use pandaui::*;

use super::style::{ACCENT, DARK, GOOD, PLATE, Style, TEXT};
use crate::game::{Progress, Wish, Wishes};
use crate::level::{LEVELS, SANDBOX};

/// The name of the level and what to do in it; the way to the other levels.
pub struct TopBar {
    pub view: StackView,
    style: Style,
    words: StackView,
    name: Label,
    hint: Label,
    levels: Vec<Button>,
}

impl TopBar {
    pub fn new(style: &Style, wishes: &Wishes) -> TopBar {
        let name = style.label("", 28.0, ACCENT);
        let hint = style.label("", 20.0, TEXT);
        let words = StackView::vertical(2.0);
        style.plate(&words);
        words.layout().set_padding(10.0);
        words.layout().set_flex_shrink(1.0);
        words.add_arranged_subview(&name);
        words.add_arranged_subview(&hint);
        words.set_passes_pointer_through(true);

        let ways = StackView::horizontal(6.0);
        ways.layout().set_flex_wrap(Wrap::Wrap);
        ways.layout().set_justify_content(Justify::End);
        ways.set_passes_pointer_through(true);
        let levels: Vec<Button> = (0..LEVELS.len()).map(|level| way(level, wishes)).collect();
        for level in &levels {
            ways.add_arranged_subview(level);
        }
        ways.add_arranged_subview(&restart(style, wishes));

        let view = StackView::horizontal(16.0);
        view.layout().set_justify_content(Justify::SpaceBetween);
        view.layout().set_align_items(Align::Start);
        view.set_passes_pointer_through(true);
        view.add_arranged_subview(&words);
        view.add_arranged_subview(&ways);
        TopBar {
            view,
            style: *style,
            words,
            name,
            hint,
            levels,
        }
    }

    pub fn show(&mut self, level: usize, progress: &Progress) {
        self.name.set_text(LEVELS[level].name);
        self.hint.set_text(LEVELS[level].hint);
        self.words.set_hidden(false);
        for (i, button) in self.levels.iter().enumerate() {
            button.set_selected(i == level);
        }
        self.mark(progress);
    }

    /// The level is over: there is nothing to do in it any more.
    pub fn end(&self, progress: &Progress) {
        self.words.set_hidden(true);
        self.mark(progress);
    }

    /// The one that is played is bright, the ones that are solved are green.
    fn mark(&self, progress: &Progress) {
        for (level, button) in self.levels.iter().enumerate() {
            let look = match (button.is_selected(), progress.is_solved(level)) {
                (true, _) => self.style.look(ACCENT, DARK),
                (_, true) => self.style.look(PLATE, GOOD),
                _ => self.style.look(PLATE, TEXT),
            };
            button.set_appearance(&look);
        }
    }
}

fn way(level: usize, wishes: &Wishes) -> Button {
    let title = if level == SANDBOX {
        LEVELS[level].name.to_string()
    } else {
        (level + 1).to_string()
    };
    let button = Button::with_title(&title);
    button.set_tooltip(LEVELS[level].name);
    let wishes = wishes.clone();
    button.set_on_click(move |_| wishes.ask(Wish::Open(level)));
    button
}

fn restart(style: &Style, wishes: &Wishes) -> Button {
    let button = style.button("Restart");
    button.set_tooltip("R");
    let wishes = wishes.clone();
    button.set_on_click(move |_| wishes.ask(Wish::StartOver));
    button
}
