import PandaUI

/// Paper that falls over the screen when 2048 is reached: a view that draws itself, many small
/// things in one.
final class ConfettiView: View {
    private struct Piece {
        var center: Point
        var fall: Float
        var sway: Float
        var turn: Float
        var color: Color
    }

    private static let colors = [Color(0.93, 0.42, 0.3), Color(1, 0.8, 0.3), Color(0.35, 0.65, 0.93), Color(0.65, 0.48, 0.9)]

    private var pieces: [Piece] = []
    private var time: Float = 0

    override init() {
        super.init()
        layout.positionType = .absolute
        layout.setInsets(EdgeInsets())
        isUserInteractionEnabled = false
    }

    /// The pieces are thrown when the view knows how large it is.
    override func layoutSubviews() {
        super.layoutSubviews()
        guard pieces.isEmpty else { return }
        pieces = (0..<140).map { _ in
            Piece(
                center: Point(Float.random(in: 0...bounds.width), Float.random(in: -bounds.height...0)),
                fall: Float.random(in: 160...340),
                sway: Float.random(in: 0...6),
                turn: Float.random(in: 90...360),
                color: ConfettiView.colors.randomElement()!
            )
        }
    }

    override func update(_ deltaTime: Double) {
        super.update(deltaTime)
        time += Float(deltaTime)
        for index in pieces.indices {
            pieces[index].center.y += pieces[index].fall * Float(deltaTime)
        }
        setNeedsDisplay()
        if !pieces.isEmpty, pieces.allSatisfy({ $0.center.y > bounds.height + 20 }) {
            removeFromSuperview()
        }
    }

    override func draw(_ bounds: Rect) {
        guard let renderer = context?.renderer else { return }
        for piece in pieces {
            var rect = UIRendererRectData()
            rect.center = Point(piece.center.x + 14 * Self.wave(time * 2 + piece.sway), piece.center.y)
            rect.size = Size(8, 14)
            rect.rotation = piece.turn * time
            rect.color = piece.color
            renderer.drawRect(rect)
        }
    }

    /// A wave from -1 to 1 with a period of 2: near enough to a sine for a piece of paper.
    private static func wave(_ x: Float) -> Float {
        let part = x.truncatingRemainder(dividingBy: 2) - 1
        return 4 * part * (1 - abs(part))
    }
}
