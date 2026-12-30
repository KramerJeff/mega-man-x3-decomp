import pytest

from tests.test_console import tiny_rom
from tools.probe import FLAGS, run_routine

ADD = b"\x18\x75\x05\x95\x06\x60"
FAR = b"\xE6\x10\x6B"
LOOP = b"\x80\xFE"


def rom_with(code, at=0x8100):
    rom = bytearray(tiny_rom(LOOP, []).ljust(0x10000, b"\0"))
    rom[at & 0x7FFF : (at & 0x7FFF) + len(code)] = code
    return bytes(rom)


def test_a_near_routine_runs_with_the_given_registers_and_page():
    ram = run_routine(rom_with(ADD), 0x008100, {0x0D1D + 2: 5}, a=3, x=2, dp=0x0D18)
    assert ram[0x0D1E + 2] == 8


def test_a_far_routine_returns():
    assert run_routine(rom_with(FAR), 0x008100, {0x10: 4}, far=True)[0x10] == 5


def test_word_registers():
    code = b"\xA5\x10\x1A\x85\x10\x60"
    ram = run_routine(rom_with(code), 0x008100, {0x10: 0xFF}, m8=False)
    assert (ram[0x10], ram[0x11]) == (0, 1)


def test_a_routine_that_never_returns_is_reported():

    with pytest.raises(TimeoutError, match="00:8100"):
        run_routine(rom_with(LOOP), 0x008100, {})


def test_the_flags_at_the_end_are_kept():
    assert run_routine(rom_with(b"\x38\x60"), 0x008100, {})[FLAGS] & 1 == 1
    assert run_routine(rom_with(b"\x18\x60"), 0x008100, {})[FLAGS] & 1 == 0
