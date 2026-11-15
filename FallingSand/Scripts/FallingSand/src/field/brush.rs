use super::Field;
use crate::grains::{Form, Matter};

/// A stroke of the brush: from where it was to where it is now.
#[derive(Clone, Copy)]
pub struct Brush {
    pub from: (f32, f32),
    pub to: (f32, f32),
    pub radius: f32,
    pub paint: Paint,
}

#[derive(Clone, Copy, PartialEq)]
pub enum Paint {
    /// The spade: takes what is soft.
    Dig,
    /// Takes everything.
    Clear,
    /// Puts grains where there is room.
    Pour(Matter),
}

impl Field {
    pub fn stroke(&mut self, brush: &Brush) {
        let reach = brush.radius.ceil() as i32;
        let (left, right) = ends(brush.from.0, brush.to.0, reach);
        let (top, bottom) = ends(brush.from.1, brush.to.1, reach);
        for y in top..=bottom {
            for x in left..=right {
                let Some(at) = Field::find(x, y) else {
                    continue;
                };
                if brush.distance(x as f32 + 0.5, y as f32 + 0.5) <= brush.radius {
                    self.paint(at, brush.paint);
                }
            }
        }
    }

    fn paint(&mut self, at: usize, paint: Paint) {
        let matter = self.matter(at);
        match paint {
            Paint::Dig if matter.nature().soft => {
                self.put(at, Matter::Air);
                self.events.dug += 1;
            }
            Paint::Clear => self.put(at, Matter::Air),
            Paint::Pour(poured) if matter == Matter::Air && self.lets_in(poured) => {
                self.put(at, poured);
                self.events.poured += 1;
            }
            _ => {}
        }
    }

    /// What moves comes as a drizzle, what stays comes whole.
    fn lets_in(&mut self, matter: Matter) -> bool {
        matter.nature().form == Form::Solid || self.random.one_in(6)
    }
}

impl Brush {
    /// From a point to the line the brush went along.
    fn distance(&self, x: f32, y: f32) -> f32 {
        let (along_x, along_y) = (self.to.0 - self.from.0, self.to.1 - self.from.1);
        let (to_x, to_y) = (x - self.from.0, y - self.from.1);
        let length = (along_x * along_x + along_y * along_y).max(0.001);
        let share = ((to_x * along_x + to_y * along_y) / length).clamp(0.0, 1.0);
        (to_x - along_x * share).hypot(to_y - along_y * share)
    }
}

fn ends(a: f32, b: f32, reach: i32) -> (i32, i32) {
    (
        a.min(b).floor() as i32 - reach,
        a.max(b).ceil() as i32 + reach,
    )
}
