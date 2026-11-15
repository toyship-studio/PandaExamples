use super::{Events, Random};
use crate::grains::{Grain, Matter};

/// The size of the world in grains.
pub const WIDTH: usize = 480;
pub const HEIGHT: usize = 272;

/// The grains lie in one row after another. A border of wall goes around them, so that a grain
/// never has to ask whether there is anything beside it.
const ROW: usize = WIDTH + 2;

/// From a grain to the ones around it.
pub const UP: isize = -(ROW as isize);
pub const DOWN: isize = ROW as isize;
pub const LEFT: isize = -1;
pub const RIGHT: isize = 1;
pub const SIDES: [isize; 4] = [UP, LEFT, RIGHT, DOWN];
pub const AROUND: [isize; 8] = [UP - 1, UP, UP + 1, LEFT, RIGHT, DOWN - 1, DOWN, DOWN + 1];

pub struct Field {
    grains: Vec<Grain>,
    /// The number of the step it is in: a grain that moved in it has it for a stamp.
    pub(super) now: u8,
    /// Powder that caught fire and has not gone off yet.
    pub(super) blasts: Vec<usize>,
    pub random: Random,
    pub events: Events,
}

impl Field {
    /// An empty world inside of its walls.
    pub fn new(seed: u32) -> Field {
        let mut field = Field {
            grains: vec![Grain::WALL; ROW * (HEIGHT + 2)],
            now: 0,
            blasts: Vec::new(),
            random: Random::new(seed),
            events: Events::default(),
        };
        for y in 0..HEIGHT {
            let start = Field::at(0, y);
            field.grains[start..start + WIDTH].fill(Grain::AIR);
        }
        field
    }

    /// The place of a grain: `x` from the left, `y` from the top.
    pub fn at(x: usize, y: usize) -> usize {
        (y + 1) * ROW + x + 1
    }

    /// The same for a point that may be past the edge.
    pub fn find(x: i32, y: i32) -> Option<usize> {
        let inside = (0..WIDTH as i32).contains(&x) && (0..HEIGHT as i32).contains(&y);
        inside.then(|| Field::at(x as usize, y as usize))
    }

    /// The grains of a row, from the left.
    pub fn row(&self, y: usize) -> &[Grain] {
        let start = Field::at(0, y);
        &self.grains[start..start + WIDTH]
    }

    pub fn matter(&self, at: usize) -> Matter {
        self.grains[at].matter
    }

    pub(super) fn grain(&self, at: usize) -> Grain {
        self.grains[at]
    }

    /// Another grain in the place of the one that was there.
    pub fn put(&mut self, at: usize, matter: Matter) {
        let tone = self.random.byte();
        self.put_toned(at, matter, tone);
    }

    pub fn put_toned(&mut self, at: usize, matter: Matter, tone: u8) {
        let (from, to) = matter.nature().lives;
        let life = from + self.random.below(u32::from(to - from) + 1) as u8;
        self.grains[at] = Grain {
            matter,
            tone,
            life,
            stamp: self.now,
        };
    }

    /// Two grains change places: this is how everything moves.
    pub(super) fn swap(&mut self, a: usize, b: usize) {
        self.grains.swap(a, b);
        self.grains[a].stamp = self.now;
        self.grains[b].stamp = self.now;
    }

    pub fn set_life(&mut self, at: usize, life: u8) {
        self.grains[at].life = life;
    }

    /// The grain is a step older. Returns how many steps it has left.
    pub fn age(&mut self, at: usize) -> u8 {
        let life = &mut self.grains[at].life;
        *life = life.saturating_sub(1);
        *life
    }

    /// How many of the eight grains around are of a matter.
    pub fn around(&self, at: usize, matter: Matter) -> usize {
        AROUND
            .iter()
            .filter(|&&side| self.matter(at.wrapping_add_signed(side)) == matter)
            .count()
    }

    /// The place so many grains to the right of this one and down; past the edge — this one.
    pub fn beside(&self, at: usize, right: i32, down: i32) -> usize {
        let (x, y) = ((at % ROW) as i32 - 1, (at / ROW) as i32 - 1);
        Field::find(x + right, y + down).unwrap_or(at)
    }

    /// Some place not farther than `reach` from this one.
    pub fn somewhere_near(&mut self, at: usize, reach: u32) -> usize {
        let mut aside = || self.random.below(2 * reach + 1) as i32 - reach as i32;
        let (right, down) = (aside(), aside());
        self.beside(at, right, down)
    }
}
