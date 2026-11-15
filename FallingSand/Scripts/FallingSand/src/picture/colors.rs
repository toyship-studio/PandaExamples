use crate::grains::{Grain, MATTERS, Matter, Nature, Rgb};

/// Four bytes the shader reads. The color is already multiplied by the opacity. The fourth byte up
/// to 127 is the opacity; above that the grain hides everything, and the rest is how it glows.
pub type Pixel = [u8; 4];

const TONES: usize = 64;

/// The pixels of every matter in every tone, made once.
pub struct Colors {
    pixels: Vec<[Pixel; TONES]>,
}

impl Colors {
    pub fn new() -> Colors {
        let tones = |matter: &Matter| {
            let nature = matter.nature();
            std::array::from_fn(|tone| {
                let share = tone as f32 / (TONES - 1) as f32;
                pixel(
                    mix(nature.colors.0, nature.colors.1, share),
                    nature.opacity,
                    nature.glow,
                )
            })
        };
        Colors {
            pixels: MATTERS.iter().map(tones).collect(),
        }
    }

    #[inline]
    pub fn of(&self, grain: Grain) -> Pixel {
        match grain.matter {
            Matter::Fire => flame(grain),
            Matter::Smoke | Matter::Steam => thinning(grain),
            matter => self.pixels[matter as usize][usize::from(grain.tone) * TONES / 256],
        }
    }
}

/// A flame is bright while it burns and red when it goes out.
fn flame(grain: Grain) -> Pixel {
    let Nature { colors, .. } = Matter::Fire.nature();
    let heat =
        (f32::from(grain.life) / 60.0).min(1.0) * (0.6 + 0.4 * f32::from(grain.tone) / 255.0);
    pixel(mix(colors.0, colors.1, heat), 1.0, 0.35 + 0.65 * heat)
}

/// Smoke and steam are thinner the older they are.
fn thinning(grain: Grain) -> Pixel {
    let Nature {
        colors, opacity, ..
    } = grain.matter.nature();
    let left = (f32::from(grain.life) / 160.0).min(1.0);
    let share = f32::from(grain.tone) / 255.0;
    pixel(mix(colors.0, colors.1, share), opacity * left, 0.0)
}

pub fn pixel(color: Rgb, opacity: f32, glow: f32) -> Pixel {
    if glow > 0.0 {
        return [color[0], color[1], color[2], 128 + (127.0 * glow) as u8];
    }
    let [r, g, b] = color.map(|channel| (f32::from(channel) * opacity) as u8);
    [r, g, b, (127.0 * opacity) as u8]
}

pub fn mix(a: Rgb, b: Rgb, share: f32) -> Rgb {
    std::array::from_fn(|i| (f32::from(a[i]) + (f32::from(b[i]) - f32::from(a[i])) * share) as u8)
}
