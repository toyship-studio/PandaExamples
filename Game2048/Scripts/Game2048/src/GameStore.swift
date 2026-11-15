import Bamboo
import Foundation

/// Keeps the game between runs: a file of JSON in the folder the engine gives a game for its data.
@MainActor
enum GameStore {
    static func load() -> Game? {
        guard let file, let data = try? Data(contentsOf: file) else { return nil }
        do {
            return try JSONDecoder().decode(Game.self, from: data)
        } catch {
            Logger.warning("The saved game is not read, a new one starts: \(error)")
            return nil
        }
    }

    static func save(_ game: Game) {
        guard let file else { return }
        do {
            try JSONEncoder().encode(game).write(to: file, options: .atomic)
        } catch {
            Logger.error("The game is not saved: \(error)")
        }
    }

    private static var file: URL? {
        let folder = ApplicationAPI.getPersistentDataPath()
        return folder.isEmpty ? nil : URL(fileURLWithPath: folder).appendingPathComponent("game.json")
    }
}
