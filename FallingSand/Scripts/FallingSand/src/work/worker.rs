use std::cell::Cell;
use std::rc::Rc;

use bamboo::*;

use super::{Bench, Order};

/// One job at a time: the bench is here, or it is at work.
#[derive(Default)]
pub struct Worker {
    /// Where a finished job puts it, between two frames.
    shelf: Rc<Cell<Option<Bench>>>,
}

impl Worker {
    /// The bench, when the last job is over.
    pub fn take(&self) -> Option<Bench> {
        self.shelf.take()
    }

    pub fn put(&self, bench: Bench) {
        self.shelf.set(Some(bench));
    }

    /// The bench goes to another thread, does what the order says and comes back.
    pub fn start(&self, bench: Bench, order: Order) {
        let taken = Cell::new(Some(bench)); // a job is run once: it takes the bench out
        let shelf = self.shelf.clone();
        Async::compute(
            &AsyncJobDesc::new(),
            move |_| {
                let mut bench = taken.take();
                if let Some(bench) = &mut bench {
                    bench.work(&order);
                }
                bench
            },
            move |bench| shelf.set(bench),
        );
    }
}
