import PandaUI

/// A turn on its way. The model is already where the turn ends: the views only catch up with it, so
/// the next turn may start before this one is over.
extension BoardView {
    /// The tiles slide, two that met give way to the one they made, and the new one grows in its place.
    func play(_ turn: Turn) {
        let results = turn.merges.map { merge in addTile(merge.result, at: merge.place) }
        results.forEach { $0.isHidden = true } // until its parts are there
        let parts = turn.merges.flatMap(\.parts)
        let partViews = parts.compactMap(tileView)

        View.animate(Moves.slide) {
            for move in turn.moves {
                moveTile(move.tile, to: move.to)
            }
        } completion: {
            partViews.forEach { $0.removeFromSuperview() }
            results.forEach { $0.pop() }
        }

        parts.forEach(forgetTile)
        if let arrival = turn.arrival {
            addTile(arrival.tile, at: arrival.place).grow()
        }
    }

    /// The same turn from its end to its start.
    func playBack(_ turn: Turn) {
        if let arrival = turn.arrival {
            tileView(arrival.tile)?.shrinkAway()
            forgetTile(arrival.tile)
        }
        for merge in turn.merges {
            tileView(merge.result)?.removeFromSuperview()
            forgetTile(merge.result)
            merge.parts.forEach { addTile($0, at: merge.place) }
        }
        View.animate(Moves.slide) {
            for move in turn.moves {
                moveTile(move.tile, to: move.from)
            }
        }
    }

    /// The push moved nothing: the board leans that way and comes back.
    func lean(_ direction: Direction) {
        let distance: Float = 7
        View.performWithoutAnimation {
            switch direction {
            case .up: offset = Point(0, -distance)
            case .down: offset = Point(0, distance)
            case .left: offset = Point(-distance, 0)
            case .right: offset = Point(distance, 0)
            }
        }
        View.animate(Moves.pop) { offset = Point() }
    }
}

extension TileView {
    fileprivate func pop() {
        isHidden = false
        View.performWithoutAnimation { setScale(0.8) }
        View.animate(Moves.pop) { setScale(1) }
    }

    fileprivate func grow() {
        View.performWithoutAnimation { setScale(0) }
        View.animate(Moves.arrive) { setScale(1) }
    }

    fileprivate func shrinkAway() {
        View.animate(Moves.leave) {
            setScale(0)
        } completion: { [self] in
            removeFromSuperview()
        }
    }
}
