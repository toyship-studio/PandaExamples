import PandaUI

/// A tile: a colored plate with its number.
final class TileView: View {
    let tile: Tile
    /// Where on the board the tile is: the board gives the view its frame by it.
    var place: Position

    private let number: Label

    init(_ tile: Tile, at place: Position) {
        self.tile = tile
        self.place = place
        number = Label(text: "\(tile.value)")
        super.init()

        layer.backgroundGradient = Palette.plate(of: tile.value)
        layer.setShadow(Shadows.tile)
        layout.alignItems = .center
        layout.justifyContent = .center

        number.textColor = Palette.number(on: tile.value)
        addSubview(number)
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        layer.cornerRadius = bounds.width * BoardView.placeCornerShare
        number.font = .boldSystemFont(ofSize: bounds.width * numberShare)
    }

    /// The more digits, the smaller they are.
    private var numberShare: Float {
        switch tile.value {
        case ..<100: return 0.46
        case ..<1000: return 0.38
        case ..<10000: return 0.3
        default: return 0.24
        }
    }
}
