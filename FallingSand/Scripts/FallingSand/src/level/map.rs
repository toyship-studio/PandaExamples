use super::{Bowl, tones};
use crate::field::{Field, HEIGHT, WIDTH};
use crate::grains::{MATTERS, Matter, Rgb};

/// The color of the inside of the bowl in the picture: air that water has to come to.
const GOAL: Rgb = [255, 79, 216];

/// The lowest rows of the bowl have a little water from the start: a fish is there.
const PUDDLE: usize = 6;

/// Reads a level: a pixel is a grain, and its color says of what. `pixels` are the rows of the
/// picture from the top, four bytes a pixel. A pixel that is transparent is air.
pub fn read(pixels: &[u8], seed: u32) -> (Field, Bowl) {
    let mut field = Field::new(seed);
    let mut goal = Vec::new();
    for (i, pixel) in pixels.chunks_exact(4).take(WIDTH * HEIGHT).enumerate() {
        let (x, y) = (i % WIDTH, i / WIDTH);
        let ink = [pixel[0], pixel[1], pixel[2]];
        if pixel[3] < 128 {
            continue;
        }
        if far(ink, GOAL) < far(ink, matter_of(ink).nature().ink) {
            goal.push((x, y));
        } else {
            let grain = field.random.byte();
            field.put_toned(Field::at(x, y), matter_of(ink), tones::tone(x, y, grain));
        }
    }
    let bowl = Bowl::new(&goal);
    for &(x, y) in goal.iter().filter(|(_, y)| y + PUDDLE > bowl.bottom) {
        field.put(Field::at(x, y), Matter::Water);
    }
    (field, bowl)
}

/// The matter whose color is the nearest: a picture that was saved with a small loss is read too.
fn matter_of(ink: Rgb) -> Matter {
    let inked = MATTERS.iter().skip(1); // air has no color
    let nearest = inked.min_by_key(|matter| far(ink, matter.nature().ink));
    *nearest.unwrap_or(&Matter::Air)
}

fn far(a: Rgb, b: Rgb) -> i32 {
    a.iter()
        .zip(b)
        .map(|(&a, b)| (i32::from(a) - i32::from(b)).pow(2))
        .sum()
}
