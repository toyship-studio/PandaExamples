//! What the world is made of: a file for every matter, with what it is and what it does.

mod grain;
mod matter;
mod nature;

mod acid;
mod air;
mod earth;
mod fire;
mod glass;
mod grass;
mod ice;
mod lamp;
mod lava;
mod oil;
mod powder;
mod sand;
mod smoke;
mod spring;
mod steam;
mod stone;
mod vine;
mod wall;
mod water;
mod wood;

pub use fire::{ignite, throw_flame};
pub use grain::Grain;
pub use matter::{MATTERS, Matter};
pub use nature::{Form, Nature, Rgb};
