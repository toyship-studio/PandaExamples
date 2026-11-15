import PandaUI

/// How things move: the times and the springs of the game in one place.
@MainActor
enum Moves {
    /// A tile on its way over the board.
    static let slide = Animation.easeInOut(duration: 0.11)
    /// A tile that two others made.
    static let pop = Animation.spring(response: 0.28, bounce: 0.55)
    /// A new tile that grows in its place, a moment after the push.
    static let arrive = Animation.spring(response: 0.3, bounce: 0.25).delay(0.08)
    /// What leaves the board when a turn is taken back.
    static let leave = Animation.easeIn(duration: 0.1)
    /// The answer of a button to a finger.
    static let press = Animation.easeOut(duration: 0.1)
    /// The points that rise from the score.
    static let rise = Animation.easeOut(duration: 0.8)
}
