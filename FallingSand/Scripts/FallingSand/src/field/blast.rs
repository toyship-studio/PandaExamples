use super::Field;
use crate::grains::{Form, Matter};

/// How far a grain of powder breaks what is around it.
const REACH: i32 = 9;

/// How many of them go off in a step: a heap goes one part after another.
const AT_ONCE: usize = 6;

impl Field {
    /// The powder at a place has caught fire: it goes off when its turn comes.
    pub fn explode(&mut self, at: usize) {
        self.blasts.push(at);
    }

    pub(super) fn go_off(&mut self) {
        for _ in 0..AT_ONCE.min(self.blasts.len()) {
            let next = self.random.below(self.blasts.len() as u32) as usize;
            let at = self.blasts.swap_remove(next);
            self.blast(at);
        }
    }

    fn blast(&mut self, center: usize) {
        self.events.blasts += 1;
        for y in -REACH..=REACH {
            for x in -REACH..=REACH {
                if x * x + y * y <= REACH * REACH {
                    self.shatter(self.beside(center, x, y));
                }
            }
        }
    }

    /// What a blast makes of a grain.
    fn shatter(&mut self, at: usize) {
        let matter = self.matter(at);
        let holds = matches!(matter, Matter::Wall | Matter::Glass | Matter::Fire);
        if holds || matter.nature().form == Form::Liquid {
            return;
        }
        let left = match self.random.below(16) {
            0..=2 => Matter::Fire,
            3..=4 => Matter::Smoke,
            5 if matter == Matter::Stone => Matter::Sand,
            _ => Matter::Air,
        };
        self.put(at, left);
        if matter == Matter::Powder {
            self.explode(at);
        }
    }
}
