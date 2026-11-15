use bamboo::FontHandle;
use pandaui::*;

use super::card::Card;
use super::meter::Meter;
use super::palette::Palette;
use super::style::Style;
use super::top_bar::TopBar;
use crate::game::{Progress, Stage, Tool, Wishes};
use crate::level::{Bowl, SANDBOX};
use crate::screen::Fit;

/// The views over the field: the bar with the levels, how full the bowl is, how the level ended,
/// and in the sandbox what can be poured.
pub struct Ui {
    top_bar: TopBar,
    meter: Meter,
    card: Card,
    palette: Palette,
}

impl Ui {
    /// `pad` is the view the player draws on: it goes under everything.
    pub fn new(font: FontHandle, pad: &View, wishes: &Wishes) -> Ui {
        let style = Style { font };
        let ui = Ui {
            top_bar: TopBar::new(&style, wishes),
            meter: Meter::new(),
            card: Card::new(&style, wishes),
            palette: Palette::new(&style, wishes),
        };
        let column = StackView::vertical(12.0);
        column.layout().set_flex_grow(1.0);
        column.layout().set_padding(12.0);
        column.set_distribution(Justify::SpaceBetween);
        column.set_passes_pointer_through(true);
        for view in [&ui.top_bar.view, &ui.card.view, &ui.palette.view] {
            column.add_arranged_subview(view);
        }
        let over = SafeAreaView::new();
        over.set_passes_pointer_through(true);
        over.add_subview(&column);

        let root = View::new();
        root.add_subview(pad);
        root.add_subview(&ui.meter.view);
        root.add_subview(&over);
        for view in [pad, &over] {
            view.layout().set_position_type(PositionType::Absolute);
            view.layout().set_position(Edge::All, 0.0.into());
        }
        Window::main().set_root_view(Some(&root));
        ui
    }

    /// A level begins.
    pub fn open(&mut self, level: usize, bowl: &Bowl, progress: &Progress) {
        self.top_bar.show(level, progress);
        self.meter.open(bowl);
        self.card.hide();
        self.palette.view.set_hidden(level != SANDBOX);
    }

    pub fn end(&self, stage: Stage, next: usize, progress: &Progress) {
        self.card.show(stage, next);
        self.top_bar.end(progress);
    }

    pub fn take(&self, tool: &Tool) {
        self.palette.show(tool);
    }

    /// `filled`: from 0 to 1.
    pub fn show_water(&self, filled: f32) {
        self.meter.show(filled);
    }

    /// What is placed over the world goes along with it when the window changes.
    pub fn fit(&mut self, fit: &Fit) {
        self.meter.fit(fit);
    }
}

impl Drop for Ui {
    fn drop(&mut self) {
        Window::main().set_root_view(None);
    }
}
