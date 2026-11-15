import PandaUI

/// The shadows under the plates.
@MainActor
enum Shadows {
    static let board = ShadowStyle(color: Color(0.36, 0.24, 0.14, 0.28), offset: Point(0, 14), radius: 34, spread: -4)
    static let tile = ShadowStyle(color: Color(0.3, 0.18, 0.08, 0.22), offset: Point(0, 3), radius: 6, spread: 0)
}
