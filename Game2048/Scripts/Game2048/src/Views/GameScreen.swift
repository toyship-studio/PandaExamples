import PandaUI

/// The screen of the game: the header and the board, beside each other on a wide window and one over
/// the other on a tall one. A swipe is taken anywhere on it.
final class GameScreen: View {
    let header: HeaderView
    let board = BoardView()

    /// A swipe was made.
    var onSwipe: ((Direction) -> Void)?

    private let safeArea = SafeAreaView()
    private let content = StackView()
    private var swipe = Swipe()
    private var result: ResultView?

    init(header: HeaderView) {
        self.header = header
        super.init()
        layer.backgroundGradient = Palette.sky

        safeArea.layout.positionType = .absolute
        safeArea.layout.setInsets(EdgeInsets())
        content.layout.flexGrow = 1
        content.layout.flexShrink = 1 // as large as the window lets it be, whatever is in it
        content.alignment = .center
        content.distribution = .center
        content.addArrangedSubview(header)
        content.addArrangedSubview(board)
        safeArea.addSubview(content)
        addSubview(safeArea)
    }

    // MARK: - The result

    func show(_ newResult: ResultView?) {
        View.animate(withDuration: 0.25) {
            result?.removeFromSuperview()
            if let newResult {
                board.addSubview(newResult)
            }
        }
        result = newResult
    }

    func throwConfetti() {
        addSubview(ConfettiView())
    }

    // MARK: - The layout

    override func layoutSubviews() {
        super.layoutSubviews()
        let isWide = bounds.width > bounds.height
        let margin: Float = isWide ? 40 : 24
        content.axis = isWide ? .horizontal : .vertical
        content.spacing = isWide ? 72 : 26
        content.layout.setPadding(margin)
        header.arrange(beside: isWide)

        // The board is a square, as large as the window lets it be.
        let width = content.bounds.width - margin * 2
        let height = content.bounds.height - margin * 2
        let side = max(0, isWide ? min(height, width * 0.56) : min(width, height * 0.72))
        board.layout.setSize(Size(side, side))
        header.layout.width = isWide ? .auto : .points(side)
    }

    // MARK: - The swipes

    override func pointerDown(_ event: inout PointerEvent) -> Bool {
        swipe.begin(at: event.position)
        return true
    }

    override func pointerMove(_ event: inout PointerEvent) -> Bool {
        if let direction = swipe.moved(to: event.position) {
            onSwipe?(direction)
        }
        return true
    }

    override func pointerUp(_ event: inout PointerEvent) -> Bool {
        swipe.end()
        return true
    }

    override func interactionCancelled() {
        super.interactionCancelled()
        swipe.end()
    }
}
