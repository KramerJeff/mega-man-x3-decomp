import pytest

from tools.console import Console, button_mask

RESET = 0x7FFC


def tiny_rom(code, more=()):
    rom = bytearray(0x200000)
    rom[0 : len(code)] = code
    rom[RESET : RESET + 2] = b"\x00\x80"
    for offset, data in more:
        rom[offset : offset + len(data)] = data
    return bytes(rom)


@pytest.fixture
def console():
    made = []

    def make(rom, **options):
        made.append(Console(rom, **options))
        return made[-1]

    yield make
    for one in made:
        one.close()


def test_buttons():
    assert button_mask("b+start+right") == 0x0001 | 0x0008 | 0x0080
    assert button_mask("") == 0


def test_unknown_button():
    with pytest.raises(ValueError):
        button_mask("jump")


def test_cpu_runs_from_the_reset_vector(console):
    one = console(tiny_rom(bytes.fromhex("A95A850780FE")))
    one.frame()
    assert one.ram[7] == 0x5A


def test_cpu_reads_and_writes_the_cx4(console):
    program = bytes.fromhex("A9078D807FAD807F8507A9998D0060AD0070850880FE")
    one = console(tiny_rom(program))
    one.frame()
    assert (one.ram[7], one.ram[8]) == (7, 0x99)


def test_cx4_runs_while_the_cpu_waits(console):
    start = "A9008D497FA9808D4A7FA9028D4B7F9C4D7F9C4E7F9C4F7F"
    wait = "2C5E7F70FBAD807F850780FE"
    one = console(tiny_rom(bytes.fromhex(start + wait), [(0x10000, bytes.fromhex("376460E000FC"))]))
    one.frame()
    assert one.ram[7] == 0x37


def test_banks_past_the_rom_mirror_it(console):
    one = console(tiny_rom(bytes.fromhex("AF008050850780FE"), [(0x80000, b"\x4D")]))
    one.frame()
    assert one.ram[7] == 0x4D


def test_state_round_trip(console):
    one = console(tiny_rom(bytes.fromhex("A95A8D8060E60780FC")))
    one.frame()
    state = one.save()
    before = bytes(one.ram)
    one.frame()
    after = bytes(one.ram)
    assert before != after
    one.load(state)
    assert bytes(one.ram) == before
    one.frame()
    assert bytes(one.ram) == after


@pytest.mark.real_rom
class TestRealGame:
    def test_boots_and_shows_something(self, console, rom):
        one = console(rom)
        for _ in range(600):
            one.frame()
        assert any(one.vram)
        assert len(set(one.picture())) > 8

    def test_same_input_gives_the_same_run(self, console, rom):
        ends = []
        for _ in range(2):
            one = console(rom)
            for i in range(300):
                one.frame(button_mask("start") if i % 40 < 4 else 0)
            ends.append(bytes(one.ram))
        assert ends[0] == ends[1]


def test_equal_consoles_save_equal_states(console):
    one, two = (console(tiny_rom(bytes.fromhex("80FE"))) for _ in range(2))
    assert one.save() == two.save()


def test_a_loaded_console_saves_what_it_loaded(console):
    one, two = (console(tiny_rom(bytes.fromhex("80FE")), facts=True) for _ in range(2))
    one.frame()
    state = one.save()
    two.load(state)
    assert two.save() == state
    one.frame()
    two.frame()
    assert two.save() == one.save()
