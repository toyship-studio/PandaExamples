use bamboo::{Input, Key};

use crate::game::{Wish, Wishes};
use crate::level::LEVELS;

/// A key for every level.
const DIGITS: [Key; LEVELS.len()] = [Key::Key1, Key::Key2, Key::Key3, Key::Key4, Key::Key5];

/// The keys and the wheel ask for the same things the buttons do.
pub fn read_keys(wishes: &Wishes) {
    for (level, key) in DIGITS.into_iter().enumerate() {
        if Input::is_key_just_pressed(key) {
            wishes.ask(Wish::Open(level));
        }
    }
    if Input::is_key_just_pressed(Key::R) {
        wishes.ask(Wish::StartOver);
    }
    if Input::is_key_just_pressed(Key::Enter) {
        wishes.ask(Wish::GoOn);
    }
    let wheel = Input::get_mouse_scroll_y() as f32;
    if wheel != 0.0 {
        wishes.ask(Wish::Widen(wheel));
    }
}
