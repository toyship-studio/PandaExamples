import PandaUI

/// A press that becomes a move once it has gone far enough: the board answers under the finger and
/// does not wait for it to be lifted. One press is one move.
struct Swipe {
    /// Points a pointer goes before it is a swipe.
    private static let threshold: Float = 24

    private var start: Point?

    mutating func begin(at point: Point) {
        start = point
    }

    mutating func end() {
        start = nil
    }

    /// The direction of the press, told once.
    mutating func moved(to point: Point) -> Direction? {
        guard let start else { return nil }
        let x = point.x - start.x
        let y = point.y - start.y
        guard max(abs(x), abs(y)) >= Swipe.threshold else { return nil }
        self.start = nil
        if abs(x) > abs(y) {
            return x > 0 ? .right : .left
        }
        return y > 0 ? .down : .up
    }
}
