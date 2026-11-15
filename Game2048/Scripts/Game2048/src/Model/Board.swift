/// The board: four by four places, each empty or with a tile on it.
struct Board: Codable {
    static let side = 4

    private var places = [Tile?](repeating: nil, count: side * side)
    private var lastID = 0

    subscript(position: Position) -> Tile? {
        get { places[position.row * Board.side + position.column] }
        set { places[position.row * Board.side + position.column] = newValue }
    }

    /// The places with nothing on them.
    var freePlaces: [Position] {
        Position.all.filter { self[$0] == nil }
    }

    /// Whether any push would do something: there is a free place, or two equal tiles side by side.
    var canMove: Bool {
        !freePlaces.isEmpty || Direction.allCases.contains { direction in
            direction.lines.contains { line in
                zip(line, line.dropFirst()).contains { self[$0]?.value == self[$1]?.value }
            }
        }
    }

    /// A tile nobody has seen yet.
    mutating func makeTile(_ value: Int) -> Tile {
        lastID += 1
        return Tile(id: lastID, value: value)
    }

    /// A new tile on a free place: a 2, or a 4 once in ten times.
    mutating func addTile() -> Turn.Arrival? {
        guard let place = freePlaces.randomElement() else { return nil }
        let tile = makeTile(Int.random(in: 0..<10) == 0 ? 4 : 2)
        self[place] = tile
        return Turn.Arrival(tile: tile, place: place)
    }
}
