import PandaUI

/// The board as it is seen: the empty places, and a view for every tile over them.
final class BoardView: View {
    /// How round the corners are, in shares of the side: of the board, and of a place on it.
    static let cornerShare: Float = 0.035
    static let placeCornerShare: Float = 0.12

    private let emptyPlaces = Position.all.map { _ in View() }
    private var tileViews: [Tile.ID: TileView] = [:]

    override init() {
        super.init()
        backgroundColor = Palette.board
        layer.setShadow(Shadows.board)
        for place in emptyPlaces {
            place.backgroundColor = Palette.emptyPlace
            addSubview(place)
        }
    }

    /// Shows a board at once: a new game, or one that was saved.
    func show(_ board: Board) {
        tileViews.values.forEach { $0.removeFromSuperview() }
        tileViews.removeAll()
        for place in Position.all {
            if let tile = board[place] {
                addTile(tile, at: place)
            }
        }
    }

    // MARK: - The tiles

    /// The view of a tile, put on the board in its place.
    @discardableResult
    func addTile(_ tile: Tile, at place: Position) -> TileView {
        let view = TileView(tile, at: place)
        view.frame = frame(of: place)
        tileViews[tile.id] = view
        addSubview(view)
        return view
    }

    func tileView(_ tile: Tile) -> TileView? {
        tileViews[tile.id]
    }

    /// The tile is on the board no more: how its view goes is up to the caller.
    func forgetTile(_ tile: Tile) {
        tileViews[tile.id] = nil
    }

    /// Gives the view of a tile its new place. Inside an animation it slides there.
    func moveTile(_ tile: Tile, to place: Position) {
        guard let view = tileViews[tile.id] else { return }
        view.place = place
        view.frame = frame(of: place)
    }

    // MARK: - The places

    override func layoutSubviews() {
        super.layoutSubviews()
        layer.cornerRadius = bounds.width * BoardView.cornerShare
        for (view, place) in zip(emptyPlaces, Position.all) {
            view.frame = frame(of: place)
            view.layer.cornerRadius = view.frame.width * BoardView.placeCornerShare
        }
        for view in tileViews.values {
            view.frame = frame(of: view.place)
        }
    }

    private func frame(of place: Position) -> Rect {
        let gap = bounds.width * 0.028
        let side = (bounds.width - gap * Float(Board.side + 1)) / Float(Board.side)
        return Rect(
            x: gap + Float(place.column) * (side + gap),
            y: gap + Float(place.row) * (side + gap),
            width: side,
            height: side
        )
    }
}
