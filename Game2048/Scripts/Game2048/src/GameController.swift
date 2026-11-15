import Bamboo
import PandaUI

/// The script of the world. It holds the game, turns keys, swipes and buttons into turns, and tells
/// the screen what came of them.
final class GameController: Script {
    /// Kept as it changes: a phone ends a game without a word.
    private var game = Game() {
        didSet { GameStore.save(game) }
    }
    private var keyboard = KeyboardMoves()
    private lazy var screen = GameScreen(header: HeaderView(
        onNewGame: { [weak self] in self?.startAnew() },
        onUndo: { [weak self] in self?.undo() }
    ))

    override func start() {
        game = GameStore.load() ?? Game()
        screen.onSwipe = { [weak self] direction in self?.push(direction) }
        screen.board.show(game.board)
        screen.header.show(game, animated: false)
        showResult()
        Window.main.rootView = screen
    }

    override func update(_ deltaTime: Float) {
        if let direction = keyboard.next(deltaTime) {
            push(direction)
        }
        if Input.isKeyJustPressed(.r) { startAnew() }
        if Input.isKeyJustPressed(.z) || Input.isKeyJustPressed(.backspace) { undo() }
    }

    override func shutdown() {
        Window.main.rootView = nil
    }

    // MARK: - What the player does

    private func push(_ direction: Direction) {
        guard game.state == .goesOn else { return }
        guard let turn = game.push(direction) else {
            screen.board.lean(direction)
            return
        }
        if !turn.merges.isEmpty { Haptics.play(.light) }
        screen.board.play(turn)
        screen.header.show(game, animated: true)
        showResult()
    }

    private func undo() {
        guard let turn = game.undo() else { return }
        screen.board.playBack(turn)
        screen.header.show(game, animated: false)
        showResult()
    }

    private func startAnew() {
        game = Game(best: game.best)
        screen.board.show(game.board)
        screen.header.show(game, animated: false)
        showResult()
    }

    private func goOn() {
        game.goOn()
        showResult()
    }

    /// The word over the board, when the game stops for one.
    private func showResult() {
        let again = ActionButton("New game") { [weak self] in self?.startAnew() }
        switch game.state {
        case .goesOn:
            screen.show(nil)
        case .noMovesLeft:
            screen.show(ResultView(title: "No moves left", text: "\(game.score) points", buttons: [again]))
        case .reachedGoal:
            let further = ActionButton("Go on", role: .quiet) { [weak self] in self?.goOn() }
            screen.show(ResultView(title: "2048!", text: "You made it", buttons: [further, again]))
            screen.throwConfetti()
        }
    }
}
