import struct
import zlib

from tools.picture import HEIGHT, WIDTH, screen, write_png


def test_screen_takes_every_second_pixel_as_rgb():
    raw = bytearray(512 * 480 * 4)
    at = (2 * (8 + 3)) * 512 * 4 + 5 * 8
    raw[at : at + 4] = bytes((0, 0x30, 0x20, 0x10))
    shot = screen(bytes(raw))
    assert len(shot) == WIDTH * HEIGHT * 3
    assert shot[(3 * WIDTH + 5) * 3 :][:3] == b"\x10\x20\x30"


def test_sheet_places_shots_in_rows(tmp_path):
    red, blue = b"\xff\0\0" * (WIDTH * HEIGHT), b"\0\0\xff" * (WIDTH * HEIGHT)
    path = tmp_path / "sheet.png"
    write_png(path, [red, red, blue], columns=2)
    data = path.read_bytes()
    assert struct.unpack(">II", data[16:24]) == (WIDTH * 2, HEIGHT * 2)
    start = data.index(b"IDAT")
    size = struct.unpack(">I", data[start - 4 : start])[0]
    rows = zlib.decompress(data[start + 4 : start + 4 + size])
    assert rows[1:4] == b"\xff\0\0"
    assert rows[(WIDTH * 2 * 3 + 1) * HEIGHT + 1 :][:3] == b"\0\0\xff"
