//! A level: a picture that is read into a field, the bowl in it and the fish in the bowl.

mod bowl;
mod fish;
mod levels;
mod map;
mod tones;

pub use bowl::{Bowl, Filled};
pub use fish::Fish;
pub use levels::{LEVELS, SANDBOX};
pub use map::read;
