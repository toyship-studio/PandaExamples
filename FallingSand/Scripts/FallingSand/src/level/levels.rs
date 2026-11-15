use crate::field::Paint;
use crate::grains::Matter;

/// What is said about a level. What is in it is a picture: `Assets/Levels`.
pub struct Level {
    pub name: &'static str,
    pub hint: &'static str,
    /// What the brush does before anything else is chosen.
    pub paint: Paint,
}

/// In the order they are played in, the same as the pictures in the world.
pub const LEVELS: [Level; 5] = [
    Level {
        name: "The Pond",
        hint: "Dig a way down for the water: the fish is waiting for it.",
        paint: Paint::Dig,
    },
    Level {
        name: "Ice and Fire",
        hint: "Lava melts ice through a wall. In water it turns to stone.",
        paint: Paint::Dig,
    },
    Level {
        name: "The Fuse",
        hint: "Oil carries a flame. Powder breaks stone.",
        paint: Paint::Dig,
    },
    Level {
        name: "The Garden",
        hint: "Vines drink the water. Fire clears them, acid eats stone.",
        paint: Paint::Dig,
    },
    Level {
        name: "Sandbox",
        hint: "Everything is allowed here.",
        paint: Paint::Pour(Matter::Sand),
    },
];

/// The one without a goal.
pub const SANDBOX: usize = LEVELS.len() - 1;
