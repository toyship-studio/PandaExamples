/// What one push did to the board: enough to show it on its way, and to show it taken back.
struct Turn: Codable {
    /// A tile that slid from one place to another.
    struct Move: Codable {
        let tile: Tile
        let from: Position
        let to: Position
    }

    /// Two tiles that met, and the one they made there.
    struct Merge: Codable {
        let parts: [Tile]
        let result: Tile
        let place: Position
    }

    /// The tile that came to a free place after the push.
    struct Arrival: Codable {
        let tile: Tile
        let place: Position
    }

    var moves: [Move] = []
    var merges: [Merge] = []
    var arrival: Arrival?

    /// What the turn is worth: the tiles it made.
    var points: Int {
        merges.reduce(0) { sum, merge in sum + merge.result.value }
    }
}
