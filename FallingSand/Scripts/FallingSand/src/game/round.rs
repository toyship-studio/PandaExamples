use std::sync::Arc;

use super::assets::Assets;
use super::judge::{Judge, Stage};
use super::{Progress, Tool, Wish, Wishes};
use crate::field::STEPS_PER_SECOND;
use crate::input::{Hand, read_keys};
use crate::level::{self, LEVELS, SANDBOX};
use crate::picture::Sprite;
use crate::screen::{Fit, Screen};
use crate::sound::Sounds;
use crate::ui::Ui;
use crate::work::{Bench, Order, Worker};

/// The world does not hurry after a frame that took too long: it goes so many steps at most.
const MOST_STEPS: f32 = 6.0;

/// A level that is being played, and the way to the next one.
pub struct Round {
    assets: Assets,
    sprite: Arc<Sprite>,
    level: usize,
    judge: Judge,
    tool: Tool,
    progress: Progress,
    worker: Worker,
    screen: Screen,
    hand: Hand,
    sounds: Sounds,
    ui: Ui,
    wishes: Wishes,
    /// The time since the last work was given out, and the steps the world owes for it.
    seconds: f32,
    steps: f32,
}

impl Round {
    pub fn new(assets: Assets) -> Round {
        let wishes = Wishes::default();
        let hand = Hand::new();
        let progress = Progress::load();
        let mut round = Round {
            sprite: Arc::new(assets.fish()),
            level: 0,
            judge: Judge::new(0),
            tool: Tool::new(LEVELS[0].paint),
            worker: Worker::default(),
            screen: Screen::new(assets.glass),
            sounds: Sounds::find(),
            ui: Ui::new(assets.font, &hand.pad, &wishes),
            hand,
            progress,
            wishes,
            assets,
            seconds: 0.0,
            steps: 0.0,
        };
        round.open(round.progress.next());
        round
    }

    fn open(&mut self, level: usize) {
        let start = level::read(&self.assets.level(level), level as u32 + 1);
        let bench = Bench::new(start, self.sprite.clone());
        self.level = level;
        self.judge = Judge::new(bench.bowl.needs());
        self.tool = Tool::new(LEVELS[level].paint);
        self.screen.set_backdrop(self.assets.backdrop(level));
        self.ui.open(level, &bench.bowl, &self.progress);
        self.ui.take(&self.tool);
        // A job that is not over yet brings the old world to the old shelf, and both are gone.
        self.worker = Worker::default();
        self.worker.put(bench);
    }

    pub fn update(&mut self, seconds: f32) {
        self.seconds += seconds;
        self.steps = (self.steps + seconds * STEPS_PER_SECOND).min(MOST_STEPS);
        read_keys(&self.wishes);
        for wish in self.wishes.take() {
            self.grant(wish);
        }

        let fit = Fit::now();
        self.screen.fit(&fit);
        self.hand.draw(&fit, &self.tool);
        self.screen
            .show_brush(self.hand.over(&fit), self.tool.radius);
        self.ui.fit(&fit);

        // The bench is not back yet: the picture stays as it is for one more frame.
        if let Some(bench) = self.worker.take() {
            self.show(&bench);
            let order = self.order();
            self.worker.start(bench, order);
        }
    }

    /// What has been done is seen and heard.
    fn show(&mut self, bench: &Bench) {
        let report = &bench.report;
        self.screen.show(bench);
        self.sounds.hear(report, self.seconds);
        self.ui.show_water(self.judge.filled(report));
        if let Some(stage) = self.judge.look(report, self.seconds) {
            if stage == Stage::Won {
                self.progress.solve(self.level);
            }
            self.sounds.end(stage);
            self.ui.end(stage, self.next(), &self.progress);
        }
    }

    /// What is to be done until the next frame.
    fn order(&mut self) -> Order {
        let steps = self.steps.floor();
        self.steps -= steps;
        Order {
            steps: steps as u32,
            seconds: std::mem::take(&mut self.seconds),
            strokes: self.hand.take_strokes(),
        }
    }

    fn grant(&mut self, wish: Wish) {
        match wish {
            Wish::Open(level) => self.open(level),
            Wish::StartOver => self.open(self.level),
            Wish::GoOn => match self.judge.stage {
                Stage::Playing => return,
                Stage::Won => self.open(self.next()),
                Stage::Lost(_) => self.open(self.level),
            },
            Wish::Take(paint) => self.tool.paint = paint,
            Wish::Resize(radius) => return self.resize(radius),
            Wish::Widen(more) => return self.resize(self.tool.radius + more),
        }
        self.ui.take(&self.tool);
        self.sounds.click();
    }

    /// The spade of the levels is always the same.
    fn resize(&mut self, radius: f32) {
        if self.level == SANDBOX {
            self.tool.resize(radius);
            self.ui.take(&self.tool);
        }
    }

    /// The level after this one.
    fn next(&self) -> usize {
        (self.level + 1).min(SANDBOX)
    }
}
