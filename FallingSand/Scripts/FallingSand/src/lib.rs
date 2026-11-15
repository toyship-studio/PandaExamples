//! Falling Sand: a game in a world where every pixel is a grain. What lies where is in the README
//! of the project; how scripts are written in Rust — PandaSDK, docs/reference/languages/rust.md.

mod field;
mod game;
mod grains;
mod input;
mod level;
mod picture;
mod screen;
mod sound;
mod ui;
mod work;

bamboo::scripts![game::Game];
