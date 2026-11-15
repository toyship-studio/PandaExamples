use std::cell::Cell;

use pandaui::*;

use super::style::{ACCENT, EDGE, TEXT};
use crate::field::Paint;
use crate::grains::Rgb;

/// A button of the palette: a handful of the matter it stands for, as its grains look.
pub struct Swatch {
    paint: Paint,
    chosen: Cell<bool>,
}

const SIDE: f32 = 34.0;
const GRAINS: usize = 6;

impl Swatch {
    pub fn button(paint: Paint) -> Button {
        let chosen = Cell::new(false);
        let button = View::derived(Swatch { paint, chosen }, Button::new);
        button.set_tooltip(name(paint));
        button
    }

    pub fn choose(button: &Button, paint: Paint) {
        if let Some(swatch) = button.methods::<Swatch>() {
            swatch.chosen.set(swatch.paint == paint);
            button.set_needs_display();
        }
    }
}

pub fn name(paint: Paint) -> &'static str {
    match paint {
        Paint::Pour(matter) => matter.nature().name,
        Paint::Clear | Paint::Dig => "Nothing",
    }
}

impl ViewMethods for Swatch {
    fn intrinsic_content_size(&self, _: &View) -> Size {
        Size::new(SIDE, SIDE)
    }

    fn draw(&self, view: &View, bounds: Rect) {
        let Some(context) = view.context() else {
            return;
        };
        let renderer = context.renderer();
        let edge = match (self.chosen.get(), view.is_hovered()) {
            (true, _) => ACCENT,
            (_, true) => TEXT,
            _ => EDGE,
        };
        let width = if self.chosen.get() { 3.0 } else { 1.0 };
        match self.paint {
            Paint::Pour(matter) => draw_grains(renderer, bounds, matter.nature().colors),
            Paint::Clear | Paint::Dig => {
                let size = bounds.size;
                let (from, to) = (
                    Point::new(9.0, 9.0),
                    Point::new(size.width - 9.0, size.height - 9.0),
                );
                renderer.draw_line(from, to, 3.0, TEXT);
                renderer.draw_line(
                    Point::new(to.x, from.y),
                    Point::new(from.x, to.y),
                    3.0,
                    TEXT,
                );
            }
        }
        renderer.draw_rounded_rect_border(bounds, 4.0.into(), width, edge);
    }
}

fn draw_grains(renderer: UIRenderer, bounds: Rect, (dark, light): (Rgb, Rgb)) {
    let side = (bounds.size.width - 6.0) / GRAINS as f32;
    for i in 0..GRAINS * GRAINS {
        let tone = ((i + 1) * 7919 % 97 % 11) as f32 / 10.0; // no two neighbors are alike
        let [r, g, b] = std::array::from_fn(|c| {
            let (dark, light) = (f32::from(dark[c]), f32::from(light[c]));
            (dark + (light - dark) * tone) / 255.0
        });
        let place = Point::new(
            3.0 + (i % GRAINS) as f32 * side,
            3.0 + (i / GRAINS) as f32 * side,
        );
        renderer.draw_rect(
            Rect::new(place, Size::new(side, side)),
            Color::new(r, g, b, 1.0),
        );
    }
}
