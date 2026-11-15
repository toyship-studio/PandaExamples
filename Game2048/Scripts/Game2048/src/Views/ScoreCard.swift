import PandaUI

/// A small plate with a number and what it is. When the number grows, the points it grew by rise
/// from the plate and fade.
final class ScoreCard: View {
    private let number = Label(text: "0")
    private(set) var value = 0

    init(title: String) {
        super.init()
        backgroundColor = Palette.board
        layer.cornerRadius = 12
        layout.flexDirection = .column
        layout.alignItems = .center
        layout.padding = EdgeInsets(top: 8, left: 16, bottom: 8, right: 16)
        layout.minWidth = 104

        let caption = Label(text: title)
        caption.font = .boldSystemFont(ofSize: 12)
        caption.textColor = Palette.caption
        caption.letterSpacing = 1
        number.font = .boldSystemFont(ofSize: 24)
        number.textColor = Palette.onAccent
        addSubview(caption)
        addSubview(number)
    }

    func show(_ newValue: Int, animated: Bool) {
        let points = newValue - value
        value = newValue
        number.text = "\(newValue)"
        if animated, points > 0 {
            raise(points)
        }
    }

    private func raise(_ points: Int) {
        let label = Label(text: "+\(points)")
        label.font = .boldSystemFont(ofSize: 20)
        label.textColor = Palette.accent
        label.isUserInteractionEnabled = false
        addSubview(label)
        label.sizeToFit()
        label.center = Point(bounds.width / 2, 8)

        View.animate(Moves.rise) {
            label.offset = Point(0, -44)
            label.alpha = 0
        } completion: {
            label.removeFromSuperview()
        }
    }
}
