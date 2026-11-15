use crate::field::Events;
use crate::level::Filled;

/// What there is to tell of the world after the work.
#[derive(Clone, Copy, Default)]
pub struct Report {
    pub bowl: Filled,
    /// All the water there is, with the ice and the steam that will be water.
    pub water: u32,
    pub burning: u32,
    pub lava: u32,
    pub events: Events,
}
