use crate::work::Report;

/// How the level goes.
#[derive(Clone, Copy, PartialEq)]
pub enum Stage {
    Playing,
    Won,
    Lost(Loss),
}

#[derive(Clone, Copy, PartialEq)]
pub enum Loss {
    /// There is too little water left in the whole level.
    Dry,
    /// Lava or acid is in the bowl.
    Harm,
}

/// Says when a level is won or lost. What decides it has to last for a while: a splash that comes
/// and goes decides nothing.
pub struct Judge {
    pub stage: Stage,
    /// How much water is enough. Zero: there is nothing to win.
    needs: u32,
    full_for: f32,
    dry_for: f32,
    harmed_for: f32,
}

const FULL: f32 = 0.6;
const DRY: f32 = 2.5;
const HARMED: f32 = 1.5;

/// The share of the needed water that may be something else before the fish minds.
const BEARABLE: f32 = 0.08;

impl Judge {
    pub fn new(needs: u32) -> Judge {
        Judge {
            stage: Stage::Playing,
            needs,
            full_for: 0.0,
            dry_for: 0.0,
            harmed_for: 0.0,
        }
    }

    /// Returns the end of the level, once.
    pub fn look(&mut self, report: &Report, seconds: f32) -> Option<Stage> {
        if self.needs == 0 || self.stage != Stage::Playing {
            return None;
        }
        let harm = report.bowl.harm as f32 > self.needs as f32 * BEARABLE;
        last(&mut self.full_for, report.bowl.water >= self.needs, seconds);
        last(&mut self.dry_for, report.water < self.needs, seconds);
        last(&mut self.harmed_for, harm, seconds);

        self.stage = if self.full_for > FULL {
            Stage::Won
        } else if self.harmed_for > HARMED {
            Stage::Lost(Loss::Harm)
        } else if self.dry_for > DRY {
            Stage::Lost(Loss::Dry)
        } else {
            return None;
        };
        Some(self.stage)
    }

    /// How much of the needed water is in the bowl, from 0 to 1.
    pub fn filled(&self, report: &Report) -> f32 {
        (report.bowl.water as f32 / self.needs.max(1) as f32).min(1.0)
    }
}

/// Counts the time something has been so.
fn last(time: &mut f32, so: bool, seconds: f32) {
    *time = if so { *time + seconds } else { 0.0 };
}
