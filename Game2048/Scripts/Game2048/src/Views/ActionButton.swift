import PandaUI

/// A button of the game: a warm plate that sinks a little under a finger.
final class ActionButton: Button {
    enum Role {
        case main, quiet
    }

    init(_ title: String, role: Role = .main, action: @escaping @MainActor () -> Void) {
        super.init(title: title)
        setOnClick { _ in action() }

        var look = Button.defaultAppearance(style: .neutral)
        look.font = .boldSystemFont(ofSize: 16)
        look.padding = EdgeInsets(top: 0, left: 20, bottom: 0, right: 20)
        look.minHeight = 46
        look.cornerRadius = CornerRadii(radius: 12)
        look.borderWidth = 0
        switch role {
        case .main:
            look.paint(plate: Palette.accent, pressed: Palette.accentPressed, title: Palette.onAccent)
        case .quiet:
            look.paint(plate: Palette.emptyPlace, pressed: Palette.board, title: Palette.ink)
        }
        appearance = look
    }

    override var isHighlighted: Bool {
        didSet {
            View.animate(Moves.press) { setScale(isHighlighted ? 0.95 : 1) }
        }
    }

    /// Nothing to do with the button now: it is there, and pale.
    override var isEnabled: Bool {
        didSet {
            View.animate(Moves.press) { alpha = isEnabled ? 1 : 0.45 }
        }
    }
}

extension ButtonAppearance {
    @MainActor
    fileprivate mutating func paint(plate: ThemeColor, pressed: ThemeColor, title: ThemeColor) {
        normal.layer = LayerStyle(background: plate)
        normal.titleColor = title
        hovered = normal
        focused = normal
        disabled = normal
        highlighted.layer = LayerStyle(background: pressed)
        highlighted.titleColor = title
    }
}
