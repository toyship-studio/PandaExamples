/// Small pictures of the same size side by side: the movements of the fish.
pub struct Sprite {
    pub width: usize,
    pub height: usize,
    row: usize,
    pixels: Vec<u8>,
}

impl Sprite {
    /// `pixels` are the rows of the whole picture from the top, four bytes a pixel.
    pub fn new(pixels: Vec<u8>, row: usize, frames: usize) -> Sprite {
        Sprite {
            width: row / frames,
            height: pixels.len() / 4 / row,
            row,
            pixels,
        }
    }

    /// Nothing where the picture is transparent.
    pub fn color(&self, frame: usize, x: usize, y: usize) -> Option<[u8; 3]> {
        let at = (y * self.row + frame * self.width + x) * 4;
        let pixel = self.pixels.get(at..at + 4)?;
        (pixel[3] > 127).then(|| [pixel[0], pixel[1], pixel[2]])
    }
}
