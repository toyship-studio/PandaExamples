use std::cell::{Cell, RefCell};
use std::rc::Rc;

use pandaui::{PointerEvent, View, ViewMethods};

/// The way of the pointer over the field since it was last asked for, in points of the window.
#[derive(Default)]
pub struct Trail {
    pub held: Cell<bool>,
    pub places: RefCell<Vec<(f32, f32)>>,
}

/// The view under all the buttons: a press that none of them takes is a press on the field.
pub struct Pad(pub Rc<Trail>);

impl Pad {
    fn note(&self, event: &PointerEvent) {
        let place = (event.position.x, event.position.y);
        self.0.places.borrow_mut().push(place);
    }
}

impl ViewMethods for Pad {
    fn pointer_down(&self, _: &View, event: &mut PointerEvent) -> bool {
        self.0.held.set(true);
        self.note(event);
        true
    }

    fn pointer_move(&self, _: &View, event: &mut PointerEvent) -> bool {
        if self.0.held.get() {
            self.note(event);
        }
        self.0.held.get()
    }

    fn pointer_up(&self, _: &View, _: &mut PointerEvent) -> bool {
        self.0.held.replace(false)
    }

    fn interaction_cancelled(&self, _: &View) {
        self.0.held.set(false);
    }

    /// The finger draws: it is not offered to anybody else on its way.
    fn keeps_touch(&self, _: &View) -> bool {
        true
    }
}
