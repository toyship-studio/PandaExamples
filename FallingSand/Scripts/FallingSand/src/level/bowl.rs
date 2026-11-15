use crate::field::Field;
use crate::grains::Matter;

/// The bowl of the fish: the places inside of it, which water has to come to.
pub struct Bowl {
    places: Vec<usize>,
    pub left: usize,
    pub right: usize,
    pub bottom: usize,
}

/// What is in the bowl.
#[derive(Clone, Copy, Default)]
pub struct Filled {
    pub water: u32,
    /// Lava, acid and fire: a fish does not live with them.
    pub harm: u32,
}

/// How much of the bowl water has to take.
const ENOUGH: f32 = 0.8;

impl Bowl {
    pub fn new(places: &[(usize, usize)]) -> Bowl {
        let columns = || places.iter().map(|&(x, _)| x);
        Bowl {
            places: places.iter().map(|&(x, y)| Field::at(x, y)).collect(),
            left: columns().min().unwrap_or(0),
            right: columns().max().unwrap_or(0),
            bottom: places.iter().map(|&(_, y)| y).max().unwrap_or(0),
        }
    }

    /// A level without a bowl has nothing to fill.
    pub fn is_there(&self) -> bool {
        !self.places.is_empty()
    }

    /// How many grains of water are enough.
    pub fn needs(&self) -> u32 {
        (self.places.len() as f32 * ENOUGH) as u32
    }

    pub fn look(&self, field: &Field) -> Filled {
        let mut filled = Filled::default();
        for &at in &self.places {
            match field.matter(at) {
                Matter::Water => filled.water += 1,
                Matter::Lava | Matter::Acid | Matter::Fire => filled.harm += 1,
                _ => {}
            }
        }
        filled
    }

    /// The row the water stands at when it has come to rest.
    pub fn surface(&self, filled: Filled) -> f32 {
        let across = (self.right - self.left + 1) as f32;
        (self.bottom + 1) as f32 - filled.water as f32 / across
    }
}
