use super::Bowl;
use crate::field::Random;

/// The goldfish. It swims where it is deep enough and flops on the bottom where it is not.
pub struct Fish {
    /// Its middle, in grains.
    pub x: f32,
    pub y: f32,
    /// Whether it looks to the left.
    pub looks_left: bool,
    pub flops: bool,
    /// How far it is in the movement of its tail: a whole number is one there and back.
    pub beat: f32,
    speed: (f32, f32),
    goal: (f32, f32),
    random: Random,
}

/// The water it needs to swim, in grains.
const DEEP: f32 = 11.0;

/// From its middle to the glass and to the surface, at the least.
const ROOM: (f32, f32) = (11.0, 6.0);

impl Fish {
    pub fn new(bowl: &Bowl) -> Fish {
        let middle = (bowl.left + bowl.right) as f32 / 2.0;
        Fish {
            x: middle,
            y: bowl.bottom as f32 - 3.0,
            looks_left: false,
            flops: true,
            beat: 0.0,
            speed: (0.0, 0.0),
            goal: (middle, 0.0),
            random: Random::new(77),
        }
    }

    pub fn live(&mut self, bowl: &Bowl, surface: f32, seconds: f32) {
        let floor = bowl.bottom as f32;
        self.flops = floor - surface < DEEP;
        if self.flops {
            self.flop(floor - 3.0, seconds);
        } else {
            self.swim(bowl, surface, seconds);
        }
        self.x = self
            .x
            .clamp(bowl.left as f32 + ROOM.0, bowl.right as f32 - ROOM.0);
    }

    /// It jumps where it lies.
    fn flop(&mut self, floor: f32, seconds: f32) {
        self.beat += 2.5 * seconds;
        self.speed.1 += 160.0 * seconds;
        self.y += self.speed.1 * seconds;
        self.x += self.speed.0 * seconds;
        if self.y >= floor {
            self.y = floor;
            self.speed = (0.0, 0.0);
            if self.random.one_in(40) {
                let aside = self.random.side() as f32;
                self.speed = (9.0 * aside, -30.0);
                self.looks_left = aside < 0.0;
            }
        }
    }

    /// It goes to a place in the water, then to another one.
    fn swim(&mut self, bowl: &Bowl, surface: f32, seconds: f32) {
        let (top, floor) = (surface + ROOM.1, bowl.bottom as f32 - ROOM.1 + 2.0);
        let there = (self.goal.0 - self.x).hypot(self.goal.1 - self.y) < 5.0;
        if there || self.random.one_in(240) {
            let wide = bowl.right as f32 - bowl.left as f32 - 2.0 * ROOM.0;
            self.goal.0 = bowl.left as f32 + ROOM.0 + wide * self.share();
            self.goal.1 = top + (floor - top).max(0.0) * self.share();
        }
        let pull = (1.6 * seconds).min(1.0);
        self.speed.0 += ((self.goal.0 - self.x).clamp(-20.0, 20.0) - self.speed.0) * pull;
        self.speed.1 += ((self.goal.1 - self.y).clamp(-8.0, 8.0) - self.speed.1) * pull;
        self.x += self.speed.0 * seconds;
        self.y = (self.y + self.speed.1 * seconds).clamp(top.min(floor), floor);
        self.beat += (1.0 + self.speed.0.abs() / 9.0) * seconds;
        if self.speed.0.abs() > 2.0 {
            self.looks_left = self.speed.0 < 0.0;
        }
    }

    fn share(&mut self) -> f32 {
        f32::from(self.random.byte()) / 255.0
    }
}
