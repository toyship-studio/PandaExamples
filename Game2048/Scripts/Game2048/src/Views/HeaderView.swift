import PandaUI

/// The name of the game, the scores and the buttons: a column beside the board on a wide window, a
/// band over it on a tall one.
final class HeaderView: StackView {
    private let title = Label(text: "2048")
    private let goal = Label(text: "Join the tiles and get to 2048.")
    private let score = ScoreCard(title: "SCORE")
    private let best = ScoreCard(title: "BEST")
    private let undo: ActionButton
    private let scores: StackView
    private let top: StackView

    init(onNewGame: @escaping @MainActor () -> Void, onUndo: @escaping @MainActor () -> Void) {
        undo = ActionButton("Undo", role: .quiet, action: onUndo)
        scores = StackView(axis: .horizontal, spacing: 10, arrangedSubviews: [score, best])
        top = StackView(axis: .vertical, spacing: 14, arrangedSubviews: [title, goal, scores])
        super.init(axis: .vertical, spacing: 18)

        title.textColor = Palette.ink
        goal.font = .systemFont(ofSize: 17, weight: .medium)
        goal.textColor = Palette.paleInk
        addArrangedSubview(top)

        let newGame = ActionButton("New game", action: onNewGame)
        addArrangedSubview(StackView(axis: .horizontal, spacing: 10, arrangedSubviews: [newGame, undo]))
    }

    /// Beside the board there is room for a line of words; over it the title and the scores share one row.
    func arrange(beside: Bool) {
        top.axis = beside ? .vertical : .horizontal
        top.alignment = beside ? .start : .center
        top.distribution = beside ? .start : .spaceBetween
        goal.isCollapsed = !beside
        title.font = .boldSystemFont(ofSize: beside ? 88 : 52)
    }

    func show(_ game: Game, animated: Bool) {
        score.show(game.score, animated: animated)
        best.show(game.best, animated: false)
        undo.isEnabled = game.canUndo
    }
}
