import PandaUI

/// What the game says over the board when it stops: 2048 is reached, or no move is left.
final class ResultView: View {
    init(title: String, text: String, buttons: [ActionButton]) {
        super.init()
        backgroundColor = Palette.veil
        layout.setInsets(EdgeInsets())
        layout.positionType = .absolute
        layout.alignItems = .center
        layout.justifyContent = .center
        transition = .fade

        let heading = Label(text: title)
        heading.font = .boldSystemFont(ofSize: 44)
        heading.textColor = Palette.ink
        let line = Label(text: text)
        line.font = .systemFont(ofSize: 17, weight: .medium)
        line.textColor = Palette.ink

        let row = StackView(axis: .horizontal, spacing: 10, arrangedSubviews: buttons)
        row.layout.margin.top = 10
        let column = StackView(axis: .vertical, spacing: 8, arrangedSubviews: [heading, line, row])
        column.alignment = .center
        addSubview(column)
    }

    override func layoutSubviews() {
        super.layoutSubviews()
        layer.cornerRadius = bounds.width * BoardView.cornerShare
    }
}
