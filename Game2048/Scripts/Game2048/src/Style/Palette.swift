import PandaUI

/// The colors of the game. To paint it anew is to change this file.
@MainActor
enum Palette {
    static let sky = LayerGradient(start: color(0xFFF8EC), end: color(0xF4DFC8), direction: .topToBottom)
    static let board = color(0xB5A08E)
    static let emptyPlace = color(0xC9B8A7)
    static let ink = color(0x6B5D52)
    static let paleInk = color(0x9C8B7C)
    static let accent = color(0xEE6C4D)
    static let accentPressed = color(0xD65A3D)
    static let onAccent = color(0xFFFFFF)
    static let caption = color(0xF0E4D6)
    static let veil = color(0xFFF8EC, alpha: 0.9)

    /// The plate of a tile: warmer the more it is worth, gold from 2048 on.
    static func plate(of value: Int) -> LayerGradient {
        let (top, bottom) = plates[value] ?? (0x6D4FC2, 0x4A2F9B)
        return LayerGradient(start: color(top), end: color(bottom), direction: .topToBottom)
    }

    static func number(on value: Int) -> ThemeColor {
        value <= 4 ? ink : onAccent
    }

    private static let plates: [Int: (UInt32, UInt32)] = [
        2: (0xFBF3EA, 0xF1E5D8),
        4: (0xFAEBCF, 0xF2DDB4),
        8: (0xFBC08A, 0xF3A565),
        16: (0xFBA36C, 0xF28547),
        32: (0xFB8B6E, 0xEF6A4B),
        64: (0xF76B4C, 0xE44A2C),
        128: (0xF26A8D, 0xDC4470),
        256: (0xD968B8, 0xB9459A),
        512: (0xA77BE8, 0x8455CF),
        1024: (0x5FA8EE, 0x3B82D1),
        2048: (0xFFD75E, 0xF2AF1D),
    ]

    private static func color(_ hex: UInt32, alpha: Float = 1) -> ThemeColor {
        ThemeColor(
            red: Float((hex >> 16) & 0xFF) / 255,
            green: Float((hex >> 8) & 0xFF) / 255,
            blue: Float(hex & 0xFF) / 255,
            alpha: alpha
        )
    }
}
