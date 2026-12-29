import ctypes

import pytest

from tools.host import load_host

HALT = 0xFC00
STATUS = 0x7F5E
RUNNING = 0x40


class Chip:
    def __init__(self, words=(), rom=None):
        self.lib = load_host()
        self.rom = bytearray(rom or bytes(0x200000))
        for i, word in enumerate(words):
            self.rom[0x10000 + i * 2 : 0x10002 + i * 2] = word.to_bytes(2, "little")
        self.image = (ctypes.c_uint8 * len(self.rom)).from_buffer(self.rom)
        self.chip = self.lib.cx4_new(self.image, len(self.rom))

    def close(self):
        self.lib.cx4_free(self.chip)

    def read(self, address):
        return self.lib.cx4_read(self.chip, address)

    def write(self, address, *values):
        for i, value in enumerate(values):
            self.lib.cx4_write(self.chip, address + i, value)

    def clock(self, clocks):
        self.lib.cx4_run(self.chip, clocks)

    def reg(self, number):
        return int.from_bytes(bytes(self.read(0x7F80 + number * 3 + i) for i in range(3)), "little")

    def set_reg(self, number, value):
        self.write(0x7F80 + number * 3, *value.to_bytes(3, "little"))

    def start(self, page=0, pc=0):
        self.write(0x7F49, 0x00, 0x80, 0x02)
        self.write(0x7F4D, page & 0xFF, page >> 8)
        self.write(0x7F4F, pc)

    def finish(self, page=0, pc=0):
        self.start(page, pc)
        for _ in range(10000):
            if not self.read(STATUS) & RUNNING:
                return self
            self.clock(1000)
        raise AssertionError("the chip never stopped")


@pytest.fixture
def chip():
    made = []

    def make(*words, rom=None, **regs):
        chip = Chip(words, rom)
        made.append(chip)
        for name, value in regs.items():
            chip.set_reg(int(name[1:]), value)
        return chip

    yield make
    for one in made:
        one.close()


def result(chip, *words, **regs):
    one = chip(*words, 0xE06F, HALT, **regs).finish()
    return one.reg(15)


def flags(chip, *words, **regs):
    program = list(words)
    for bit, jump in enumerate((0x0C00, 0x1000, 0x1400, 0x1800)):
        base = len(program)
        program += [jump | (base + 3), 0x6400, 0x0800 | (base + 4), 0x6401, 0xE060 | (8 + bit)]
    one = chip(*program, HALT, **regs).finish()
    return "".join(name for bit, name in enumerate("ZCNV") if one.reg(8 + bit))


def test_general_registers_are_24_bit_little_endian(chip):
    one = chip()
    one.write(0x7F83, 0x56, 0x34, 0x12)
    assert one.reg(1) == 0x123456


def test_chip_is_idle_until_the_program_counter_is_written(chip):
    one = chip(HALT)
    assert not one.read(STATUS) & RUNNING
    one.start()
    assert one.read(STATUS) & RUNNING


def test_start_uses_page_and_program_counter(chip):
    rom = bytearray(0x200000)
    rom[0x10000 + 512 * 3 + 0x20 : 0x10000 + 512 * 3 + 0x26] = bytes.fromhex("5A6460E000FC")
    assert chip(rom=rom).finish(page=3, pc=0x10).reg(0) == 0x5A


@pytest.mark.parametrize(
    "word, expected",
    [
        (0x8061, 0x000111), (0x8161, 0x000211), (0x8261, 0x010011), (0x8361, 0x000011),
        (0x8461, 0x000161), (0x8861, 0xFFFF11), (0x8C61, 0xFFFF61), (0x9061, 0x0000EF),
        (0x9461, 0x00009F), (0xA061, 0xFFFEEE), (0xA861, 0x000111), (0xAC61, 0x000161),
        (0xB061, 0x000000), (0xB661, 0x000000), (0xB861, 0x000111), (0xBC61, 0x000161),
    ],
)
def test_arithmetic_and_logic(chip, word, expected):
    assert result(chip, 0x6060, word, r0=0x000100, r1=0x000011) == expected


@pytest.mark.parametrize(
    "word, a, expected",
    [
        (0xC404, 0x800010, 0x080001), (0xCC04, 0x800010, 0xF80001), (0xD404, 0x800011, 0x180001),
        (0xDC04, 0x800011, 0x000110), (0xC418, 0x800010, 0x000000), (0xCC18, 0x800010, 0xFFFFFF),
        (0xC41C, 0x800010, 0x800010), (0xDC18, 0x800011, 0x000000), (0xD418, 0x812345, 0x812345),
        (0xC061, 0x800010, 0x080001), (0x5900, 0x1234F0, 0xFFFFF0), (0x5A00, 0x127FF0, 0x007FF0),
    ],
)
def test_shifts_and_sign_extension(chip, word, a, expected):
    assert result(chip, 0x6060, word, r0=a, r1=4) == expected


@pytest.mark.parametrize(
    "word, a, other, expected",
    [
        (0x8061, 0xFFFFFF, 1, "ZC"), (0x8061, 0x7FFFFF, 1, "NV"), (0x8061, 1, 1, ""),
        (0x9061, 5, 5, "ZC"), (0x9061, 5, 6, "N"), (0x9061, 0x800000, 1, "CV"),
        (0x5061, 5, 6, "N"), (0x4861, 5, 6, "C"), (0x4861, 6, 5, "N"), (0xB061, 0x800000, 0x800000, "N"),
        (0xDC01, 0x800000, 0, "Z"),
    ],
)
def test_flags(chip, word, a, other, expected):
    assert flags(chip, 0x6060, word, r0=a, r1=other) == expected


def test_logic_keeps_carry(chip):
    assert flags(chip, 0x6060, 0x8401, 0xBC01, r0=0xFFFFFF) == "C"


def test_compare_keeps_the_accumulator(chip):
    assert result(chip, 0x6060, 0x5405, r0=9) == 9


@pytest.mark.parametrize(
    "word, a, other, high, low",
    [(0x9861, 0xFFFFFF, 3, 0xFFFFFF, 0xFFFFFD), (0x9861, 0x400000, 0x000100, 0x000040, 0), (0x9CFF, 0xFFFFFF, 0, 0xFFFFFF, 0xFFFF01)],
)
def test_multiply_is_signed(chip, word, a, other, high, low):
    one = chip(0x6060, word, 0x0000, 0x6001, 0xE062, 0x6002, 0xE063, HALT, r0=a, r1=other).finish()
    assert (one.reg(2), one.reg(3)) == (high, low)


def test_constants(chip):
    program = []
    for i in range(16):
        program += [0x6050 + i, 0xE060 + i]
    one = chip(*program, HALT).finish()
    assert [one.reg(i) for i in range(16)] == [
        0x000000, 0xFFFFFF, 0x00FF00, 0xFF0000, 0x00FFFF, 0xFFFF00, 0x800000, 0x7FFFFF,
        0x008000, 0x007FFF, 0xFF7FFF, 0xFFFF7F, 0x010000, 0xFEFFFF, 0x000100, 0x00FEFF,
    ]


def test_swap(chip):
    one = chip(0x6407, 0xF001, 0xE062, HALT, r1=9).finish()
    assert (one.reg(1), one.reg(2)) == (7, 9)


def test_call_and_return(chip):
    one = chip(0x2804, 0x8401, 0xE060, HALT, 0x6410, 0x3C00).finish()
    assert one.reg(0) == 0x11


def test_far_jump_loads_the_page(chip):
    rom = bytearray(0x200000)
    rom[0x10000 + 512 * 2 + 8 : 0x10000 + 512 * 2 + 14] = bytes.fromhex("776460E000FC")
    assert chip(0x6702, 0x0A04, rom=rom).finish().reg(0) == 0x77


def test_far_call_returns_to_the_first_page(chip):
    rom = bytearray(0x200000)
    rom[0x10000 + 512 * 2 : 0x10000 + 512 * 2 + 4] = bytes.fromhex("7764003C")
    assert chip(0x6702, 0x2A00, 0x8401, 0xE060, HALT, rom=rom).finish().reg(0) == 0x78


@pytest.mark.parametrize("word, expected", [(0x2601, 0), (0x2600, 1), (0x2501, 0), (0x2701, 1), (0x2401, 1)])
def test_skip(chip, word, expected):
    one = chip(0x6400, 0x5400, word, 0x6401, 0xE060, HALT).finish()
    assert one.reg(0) == expected


def test_page_register_can_be_set_by_halves(chip):
    one = chip(0x7C34, 0x7D12, 0x6028, 0xE060, HALT).finish()
    assert one.reg(0) == 0x1234


def test_data_ram_by_byte(chip):
    one = chip(0x6410, 0xE01C, 0x6060, 0xE00C, 0xEC02, 0xED03, 0xEE04, 0x6412, 0x6800, 0x6C03, 0x600C, 0xE061, HALT, r0=0x123456)
    one.finish()
    assert [one.read(0x6012 + i) for i in range(3)] == [0x56, 0x34, 0x12]
    assert one.reg(1) == 0x123434


def test_data_ram_is_shared_with_the_cpu(chip):
    one = chip()
    one.write(0x6BFF, 0x9C)
    assert (one.read(0x6BFF), one.read(0x7BFF)) == (0x9C, 0x9C)


def test_data_rom_lookup(chip):
    one = chip(0x6402, 0x7000, 0x6008, 0xE060, 0x7600, 0x7601, 0x6008, 0xE061, HALT).finish()
    assert (one.reg(0), one.reg(1)) == (0x400000, 0x03243A)


def test_bus_read(chip):
    rom = bytearray(0x200000)
    rom[0x140000] = 0xA7
    one = chip(0x6260, 0x612E, 0x4000, 0x1C00, 0x6003, 0xE061, 0x6013, 0xE062, HALT, rom=rom, r0=0x288000).finish()
    assert (one.reg(1), one.reg(2)) == (0xA7, 0x288001)


def test_clear(chip):
    assert result(chip, 0x64FF, 0xF800) == 0


def test_dma_copies_rom_to_data_ram(chip):
    rom = bytearray(0x200000)
    rom[0x28000:0x28004] = b"\x11\x22\x33\x44"
    one = chip(rom=rom)
    one.write(0x7F40, 0x00, 0x80, 0x05, 0x04, 0x00, 0x10, 0x60, 0x00)
    assert one.read(STATUS) & RUNNING
    one.clock(1000)
    assert not one.read(STATUS) & RUNNING
    assert [one.read(0x6010 + i) for i in range(5)] == [0x11, 0x22, 0x33, 0x44, 0]


def test_a_program_takes_time(chip):
    one = chip(*[0x0000] * 100, HALT)
    one.start()
    one.clock(200)
    assert one.read(STATUS) & RUNNING


def test_locked_page_is_not_loaded_again(chip):
    one = chip(HALT)
    one.finish()
    one.start()
    one.clock(4)
    assert not one.read(STATUS) & RUNNING


def crossing(chip, cache_page):
    rom = bytearray(0x200000)
    rom[0x10000 + 508 : 0x10000 + 512] = bytes.fromhex("05670000")
    rom[0x10000 + 5 * 512 : 0x10000 + 5 * 512 + 6] = bytes.fromhex("216460E000FC")
    one = chip(rom=rom)
    one.write(0x7F49, 0x00, 0x80, 0x02)
    one.write(0x7F48, cache_page)
    return one.finish(pc=0xFE).reg(0)


def test_first_cache_page_runs_on_into_the_page_register(chip):
    assert crossing(chip, 0) == 0x21


def test_second_cache_page_stops_at_its_end(chip):
    assert crossing(chip, 1) == 0


@pytest.mark.real_rom
class TestSelfTests:
    @pytest.fixture
    def real(self, chip, rom):
        return chip(rom=rom)

    def test_data_rom_checksum(self, real):
        assert real.finish(page=0xE, pc=0x89).reg(0) == 0x054336

    def test_square(self, real):
        real.set_reg(0, 0xFFFFFD)
        real.finish(page=0xE, pc=0x54)
        assert (real.reg(1), real.reg(2)) == (9, 0)

    def test_ram_checksum(self, real):
        for i in range(0x800):
            real.write(0x6000 + i, i & 0xFF)
        assert real.finish(page=0xE, pc=0x40).reg(0) == sum(i & 0xFF for i in range(0x800))
