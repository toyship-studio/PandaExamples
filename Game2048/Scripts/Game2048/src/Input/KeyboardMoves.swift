import Bamboo

/// The arrows and WASD as moves: one when a key goes down, and more while it is held.
@MainActor
struct KeyboardMoves {
    /// Seconds a key is held before its move is made again, and between the moves after that.
    private static let firstWait: Float = 0.3
    private static let nextWait: Float = 0.14

    private var held: Direction?
    private var wait: Float = 0

    /// Called every frame: the move to make now, if any.
    mutating func next(_ deltaTime: Float) -> Direction? {
        if let pressed = Direction.allCases.first(where: { $0.keys.contains(where: Input.isKeyJustPressed) }) {
            held = pressed
            wait = KeyboardMoves.firstWait
            return pressed
        }
        guard let direction = held, direction.keys.contains(where: Input.isKeyPressed) else {
            held = nil
            return nil
        }
        wait -= deltaTime
        guard wait <= 0 else { return nil }
        wait = KeyboardMoves.nextWait
        return direction
    }
}

extension Direction {
    fileprivate var keys: [Bamboo.Key] {
        switch self {
        case .up: return [.up, .w]
        case .down: return [.down, .s]
        case .left: return [.left, .a]
        case .right: return [.right, .d]
        }
    }
}
