import pytest

from tools.extract_assets import load_assets
from tools.rom import ROOT, load_rom, rom_path, snes_to_pc
from tools.unpack import GRAPHICS_LIST, Layout, asset_lines, graphics_assets, unpack_graphics, unpack_layout


def rom_with(parts, size=0x10000):
    rom = bytearray(b"\xff" * size)
    for at, data in parts.items():
        rom[snes_to_pc(at) : snes_to_pc(at) + len(data)] = data
    return bytes(rom)


def test_layout_runs_repeat_or_count_up():
    rom = rom_with({0x008000: bytes([5, 1, 9, 0x82, 7, 3, 1, 0xFF])})
    assert unpack_layout(rom, 0x008000) == Layout(5, 1, 9, bytes([7, 7, 1, 2, 3]), 0x008008)


def test_graphics_mix_plain_bytes_and_copies():
    rom = rom_with({0x008000: bytes([0b00100000, 0x41, 0x42, 5 << 2, 2, 0x43])})
    assert unpack_graphics(rom, 0x008000, 8) == (b"ABABABAC", 0x008006)


def test_graphics_streams_cross_into_the_next_bank():
    rom = rom_with({0x00FFFE: b"\x00\x41", 0x018000: b"\x42"})
    assert unpack_graphics(rom, 0x00FFFE, 2) == (b"AB", 0x018001)


def test_graphics_that_overrun_their_size_fail():
    rom = rom_with({0x008000: bytes([0b01000000, 0x41, 5 << 2, 1])})
    with pytest.raises(ValueError, match="overruns"):
        unpack_graphics(rom, 0x008000, 3)


@pytest.mark.real_rom
def test_every_packed_graphics_entry_unpacks_to_its_size():
    rom = load_rom(rom_path())
    for at in range(GRAPHICS_LIST, GRAPHICS_LIST + 221 * 5, 5):
        entry = rom[snes_to_pc(at) : snes_to_pc(at) + 5]
        size = int.from_bytes(entry[3:], "little")
        data, _ = unpack_graphics(rom, int.from_bytes(entry[:3], "little"), size)
        assert len(data) == size


@pytest.mark.real_rom
def test_every_stage_layout_fills_its_rectangle():
    rom = load_rom(rom_path())
    for table in (0x0689B3, 0x068BDE):
        for at in range(table, table + 17 * 3, 3):
            pc = snes_to_pc(at)
            found = unpack_layout(rom, int.from_bytes(rom[pc : pc + 3], "little"))
            assert len(found.cells) == found.width * found.height
            assert max(found.cells) < found.screens


def test_each_stream_is_an_asset_and_a_crossing_one_is_two():
    rom = rom_with({
        0x008000: bytes.fromhex("008101 0100 FEFF01 0200 008101 0100"),
        0x018100: b"\x00\x41",
        0x01FFFE: b"\x00\x41",
        0x028000: b"\x42",
    }, 0x18000)
    found = graphics_assets(rom, 0x008000, 3)
    assert found == [("packed_graphics_000", 0x018100, 2), ("packed_graphics_001_a", 0x01FFFE, 2), ("packed_graphics_001_b", 0x028000, 1)]


def test_assets_are_written_one_per_line(tmp_path):
    path = tmp_path / "assets.yaml"
    path.write_text(asset_lines([("packed_graphics_000", 0x018100, 2)]))
    (asset,) = load_assets(path)
    assert (asset.name, asset.start, asset.length, asset.kind) == ("packed_graphics_000", 0x018100, 2, "packed_graphics")


@pytest.mark.real_rom
def test_the_asset_list_names_every_stream():
    listed = [(a.name, a.start, a.length) for a in load_assets(f"{ROOT}/config/assets.yaml") if a.kind == "packed_graphics"]
    assert listed == graphics_assets(load_rom(rom_path()))
    assert len({name[:19] for name, _, _ in listed}) == 218
