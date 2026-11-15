use bamboo::*;

/// A short sound of something that happens many times in a moment: it is heard a few times a
/// second, a little different every time.
pub struct Often {
    source: EntityHandle,
    /// The least time from one to the next, in seconds.
    pause: f32,
    since: f32,
    count: usize,
}

/// Around the pitch the sound was made at.
const PITCHES: [f32; 7] = [1.0, 0.86, 1.12, 0.93, 1.06, 0.8, 1.2];

impl Often {
    pub fn find(tag: &str, pause: f32) -> Often {
        Often {
            source: WorldAPI::find_by_tag(tag),
            pause,
            since: pause,
            count: 0,
        }
    }

    /// `amount`: how much of it has just happened; `much` of it is as loud as it gets.
    pub fn hear(&mut self, amount: u32, much: f32, seconds: f32) {
        self.since += seconds;
        if amount == 0 || self.since < self.pause {
            return;
        }
        self.since = 0.0;
        self.count += 1;
        let volume = (amount as f32 / much).clamp(0.3, 1.0);
        let pitch = PITCHES[self.count % PITCHES.len()];
        AudioSourceComponentAPI::play_one_shot(self.source, volume, pitch);
    }
}
