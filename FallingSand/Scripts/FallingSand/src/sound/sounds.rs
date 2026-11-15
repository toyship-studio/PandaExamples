use bamboo::*;

use super::murmur::Murmur;
use super::often::Often;
use crate::game::Stage;
use crate::work::Report;

/// The sounds of the game. Each is an entity of the world with an audio source: the clip and the
/// volume are chosen there.
pub struct Sounds {
    water: Murmur,
    fire: Murmur,
    dig: Often,
    pour: Often,
    hiss: Often,
    blast: Often,
    won: EntityHandle,
    lost: EntityHandle,
    click: EntityHandle,
}

impl Sounds {
    pub fn find() -> Sounds {
        Sounds {
            water: Murmur::find("Water", 700.0),
            fire: Murmur::find("Fire", 500.0),
            dig: Often::find("Dig", 0.08),
            pour: Often::find("Pour", 0.08),
            hiss: Often::find("Hiss", 0.12),
            blast: Often::find("Blast", 0.09),
            won: WorldAPI::find_by_tag("Won"),
            lost: WorldAPI::find_by_tag("Lost"),
            click: WorldAPI::find_by_tag("Click"),
        }
    }

    pub fn hear(&mut self, report: &Report, seconds: f32) {
        let events = &report.events;
        let burning = report.burning as f32 + 0.05 * report.lava as f32;
        self.water.follow(events.flowed as f32, seconds);
        self.fire.follow(burning, seconds);
        self.dig.hear(events.dug, 60.0, seconds);
        self.pour.hear(events.poured, 40.0, seconds);
        self.hiss.hear(events.hissed, 12.0, seconds);
        self.blast.hear(events.blasts, 6.0, seconds);
    }

    pub fn end(&self, stage: Stage) {
        let source = if stage == Stage::Won {
            self.won
        } else {
            self.lost
        };
        AudioSourceComponentAPI::play(source);
    }

    pub fn click(&self) {
        AudioSourceComponentAPI::play_one_shot(self.click, 1.0, 1.0);
    }
}
