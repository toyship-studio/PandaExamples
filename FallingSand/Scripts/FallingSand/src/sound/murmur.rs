use bamboo::*;

/// A sound that goes on all the time — running water, a fire — and is as loud as there is much of
/// it.
pub struct Murmur {
    source: EntityHandle,
    /// How much of it is as loud as it gets.
    much: f32,
    volume: f32,
    loudest: f32,
}

/// How quickly it follows, a second.
const QUICKNESS: f32 = 5.0;

impl Murmur {
    pub fn find(tag: &str, much: f32) -> Murmur {
        let source = WorldAPI::find_by_tag(tag);
        let loudest = AudioSourceComponentAPI::get_volume(source);
        AudioSourceComponentAPI::set_volume(source, 0.0); // there is nothing to be heard yet
        Murmur {
            source,
            much,
            volume: 0.0,
            loudest,
        }
    }

    pub fn follow(&mut self, amount: f32, seconds: f32) {
        let volume = (amount / self.much).min(1.0).sqrt();
        self.volume += (volume - self.volume) * (QUICKNESS * seconds).min(1.0);
        AudioSourceComponentAPI::set_volume(self.source, self.volume * self.loudest);
    }
}
