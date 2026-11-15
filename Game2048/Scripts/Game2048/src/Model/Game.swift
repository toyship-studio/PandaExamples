/// A game from its first two tiles to its end. It knows nothing of the screen: what a push did is
/// told by the `Turn` it returns.
struct Game: Codable {
    enum State {
        case goesOn
        /// 2048 is on the board, and the player has not said yet whether to go on.
        case reachedGoal
        case noMovesLeft
    }

    static let goal = 2048

    private(set) var board = Board()
    private(set) var score = 0
    private(set) var best: Int
    private var goesPastGoal = false
    private var history = History()

    init(best: Int = 0) {
        self.best = best
        _ = board.addTile()
        _ = board.addTile()
    }

    var state: State {
        if !board.canMove { return .noMovesLeft }
        if !goesPastGoal, Position.all.contains(where: { board[$0]?.value == Game.goal }) { return .reachedGoal }
        return .goesOn
    }

    var canUndo: Bool { !history.isEmpty }

    /// One turn. `nil`: the push moved nothing, or the game waits for an answer.
    mutating func push(_ direction: Direction) -> Turn? {
        guard state == .goesOn else { return nil }
        var pushed = board
        guard var turn = pushed.push(direction) else { return nil }
        turn.arrival = pushed.addTile()

        history.add(History.Step(board: board, score: score, best: best, turn: turn))
        board = pushed
        score += turn.points
        best = max(best, score)
        return turn
    }

    /// Takes the last turn back and returns it, for the screen to show it the other way round.
    mutating func undo() -> Turn? {
        guard let step = history.takeLast() else { return nil }
        board = step.board
        score = step.score
        best = step.best
        return step.turn
    }

    /// The player goes on after 2048.
    mutating func goOn() {
        goesPastGoal = true
    }
}
