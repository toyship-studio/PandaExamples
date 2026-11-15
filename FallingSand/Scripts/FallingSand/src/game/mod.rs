//! The game: the script of the world, the round that is played, when it is won and what is kept.

mod assets;
#[allow(clippy::module_inception)]
mod game;
mod judge;
mod progress;
mod round;
mod tool;
mod wish;

pub use game::Game;
pub use judge::{Loss, Stage};
pub use progress::Progress;
pub use tool::Tool;
pub use wish::{Wish, Wishes};
