/// A tile of the board. It keeps its id for as long as it lives, so what shows it can follow it from
/// one place to another; two tiles that meet are gone, and the one they make has an id of its own.
struct Tile: Identifiable, Codable {
    let id: Int
    let value: Int
}
