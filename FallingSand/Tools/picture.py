"""A picture made of a function: every pixel is asked for its color."""
import pathlib
import struct
import zlib


def write(file, width, height, color):
    """`color(x, y)` gives (r, g, b), or (r, g, b, a), from 0 to 1 for the middle of a pixel."""
    rows = bytearray()
    for y in range(height):
        rows.append(0)  # the filter of the row: none
        for x in range(width):
            rows += bytes(round(255 * max(0, min(1, channel))) for channel in color((x + 0.5) / width, (y + 0.5) / height))

    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))

    kind = 6 if len(color(0.5, 0.5)) == 4 else 2  # with alpha or without
    header = struct.pack(">IIBBBBB", width, height, 8, kind, 0, 0, 0)
    file = pathlib.Path(file)
    file.parent.mkdir(parents=True, exist_ok=True)
    file.write_bytes(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) + chunk(b"IDAT", zlib.compress(bytes(rows), 9)) + chunk(b"IEND", b""))


def mix(a, b, share):
    share = max(0, min(1, share))
    return tuple(x + (y - x) * share for x, y in zip(a, b))


def smooth(low, high, value):
    share = max(0, min(1, (value - low) / (high - low)))
    return share * share * (3 - 2 * share)
