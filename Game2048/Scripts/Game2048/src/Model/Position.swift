/// A place of the board: the column from the left and the row from the top, both from 0.
struct Position: Hashable, Codable {
    let column: Int
    let row: Int

    /// Every place of the board, row by row.
    static let all: [Position] = (0..<Board.side).flatMap { row in
        (0..<Board.side).map { column in Position(column: column, row: row) }
    }
}
