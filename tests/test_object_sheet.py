import struct

from tools.object_sheet import CELL, LISTS, Sheet, crop, digits, seen
from tools.picture import HEIGHT, WIDTH


def ram_with(slot, kind, x, y, visible=0x81, camera=(0x100, 0x200)):
    ram = bytearray(0x20000)
    struct.pack_into("<H", ram, 0x1E5D, camera[0])
    struct.pack_into("<H", ram, 0x1E60, camera[1])
    ram[slot] = 1
    struct.pack_into("<H", ram, slot + 5, x)
    struct.pack_into("<H", ram, slot + 8, y)
    ram[slot + 0x0A] = kind
    ram[slot + 0x0E] = visible
    ram[slot + 0x17] = 0x83
    return ram


def test_a_visible_object_is_seen_at_its_screen_position():
    ram = ram_with(LISTS["enemies"][0] + 0x40, 0x2C, 0x150, 0x240)
    assert list(seen(ram)) == [("enemies", 0x2C, 3, 0x50, 0x40)]


def test_objects_not_drawn_or_off_the_screen_are_skipped():
    slot = LISTS["enemies"][0]
    assert list(seen(ram_with(slot, 1, 0x150, 0x240, visible=1))) == []
    assert list(seen(ram_with(slot, 1, 0x250, 0x240))) == []


def test_small_objects_have_no_position():
    assert "small_objects" not in LISTS


def test_a_crop_is_centred_and_padded():
    shot = bytearray(WIDTH * HEIGHT * 3)
    shot[(10 * WIDTH + 20) * 3 : (10 * WIDTH + 20) * 3 + 3] = b"\1\2\3"
    cell = crop(bytes(shot), 20, 10)
    middle = CELL // 2
    assert len(cell) == CELL * CELL * 3
    assert cell[(middle * CELL + middle) * 3 :][:3] == b"\1\2\3"
    assert cell[:3] == b"\0\0\0"


def test_a_sheet_keeps_new_frames_first_and_a_few_of_each_type():
    sheet = Sheet(keep=2)
    assert sheet.wants("enemies", 5, 1, 100)
    sheet.add("enemies", 5, 1, 100, b"a")
    assert not sheet.wants("enemies", 5, 1, 101)
    assert sheet.wants("enemies", 5, 2, 101)
    sheet.add("enemies", 5, 2, 101, b"b")
    assert not sheet.wants("enemies", 5, 3, 900)
    other = Sheet(keep=3)
    other.add("enemies", 5, 1, 7, b"c")
    other.add("enemies", 5, 4, 9, b"d")
    sheet.keep = 3
    sheet.join(other)
    assert sheet.cells["enemies", 5] == {1: b"a", 2: b"b", 4: b"d"}


def test_digits_draw_the_type_on_a_cell():
    blank = bytes(CELL * CELL * 3)
    assert digits(blank, 0x1A) != digits(blank, 0x1B) != blank
    assert len(digits(blank, 0x1A)) == len(blank)


def test_spawn_records_are_read_by_column():
    from tools.object_sheet import spawns

    rom = bytearray(0x200000)
    table = 0x1E4E4B
    struct.pack_into("<H", rom, table + 2, 0xE000)
    rom[0x1E6000 : 0x1E6000 + 24] = bytes.fromhex("02" "03 4001 05 07 1002" "00 5001 06 08 3082" "09" "02 6001 01 00 4082" "09")
    assert spawns(rom, 1) == [("enemies", 5, 7, 0x210, 0x140), ("items", 6, 8, 0x230, 0x150), ("small_objects", 1, 0, 0x240, 0x160)]


class StepConsole:
    def __init__(self):
        self.ram = ram_with(LISTS["enemies"][0], 7, 0x150, 0x240)
        self.at = 0
        self.drawn = []

    def save(self):
        return self.at

    def load(self, state):
        self.at = state

    def frame(self, buttons, draw):
        self.at += 100
        self.drawn.append(draw)

    def picture(self):
        return bytes([0x80]) * (512 * 480 * 4)


def test_a_step_is_drawn_ahead_and_taken_back():
    from tools.object_sheet import look_ahead

    console, sheet = StepConsole(), Sheet(keep=2)
    look_ahead(console, sheet, 8, 0)
    assert console.at == 0
    assert console.drawn == [True]
    assert set(sheet.cells) == {("enemies", 7)}
    look_ahead(console, sheet, 16, 0)
    assert console.drawn == [True]
