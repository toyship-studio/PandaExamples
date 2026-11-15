use std::cell::RefCell;
use std::rc::Rc;

use crate::field::Paint;

/// What the player asks for with a button or a key.
#[derive(Clone, Copy)]
pub enum Wish {
    Open(usize),
    StartOver,
    /// When the level is over: to the next one, or once more.
    GoOn,
    Take(Paint),
    /// The brush of the sandbox: how wide it is to be, or how much wider.
    Resize(f32),
    Widen(f32),
}

/// The buttons put wishes in, the game takes them out once a frame: a button need not know who
/// does what it asks for.
#[derive(Clone, Default)]
pub struct Wishes(Rc<RefCell<Vec<Wish>>>);

impl Wishes {
    pub fn ask(&self, wish: Wish) {
        self.0.borrow_mut().push(wish);
    }

    pub fn take(&self) -> Vec<Wish> {
        self.0.take()
    }
}
