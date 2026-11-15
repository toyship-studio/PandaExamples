use bamboo::*;

use crate::picture::Sprite;

/// What the game is made with: the fields of the script.
pub struct Assets {
    pub glass: MaterialHandle,
    pub levels: Vec<TextureHandle>,
    pub backdrops: Vec<TextureHandle>,
    pub fish: TextureHandle,
    pub font: FontHandle,
}

impl Assets {
    /// The pixels of a level. A list in the inspector that is too short gives none.
    pub fn level(&self, level: usize) -> Vec<u8> {
        let texture = self.levels.get(level).copied().unwrap_or_default();
        TextureAPI::read_pixels_rgba8(texture).pixels
    }

    pub fn backdrop(&self, level: usize) -> TextureHandle {
        self.backdrops.get(level).copied().unwrap_or_default()
    }

    pub fn fish(&self) -> Sprite {
        let picture = TextureAPI::read_pixels_rgba8(self.fish);
        Sprite::new(picture.pixels, picture.width as usize, 4)
    }
}
