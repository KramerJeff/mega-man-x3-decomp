import struct
import zlib

WIDTH = 256
HEIGHT = 224
TOP = 8
RAW_ROW = 512 * 4


def screen(raw):
    out = bytearray()
    for y in range(HEIGHT):
        start = (y + TOP) * 2 * RAW_ROW
        line = raw[start : start + RAW_ROW]
        row = bytearray(WIDTH * 3)
        row[0::3], row[1::3], row[2::3] = line[3::8], line[2::8], line[1::8]
        out += row
    return bytes(out)


def _chunk(kind, data):
    return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data))


def write_png(path, shots, columns=1):
    write_image(path, shots, WIDTH, HEIGHT, columns)


def write_image(path, shots, width, height, columns):
    columns = min(columns, len(shots))
    rows = -(-len(shots) // columns)
    blank = bytes(width * 3)
    lines = bytearray()
    for row in range(rows):
        across = shots[row * columns : (row + 1) * columns]
        for y in range(height):
            start = y * width * 3
            lines += b"\0" + b"".join(shot[start : start + width * 3] for shot in across) + blank * (columns - len(across))
    header = struct.pack(">IIBBBBB", width * columns, height * rows, 8, 2, 0, 0, 0)
    with open(path, "wb") as file:
        file.write(b"\x89PNG\r\n\x1a\n" + _chunk(b"IHDR", header) + _chunk(b"IDAT", zlib.compress(bytes(lines))) + _chunk(b"IEND", b""))
