use super::Field;
use super::field::{DOWN, LEFT, RIGHT, UP};
use crate::grains::{Form, Matter};

// How a grain moves: the matters are made of these.
impl Field {
    /// It falls: straight down as far as two grains in a step, or down and aside. Returns where
    /// it is now, nothing when it lies.
    pub fn fall(&mut self, at: usize) -> Option<usize> {
        let below = at.wrapping_add_signed(DOWN);
        if self.sinks(at, below) {
            self.swap(at, below);
            let next = below.wrapping_add_signed(DOWN);
            if self.matter(next) == Matter::Air {
                self.swap(below, next);
                return Some(self.fell(next));
            }
            return Some(self.fell(below));
        }
        let side = self.random.side();
        for aside in [
            below.wrapping_add_signed(side),
            below.wrapping_add_signed(-side),
        ] {
            if self.sinks(at, aside) {
                self.swap(at, aside);
                return Some(self.fell(aside));
            }
        }
        None
    }

    /// It goes straight down when there is nothing under it.
    pub fn sink(&mut self, at: usize) {
        let below = at.wrapping_add_signed(DOWN);
        if self.matter(below).nature().form == Form::Gas {
            self.swap(at, below);
        }
    }

    /// It runs along the ground until there is where to fall. What is in its way turns it back.
    pub fn flow(&mut self, at: usize, reach: usize) {
        let life = self.grain(at).life;
        let way = if life & 1 == 0 { RIGHT } else { LEFT };
        let mut to = at;
        for _ in 0..reach {
            let next = to.wrapping_add_signed(way);
            if !self.sinks(at, next) {
                break;
            }
            to = next;
            // Over an edge one falls at once and another flies on: a stream is as thick as it is.
            if self.sinks(at, to.wrapping_add_signed(DOWN)) && self.random.one_in(2) {
                break;
            }
        }
        if to == at {
            self.set_life(at, life ^ 1);
        } else {
            self.swap(at, to);
        }
    }

    /// It goes up through what is heavier.
    pub fn rise(&mut self, at: usize) -> bool {
        let above = at.wrapping_add_signed(UP + self.random.below(3) as isize - 1);
        let rises = self.floats(at, above);
        if rises {
            self.swap(at, above);
        }
        rises
    }

    /// A gas on its way: up, and aside under a ceiling.
    pub fn drift(&mut self, at: usize) {
        if self.random.one_in(2) || self.rise(at) {
            return;
        }
        let aside = at.wrapping_add_signed(self.random.side());
        if self.floats(at, aside) {
            self.swap(at, aside);
        }
    }

    /// Whether the grain goes down through the other one.
    fn sinks(&self, at: usize, other: usize) -> bool {
        let below = self.matter(other).nature();
        let gives_way = matches!(below.form, Form::Gas | Form::Liquid);
        gives_way && below.weight < self.matter(at).nature().weight
    }

    /// Whether the grain goes up through the other one.
    fn floats(&self, at: usize, other: usize) -> bool {
        let above = self.matter(other).nature();
        let gives_way = matches!(above.form, Form::Gas | Form::Liquid);
        gives_way && above.weight > self.matter(at).nature().weight
    }

    fn fell(&mut self, at: usize) -> usize {
        self.events.flowed += u32::from(self.matter(at) == Matter::Water);
        at
    }
}
