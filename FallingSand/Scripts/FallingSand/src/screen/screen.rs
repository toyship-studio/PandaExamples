use bamboo::*;

use super::Fit;
use super::fit::MIDDLE;
use crate::field::{HEIGHT, WIDTH};
use crate::picture::{COLUMNS, ROWS};
use crate::work::Bench;

/// What is drawn: two textures that get new pixels in every frame, and the material that puts them
/// over the backdrop of the level (`Assets/Field`).
pub struct Screen {
    material: MaterialHandle,
    grains: TextureHandle,
    light: TextureHandle,
}

impl Screen {
    pub fn new(material: MaterialHandle) -> Screen {
        let screen = Screen {
            material,
            grains: AssetManagerAPI::create_texture_rgba8(WIDTH as u32, HEIGHT as u32),
            light: AssetManagerAPI::create_texture_rgba8(COLUMNS as u32, ROWS as u32),
        };
        MaterialAPI::set_texture(material, "grains", screen.grains);
        MaterialAPI::set_texture(material, "daylight", screen.light);
        screen
    }

    pub fn set_backdrop(&self, backdrop: TextureHandle) {
        MaterialAPI::set_texture(self.material, "backdrop", backdrop);
    }

    pub fn show(&self, bench: &Bench) {
        TextureAPI::update_rgba8(self.grains, &bench.picture.pixels);
        TextureAPI::update_rgba8(self.light, &bench.light.pixels);
    }

    pub fn fit(&self, fit: &Fit) {
        let window = Vec4::new(MIDDLE.0, MIDDLE.1, fit.half, 0.0);
        MaterialAPI::set_color(self.material, "window", window);
    }

    /// A ring around what the brush takes. None: there is no mouse over the field.
    pub fn show_brush(&self, place: Option<(f32, f32)>, radius: f32) {
        let ring = place.map_or(Vec4::default(), |(x, y)| Vec4::new(x, y, radius, 0.0));
        MaterialAPI::set_color(self.material, "brush", ring);
    }
}

impl Drop for Screen {
    fn drop(&mut self) {
        AssetManagerAPI::delete_texture(self.grains);
        AssetManagerAPI::delete_texture(self.light);
    }
}
