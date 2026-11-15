/// The rule of the game.
extension Board {
    /// Pushes every tile to a wall, as far as it goes. A tile that runs into an equal one makes one
    /// of twice the value with it, and that one takes no other in the same push.
    ///
    /// Returns what went where, or `nil` when nothing could move: such a push is no turn.
    mutating func push(_ direction: Direction) -> Turn? {
        var turn = Turn()
        for line in direction.lines {
            push(line, into: &turn)
        }
        return turn.moves.isEmpty ? nil : turn
    }

    /// One line, from the wall on: `line[filled]` is the place the next tile comes to.
    private mutating func push(_ line: [Position], into turn: inout Turn) {
        var filled = 0
        var waiting: Tile? // the tile that came to rest last, while it can still take another

        for from in line {
            guard let tile = self[from] else { continue }
            self[from] = nil

            if let other = waiting, other.value == tile.value {
                let place = line[filled - 1]
                let result = makeTile(tile.value * 2)
                self[place] = result
                turn.moves.append(Turn.Move(tile: tile, from: from, to: place))
                turn.merges.append(Turn.Merge(parts: [other, tile], result: result, place: place))
                waiting = nil
            } else {
                let place = line[filled]
                self[place] = tile
                if place != from {
                    turn.moves.append(Turn.Move(tile: tile, from: from, to: place))
                }
                waiting = tile
                filled += 1
            }
        }
    }
}
