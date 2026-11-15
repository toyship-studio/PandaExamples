use std::sync::Arc;

use super::{Order, Report};
use crate::field::Field;
use crate::grains::Matter;
use crate::level::{Bowl, Fish};
use crate::picture::{Light, Picture, Sprite};

/// Everything the work is done with. It is at one place at a time — with the game or with the
/// job — because it is moved from one to the other: the compiler sees to it that nobody looks at
/// the world while it changes, and there is nothing to lock.
pub struct Bench {
    pub field: Field,
    pub bowl: Bowl,
    pub fish: Fish,
    pub sprite: Arc<Sprite>,
    pub picture: Picture,
    pub light: Light,
    pub report: Report,
}

impl Bench {
    pub fn new((field, bowl): (Field, Bowl), sprite: Arc<Sprite>) -> Bench {
        Bench {
            field,
            fish: Fish::new(&bowl),
            bowl,
            sprite,
            picture: Picture::new(),
            light: Light::new(),
            report: Report::default(),
        }
    }

    pub fn work(&mut self, order: &Order) {
        for brush in &order.strokes {
            self.field.stroke(brush);
        }
        for _ in 0..order.steps {
            self.field.step();
        }
        self.picture.paint(&self.field);
        self.light.shine(&self.field);
        self.report = self.look();
        if self.bowl.is_there() {
            let surface = self.bowl.surface(self.report.bowl);
            self.fish.live(&self.bowl, surface, order.seconds);
            self.picture.paint_fish(&self.fish, &self.sprite);
        }
    }

    fn look(&mut self) -> Report {
        let count = |matter| self.picture.count(matter);
        Report {
            bowl: self.bowl.look(&self.field),
            water: count(Matter::Water) + count(Matter::Ice) + count(Matter::Steam),
            burning: count(Matter::Fire),
            lava: count(Matter::Lava),
            events: std::mem::take(&mut self.field.events),
        }
    }
}
