/// Chance, quick to ask: every grain asks several times in a step. The same seed gives the same
/// world.
pub struct Random {
    state: u32,
}

impl Random {
    pub fn new(seed: u32) -> Random {
        Random { state: seed | 1 }
    }

    /// The xorshift of George Marsaglia.
    fn next(&mut self) -> u32 {
        self.state ^= self.state << 13;
        self.state ^= self.state >> 17;
        self.state ^= self.state << 5;
        self.state
    }

    pub fn byte(&mut self) -> u8 {
        (self.next() >> 24) as u8
    }

    /// From 0 up to `end`, without it.
    pub fn below(&mut self, end: u32) -> u32 {
        ((u64::from(self.next()) * u64::from(end)) >> 32) as u32
    }

    pub fn one_in(&mut self, times: u32) -> bool {
        self.below(times) == 0
    }

    /// `share` is out of 255: 0 is never.
    pub fn chance(&mut self, share: u8) -> bool {
        share > 0 && self.byte() < share
    }

    /// To the left or to the right.
    pub fn side(&mut self) -> isize {
        if self.next() & 0x8000 == 0 { -1 } else { 1 }
    }
}
