"""An alphabet of neon tubes: the lines of the letters of the sign. A letter stands on y = 0 and is
1 wide and 1.4 high; a line that ends where it began is closed."""

H = 1.4

LETTERS = {
    "A": [[(0, 0), (0.5, H), (1, 0)], [(0.21, 0.5), (0.79, 0.5)]],
    "E": [[(1, H), (0, H), (0, 0), (1, 0)], [(0, H / 2), (0.75, H / 2)]],
    "M": [[(0, 0), (0, H), (0.5, 0.55), (1, H), (1, 0)]],
    "N": [[(0, 0), (0, H), (1, 0), (1, H)]],
    "O": [[(0, 0), (0, H), (1, H), (1, 0), (0, 0)]],
    "R": [[(0, 0), (0, H), (1, H), (1, 0.65), (0, 0.65)], [(0.45, 0.65), (1, 0)]],
    "S": [[(1, H), (0, H), (0, 0.72), (1, 0.72), (1, 0), (0, 0)]],
    "W": [[(0, H), (0.22, 0), (0.5, 0.85), (0.78, 0), (1, H)]],
}


def word(text, gap=0.42):
    """The lines of a word, its middle at zero: a list of (points, closed)."""
    width = len(text) + gap * (len(text) - 1)
    lines = []
    for index, letter in enumerate(text):
        left = index * (1 + gap) - width / 2
        for line in LETTERS[letter]:
            closed = line[0] == line[-1]
            points = [(left + x, y, 0.0) for x, y in (line[:-1] if closed else line)]
            lines.append((points, closed))
    return lines
