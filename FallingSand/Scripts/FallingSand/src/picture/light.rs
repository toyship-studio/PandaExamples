use crate::field::{Field, HEIGHT, WIDTH};
use crate::grains::{Form, Grain};

/// The light is made for squares of so many grains: it changes slowly from place to place.
const SQUARE: usize = 4;
pub const COLUMNS: usize = WIDTH / SQUARE;
pub const ROWS: usize = HEIGHT / SQUARE;

/// How much of the light is left after a square of air and after a square of ground: of daylight,
/// which comes straight from above, and of the light that has spread.
const DAY: (f32, f32) = (1.0, 0.72);
const SPREAD: (f32, f32) = (0.93, 0.68);

/// How quickly the light changes, a frame.
const QUICKNESS: f32 = 0.25;

/// Daylight that falls into the caves, and what lava and fire give.
pub struct Light {
    /// Four bytes a square, the rows from the top; 128 is the light of a clear day.
    pub pixels: Vec<u8>,
    squares: Vec<Square>,
    shown: Vec<[f32; 3]>,
}

#[derive(Clone, Copy, Default)]
struct Square {
    light: [f32; 3],
    /// How much of the light goes through it, of daylight and of the rest.
    day: f32,
    spread: f32,
}

impl Light {
    pub fn new() -> Light {
        Light {
            pixels: vec![0; COLUMNS * ROWS * 4],
            squares: vec![Square::default(); COLUMNS * ROWS],
            shown: vec![[0.0; 3]; COLUMNS * ROWS],
        }
    }

    pub fn shine(&mut self, field: &Field) {
        self.look(field);
        self.let_the_day_in();
        self.spread();
        self.spread();
        self.show();
    }

    /// What every square gives and what it holds back.
    fn look(&mut self, field: &Field) {
        self.squares.fill(Square::default());
        for y in 0..HEIGHT {
            let row = &mut self.squares[y / SQUARE * COLUMNS..][..COLUMNS];
            for (grains, square) in field.row(y).chunks_exact(SQUARE).zip(row) {
                grains.iter().for_each(|&grain| square.add(grain));
            }
        }
        self.squares.iter_mut().for_each(Square::settle);
    }

    fn let_the_day_in(&mut self) {
        for column in 0..COLUMNS {
            let mut day = 1.0;
            for row in 0..ROWS {
                let square = &mut self.squares[row * COLUMNS + column];
                day *= square.day;
                square.light = square.light.map(|channel| channel + day);
            }
        }
    }

    /// Every square takes the light of the ones beside it, less what it holds back: there and back
    /// over the whole field.
    fn spread(&mut self) {
        let last = self.squares.len() - 1;
        for i in 0..self.squares.len() {
            if i % COLUMNS > 0 {
                self.take(i, i - 1);
            }
            if i >= COLUMNS {
                self.take(i, i - COLUMNS);
            }
        }
        for i in (0..self.squares.len()).rev() {
            if i % COLUMNS < COLUMNS - 1 {
                self.take(i, i + 1);
            }
            if i + COLUMNS <= last {
                self.take(i, i + COLUMNS);
            }
        }
    }

    fn take(&mut self, to: usize, from: usize) {
        let source = self.squares[from].light;
        let square = &mut self.squares[to];
        for (channel, light) in square.light.iter_mut().zip(source) {
            *channel = channel.max(light * square.spread);
        }
    }

    fn show(&mut self) {
        let pixels = self.pixels.chunks_exact_mut(4);
        for ((shown, square), pixel) in self.shown.iter_mut().zip(&self.squares).zip(pixels) {
            for i in 0..3 {
                shown[i] += (square.light[i] - shown[i]) * QUICKNESS;
                pixel[i] = (shown[i] * 128.0) as u8; // what is above 2 is 2
            }
            pixel[3] = 255;
        }
    }
}

impl Square {
    fn add(&mut self, grain: Grain) {
        let nature = grain.matter.nature();
        let hides = matches!(nature.form, Form::Solid | Form::Powder);
        self.day += if hides { nature.opacity } else { 0.0 };
        if nature.glow > 0.0 {
            for (light, channel) in self.light.iter_mut().zip(nature.colors.1) {
                *light += nature.glow * f32::from(channel) / 255.0;
            }
        }
    }

    /// The sums of its grains become the shares of the square.
    fn settle(&mut self) {
        let grains = (SQUARE * SQUARE) as f32;
        let ground = self.day / grains;
        self.day = DAY.0 + (DAY.1 - DAY.0) * ground;
        self.spread = SPREAD.0 + (SPREAD.1 - SPREAD.0) * ground;
        self.light = self.light.map(|channel| (2.2 * channel / grains).min(1.5));
    }
}
