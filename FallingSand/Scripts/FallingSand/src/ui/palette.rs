use pandaui::*;

use super::style::{ACCENT, EDGE, FAINT, Style, TEXT};
use super::swatch::{Swatch, name};
use crate::field::Paint;
use crate::game::{Tool, Wish, Wishes};
use crate::grains::Matter;

/// What the sandbox has to pour, and how wide it pours.
pub struct Palette {
    pub view: StackView,
    name: Label,
    size: Slider,
    swatches: Vec<Button>,
}

const PAINTS: [Paint; 16] = [
    Paint::Clear,
    Paint::Pour(Matter::Sand),
    Paint::Pour(Matter::Water),
    Paint::Pour(Matter::Earth),
    Paint::Pour(Matter::Stone),
    Paint::Pour(Matter::Lava),
    Paint::Pour(Matter::Fire),
    Paint::Pour(Matter::Oil),
    Paint::Pour(Matter::Powder),
    Paint::Pour(Matter::Acid),
    Paint::Pour(Matter::Wood),
    Paint::Pour(Matter::Vine),
    Paint::Pour(Matter::Ice),
    Paint::Pour(Matter::Glass),
    Paint::Pour(Matter::Lamp),
    Paint::Pour(Matter::Spring),
];

impl Palette {
    pub fn new(style: &Style, wishes: &Wishes) -> Palette {
        let palette = Palette {
            view: StackView::horizontal(12.0),
            name: style.label("", 22.0, TEXT),
            size: slider(wishes),
            swatches: PAINTS.map(|paint| swatch(paint, wishes)).into(),
        };
        let choice = StackView::horizontal(4.0);
        choice.layout().set_flex_wrap(Wrap::Wrap);
        choice.layout().set_justify_content(Justify::Center);
        for swatch in &palette.swatches {
            choice.add_arranged_subview(swatch);
        }
        palette.name.layout().set_width(66.0.into());

        style.plate(&palette.view);
        let layout = palette.view.layout();
        layout.set_padding(8.0);
        layout.set_align_self(Align::Center);
        layout.set_align_items(Align::Center);
        layout.set_justify_content(Justify::Center);
        layout.set_flex_wrap(Wrap::Wrap);
        for view in [&*palette.name, &*choice, &*palette.size] {
            palette.view.add_arranged_subview(view);
        }
        palette
    }

    pub fn show(&self, tool: &Tool) {
        self.name.set_text(name(tool.paint));
        self.size.set_value(tool.radius);
        for swatch in &self.swatches {
            Swatch::choose(swatch, tool.paint);
        }
    }
}

fn swatch(paint: Paint, wishes: &Wishes) -> Button {
    let button = Swatch::button(paint);
    let wishes = wishes.clone();
    button.set_on_click(move |_| wishes.ask(Wish::Take(paint)));
    button
}

/// The size of the brush.
fn slider(wishes: &Wishes) -> Slider {
    let slider = Slider::new();
    let mut look = Slider::default_appearance();
    look.track = EDGE.into();
    look.fill = FAINT.into();
    look.thumb = ACCENT.into();
    look.thumb_border = ACCENT.into();
    slider.set_appearance(&look);
    slider.set_minimum_value(Tool::SMALLEST);
    slider.set_maximum_value(Tool::LARGEST);
    slider.layout().set_width(110.0.into());
    slider.set_tooltip("Size");
    let wishes = wishes.clone();
    slider.set_on_value_changed(move |slider| wishes.ask(Wish::Resize(slider.value())));
    slider
}
