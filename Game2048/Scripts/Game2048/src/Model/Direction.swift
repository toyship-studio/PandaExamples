/// The four ways the tiles are pushed.
enum Direction: CaseIterable {
    case up, down, left, right

    /// The lines of the board the tiles slide along: each starts at the wall they are pushed to.
    var lines: [[Position]] {
        let side = 0..<Board.side
        return side.map { line in
            side.map { place in
                let last = Board.side - 1
                switch self {
                case .up: return Position(column: line, row: place)
                case .down: return Position(column: line, row: last - place)
                case .left: return Position(column: place, row: line)
                case .right: return Position(column: last - place, row: line)
                }
            }
        }
    }
}
