/// The last turns, and what the game was before each of them.
struct History: Codable {
    struct Step: Codable {
        let board: Board
        let score: Int
        let best: Int
        let turn: Turn
    }

    /// How many turns can be taken back.
    private static let limit = 20

    private var steps: [Step] = []

    var isEmpty: Bool { steps.isEmpty }

    mutating func add(_ step: Step) {
        steps.append(step)
        if steps.count > History.limit {
            steps.removeFirst()
        }
    }

    mutating func takeLast() -> Step? {
        steps.popLast()
    }
}
