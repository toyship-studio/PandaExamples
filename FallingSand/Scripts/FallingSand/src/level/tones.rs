//! The tones of what lies in the ground: streaks and spots, so that earth looks like earth and not
//! like noise.

/// The tone of the grain at a place; `own` is what chance gave it.
pub fn tone(x: usize, y: usize, own: u8) -> u8 {
    let (x, y) = (x as f32, y as f32);
    let streaks = noise(x / 34.0, y / 5.0);
    let spots = noise(x / 9.0 + 70.0, y / 7.0 + 30.0);
    let own = f32::from(own) / 255.0;
    (255.0 * (0.4 * streaks + 0.35 * spots + 0.25 * own)) as u8
}

/// Smooth noise from 0 to 1: a number for every corner of a grid, and between them the way from
/// one to another.
fn noise(x: f32, y: f32) -> f32 {
    let (left, top) = (x.floor(), y.floor());
    let (across, down) = (smooth(x - left), smooth(y - top));
    let corner = |right: f32, below: f32| hash(left + right, top + below);
    let above = mix(corner(0.0, 0.0), corner(1.0, 0.0), across);
    let below = mix(corner(0.0, 1.0), corner(1.0, 1.0), across);
    mix(above, below, down)
}

fn hash(x: f32, y: f32) -> f32 {
    let mut h =
        (x as i32 as u32).wrapping_mul(0x9E37_79B1) ^ (y as i32 as u32).wrapping_mul(0x85EB_CA77);
    h = (h ^ (h >> 15)).wrapping_mul(0x2C1B_3C6D);
    ((h ^ (h >> 13)) & 0xFFFF) as f32 / 65535.0
}

fn smooth(share: f32) -> f32 {
    share * share * (3.0 - 2.0 * share)
}

fn mix(a: f32, b: f32, share: f32) -> f32 {
    a + (b - a) * share
}
