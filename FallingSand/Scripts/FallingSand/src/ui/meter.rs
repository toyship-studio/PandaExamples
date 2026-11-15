use std::cell::Cell;

use pandaui::*;

use super::style::{EDGE, GOOD, PLATE, WATER};
use crate::level::Bowl;
use crate::screen::Fit;

/// A bar under the bowl: how much of the water is there.
pub struct Meter {
    pub view: View,
    /// The middle of the bowl, its floor and its width, in grains.
    bowl: (f32, f32, f32),
    fit: Option<Fit>,
}

/// The way it is drawn.
#[derive(Default)]
struct Bar {
    filled: Cell<f32>,
}

const HEIGHT: f32 = 10.0;

impl Meter {
    pub fn new() -> Meter {
        let view = View::with_methods(Bar::default());
        view.layout().set_position_type(PositionType::Absolute);
        view.set_user_interaction_enabled(false);
        Meter {
            view,
            bowl: (0.0, 0.0, 0.0),
            fit: None,
        }
    }

    pub fn open(&mut self, bowl: &Bowl) {
        let (left, right) = (bowl.left as f32, bowl.right as f32 + 1.0);
        self.bowl = ((left + right) / 2.0, bowl.bottom as f32 + 1.0, right - left);
        self.fit = None;
        self.view.set_hidden(!bowl.is_there());
    }

    /// `filled`: from 0 to 1.
    pub fn show(&self, filled: f32) {
        if let Some(bar) = self.view.methods::<Bar>() {
            if bar.filled.replace(filled) != filled {
                self.view.set_needs_display();
            }
        }
    }

    pub fn fit(&mut self, fit: &Fit) {
        if self.fit.replace(*fit) == Some(*fit) {
            return;
        }
        let (middle, floor, across) = self.bowl;
        let (x, y) = fit.point_at(middle, floor + 7.0); // under the wall of the bowl
        let width = fit.points(across);
        let layout = self.view.layout();
        layout.set_position(Edge::Left, (x - width / 2.0).into());
        layout.set_position(Edge::Top, y.into());
        layout.set_size(Size::new(width, HEIGHT));
    }
}

impl ViewMethods for Bar {
    fn draw(&self, view: &View, bounds: Rect) {
        let Some(context) = view.context() else {
            return;
        };
        let renderer = context.renderer();
        let filled = self.filled.get();
        let color = if filled < 1.0 { WATER } else { GOOD };
        let inside = Size::new((bounds.size.width - 4.0) * filled, bounds.size.height - 4.0);
        renderer.draw_rounded_rect(bounds, 4.0.into(), PLATE);
        renderer.draw_rounded_rect(Rect::new(Point::new(2.0, 2.0), inside), 2.0.into(), color);
        renderer.draw_rounded_rect_border(bounds, 4.0.into(), 1.0, EDGE);
    }
}
