use std::fs;
use std::path::PathBuf;

use bamboo::ApplicationAPI;

use crate::level::LEVELS;

/// The levels that were solved. They are kept in a text file: a name in a line.
pub struct Progress {
    solved: [bool; LEVELS.len()],
    file: PathBuf,
}

impl Progress {
    pub fn load() -> Progress {
        let file = PathBuf::from(ApplicationAPI::get_persistent_data_path()).join("solved.txt");
        let kept = fs::read_to_string(&file).unwrap_or_default(); // none in the first game
        Progress {
            solved: LEVELS
                .each_ref()
                .map(|level| kept.lines().any(|line| line == level.name)),
            file,
        }
    }

    pub fn is_solved(&self, level: usize) -> bool {
        self.solved[level]
    }

    /// Where to go on: the first level that is not solved.
    pub fn next(&self) -> usize {
        self.solved.iter().position(|solved| !solved).unwrap_or(0)
    }

    pub fn solve(&mut self, level: usize) {
        self.solved[level] = true;
        let names = LEVELS.iter().zip(self.solved).filter(|(_, solved)| *solved);
        let text: String = names
            .map(|(level, _)| format!("{}\n", level.name))
            .collect();
        if let Err(error) = fs::write(&self.file, text) {
            bamboo::Logger::warning(format!("The solved levels are not kept: {error}"));
        }
    }
}
