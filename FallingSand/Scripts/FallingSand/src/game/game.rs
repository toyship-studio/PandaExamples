use bamboo::*;

use super::assets::Assets;
use super::round::Round;

/// The script of the world. The assets of the game are chosen in the inspector, what is done with
/// them is said in `Round`.
#[derive(Default)]
pub struct Game {
    entity: EntityHandle,
    /// The material that draws the field.
    glass: MaterialHandle,
    /// The pictures of the levels and what is behind them, in the order of `level::LEVELS`.
    levels: Vec<TextureHandle>,
    backdrops: Vec<TextureHandle>,
    fish: TextureHandle,
    font: FontHandle,
    round: Option<Round>,
}

script!(Game {
    glass,
    levels,
    backdrops,
    fish,
    font
});

impl Script for Game {
    fn start(&mut self) {
        self.round = Some(Round::new(Assets {
            glass: self.glass,
            levels: self.levels.clone(),
            backdrops: self.backdrops.clone(),
            fish: self.fish,
            font: self.font,
        }));
    }

    fn update(&mut self, delta_time: f32) {
        if let Some(round) = &mut self.round {
            round.update(delta_time);
        }
    }

    fn shutdown(&mut self) {
        self.round = None;
    }
}
