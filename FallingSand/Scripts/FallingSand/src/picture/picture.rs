use super::Sprite;
use super::colors::{Colors, Pixel, mix, pixel};
use crate::field::{Field, HEIGHT, WIDTH};
use crate::grains::{MATTERS, Matter};
use crate::level::Fish;

/// The picture of the field, a pixel for a grain, and how many grains of what there are in it.
pub struct Picture {
    /// The rows from the top, four bytes a pixel.
    pub pixels: Vec<u8>,
    census: [u32; MATTERS.len()],
    colors: Colors,
}

impl Picture {
    pub fn new() -> Picture {
        Picture {
            pixels: vec![0; WIDTH * HEIGHT * 4],
            census: [0; MATTERS.len()],
            colors: Colors::new(),
        }
    }

    pub fn count(&self, matter: Matter) -> u32 {
        self.census[matter as usize]
    }

    pub fn paint(&mut self, field: &Field) {
        self.census.fill(0);
        for (y, row) in self.pixels.chunks_exact_mut(WIDTH * 4).enumerate() {
            for (pixel, &grain) in row.chunks_exact_mut(4).zip(field.row(y)) {
                self.census[grain.matter as usize] += 1;
                pixel.copy_from_slice(&self.colors.of(grain));
            }
        }
    }

    /// The fish, behind the water it is in.
    pub fn paint_fish(&mut self, fish: &Fish, sprite: &Sprite) {
        let first = if fish.flops { 2 } else { 0 };
        let frame = first + usize::from(fish.beat.fract() > 0.5);
        let left = (fish.x - sprite.width as f32 / 2.0).round() as usize;
        let top = (fish.y - sprite.height as f32 / 2.0).round() as usize;
        for y in 0..sprite.height {
            for x in 0..sprite.width {
                let from = if fish.looks_left {
                    sprite.width - 1 - x
                } else {
                    x
                };
                if let Some(color) = sprite.color(frame, from, y) {
                    self.behind_water(left + x, top + y, color);
                }
            }
        }
    }

    fn behind_water(&mut self, x: usize, y: usize, color: [u8; 3]) {
        if x >= WIDTH || y >= HEIGHT {
            return;
        }
        let at = (y * WIDTH + x) * 4;
        let there: Pixel = [
            self.pixels[at],
            self.pixels[at + 1],
            self.pixels[at + 2],
            self.pixels[at + 3],
        ];
        let through = if there[3] > 0 { 0.8 } else { 1.0 };
        let color = mix([there[0], there[1], there[2]], color, through);
        self.pixels[at..at + 4].copy_from_slice(&pixel(color, 1.0, 0.0));
    }
}
