use std::rc::Rc;

use bamboo::Input;
use pandaui::View;

use super::pad::{Pad, Trail};
use crate::field::{Brush, Paint};
use crate::game::Tool;
use crate::screen::Fit;

/// Makes strokes of the brush out of the way of the pointer.
pub struct Hand {
    /// Goes under the interface.
    pub pad: View,
    trail: Rc<Trail>,
    /// Where the stroke has come to, in grains. None: the brush is up.
    last: Option<(f32, f32)>,
    strokes: Vec<Brush>,
}

/// A finger is wide: on a small screen the spade is no thinner than so many points.
const FINGER: f32 = 9.0;

impl Hand {
    pub fn new() -> Hand {
        let trail = Rc::new(Trail::default());
        Hand {
            pad: View::with_methods(Pad(trail.clone())),
            trail,
            last: None,
            strokes: Vec::new(),
        }
    }

    /// Goes on with the stroke to where the pointer is now. A pointer that is held still draws as
    /// well: sand keeps pouring.
    pub fn draw(&mut self, fit: &Fit, tool: &Tool) {
        let mut places = self.trail.places.take();
        if places.is_empty() && self.trail.held.get() {
            places.extend(self.last.map(|(x, y)| fit.point_at(x, y)));
        }
        for (x, y) in places {
            let to = fit.grain_at(x, y);
            self.strokes.push(Brush {
                from: self.last.unwrap_or(to),
                to,
                radius: radius(fit, tool),
                paint: tool.paint,
            });
            self.last = Some(to);
        }
        if !self.trail.held.get() {
            self.last = None;
        }
    }

    pub fn take_strokes(&mut self) -> Vec<Brush> {
        std::mem::take(&mut self.strokes)
    }

    /// The grain under the mouse, when it is over the field.
    pub fn over(&self, fit: &Fit) -> Option<(f32, f32)> {
        let (x, y) = (Input::get_mouse_position_x(), Input::get_mouse_position_y());
        self.pad
            .is_hovered()
            .then(|| fit.grain_at(x as f32, y as f32))
    }
}

fn radius(fit: &Fit, tool: &Tool) -> f32 {
    match tool.paint {
        Paint::Dig => tool.radius.max(fit.grains(FINGER)),
        _ => tool.radius,
    }
}
