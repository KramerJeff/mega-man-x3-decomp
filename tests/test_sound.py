from dataclasses import replace

import pytest

from tests.helpers import make_rom
from tools.sound import SoundMap, read_uploads, sound_lines, trace_sound

LAYOUT = SoundMap(
    table=0x008000,
    driver=None,
    music=(0x0DD0,),
    effects=(0x1870,),
    effect_pointers=(0x1952,),
    directories=(0x3900,),
    instruments=(0x39C8,),
    samples=(0x3AF4,),
)


def block(aram, data):
    return len(data).to_bytes(2, "little") + aram.to_bytes(2, "little") + data


END = b"\x00\x00\x00\x00"


def lines_of(payload, at=0x008100, layout=LAYOUT, size=0x10000):
    rom = make_rom({at: payload}, size=size)
    sound = trace_sound(rom, layout, {layout.table + 3: at})
    found, raw = sound_lines(rom, sound)
    return {start: (length, text.split("\n")) for start, (length, text) in found.items()}, raw


def test_uploads_are_read_block_by_block():
    rom = make_rom({0x008100: block(0x0DD0, b"\x01\x02") + block(0x3900, b"\x03") + b"\x00\x00\xC0\x02"}, size=0x10000)
    upload, = read_uploads(rom, 0x008000, {0x008006: 0x008100})
    assert upload.number == 2
    assert upload.at == 0x008100 and upload.size == 15 and upload.entry == 0x02C0
    assert [(b.aram, b.at, b.data) for b in upload.blocks] == [(0x0DD0, 0x008104, b"\x01\x02"), (0x3900, 0x00810A, b"\x03")]


def test_music_pointers_and_loops_are_labels():
    tracks = b"\x17" + b"\x07\x28\x91\x92\x0E\x02\x0D\xE3\x17"
    pointers = b"\x0D\xE0" * 7 + b"\x0D\xE1"
    lines, raw = lines_of(block(0x0DD0, pointers + tracks) + END)
    size, text = lines[0x008100]
    assert size == 4 + 26 + 4 and raw == 0
    assert text == [
        "dw spc_01_end_0DEA-spc_01_pointers_0DD0,$0DD0",
        "base $0DD0",
        "spc_01_pointers_0DD0:",
        "dw " + ",".join(["spc_be(spc_01_track_0DE0)"] * 7 + ["spc_be(spc_01_track_0DE1)"]),
        "spc_01_track_0DE0:",
        "db $17",
        "spc_01_track_0DE1:",
        "db $07,$28",
        "spc_01_loop_0DE3:",
        "db $91,$92",
        "db $0E,$02",
        "dw spc_be(spc_01_loop_0DE3)",
        "db $17",
        "spc_01_end_0DEA:",
        "base off",
        "dw $0000,$0000",
    ]


def test_a_jump_into_the_middle_of_an_opcode_counts_from_the_label_before_it():
    tracks = b"\x09\x04\x08\x1C\x30\x17" + b"\x16\x0D\xE1"
    pointers = b"\x0D\xE0" * 7 + b"\x0D\xE6"
    lines, raw = lines_of(block(0x0DD0, pointers + tracks) + END)
    text = lines[0x008100][1]
    assert raw == 0
    assert "dw spc_be(spc_01_track_0DE0+1)" in text


def test_a_jump_into_an_effects_own_pointers_counts_from_its_start():
    sequence = b"\x10" + b"\x18\x85" * 7 + b"\x18\x86"
    lines, raw = lines_of(block(0x1870, b"\x01\x6C\x18\x74" + sequence + b"\x17" + b"\x16\x18\x82") + END)
    text = lines[0x008100][1]
    assert raw == 0
    assert "dw spc_be(spc_01_sequence_1874+14)" in text


def test_extra_effects_may_come_without_their_own_pointer_list():
    sequence = b"\x10" + b"\x34\x17" * 8 + b"\x17"
    layout = replace(LAYOUT, effects=(0x3400,))
    lines, raw = lines_of(block(0x1952, b"\x34\x06") + block(0x3400, b"\x01\x6C" + b"\x00" * 4 + sequence) + END, layout=layout)
    text = lines[0x008100][1]
    assert raw == 0
    assert "dw $0000,$0000" in text
    assert "dw spc_be(spc_01_sequence_3406)" in text


def test_a_stray_jump_stays_a_number():
    payload = block(0x0DD0, b"\x0D\xE0" * 8 + b"\x16\xC3\xF0") + END
    lines, raw = lines_of(payload, layout=replace(LAYOUT, strays=(0xC3F0,)))
    assert "dw spc_be($C3F0)" in lines[0x008100][1]
    assert raw == 0


def test_a_stray_no_track_uses_is_refused():
    payload = block(0x0DD0, b"\x0D\xE0" * 8 + b"\x17") + END
    with pytest.raises(ValueError, match="C3F0"):
        lines_of(payload, layout=replace(LAYOUT, strays=(0xC3F0,)))


def test_effects_hold_a_header_pointers_and_sequences():
    sequence = b"\x10" + b"\x18\x89" * 8 + b"\x17"
    lines, raw = lines_of(block(0x1870, b"\x02\x6C" + b"\x00\x00\x00\x00\x18\x78" + sequence) + END)
    text = lines[0x008100][1]
    assert raw == 0
    assert text[2:9] == [
        "spc_01_header_1870:",
        "db $02,$6C",
        "spc_01_pointers_1872:",
        "dw $0000,$0000,spc_be(spc_01_sequence_1878)",
        "spc_01_sequence_1878:",
        "db $10",
        "dw " + ",".join(["spc_be(spc_01_track_1889)"] * 8),
    ]


def test_effect_pointers_find_targets_in_the_next_block():
    sequence = b"\x10" + b"\x18\x85" * 8 + b"\x17"
    effects = block(0x1870, b"\x01\x6C\x18\x74" + sequence)
    lines, raw = lines_of(block(0x1952, b"\x18\x74") + effects + END)
    assert raw == 0
    assert "dw spc_be(spc_01_sequence_1874)" in lines[0x008100][1]


def test_directory_entries_name_samples_and_loops():
    sample = b"\x02" + b"\x11" * 8 + b"\x03" + b"\x22" * 8
    directory = b"\xF4\x3A\xFD\x3A"
    lines, raw = lines_of(block(0x3900, directory) + block(0x39C8, b"\x00\xFF\xF0\xB8\x04\x00") + block(0x3AF4, sample) + END)
    text = lines[0x008100][1]
    assert raw == 0
    assert "dw spc_01_sample_3AF4,spc_01_sample_3AF4+9" in text
    assert "db $00,$FF,$F0,$B8,$04,$00" in text
    assert "db $02,$11,$11,$11,$11,$11,$11,$11,$11" in text


def test_a_pointer_with_no_target_is_counted_as_raw():
    lines, raw = lines_of(block(0x1952, b"\x20\x00") + END)
    assert raw == 1
    assert "dw spc_be($2000)" in lines[0x008100][1]


def test_an_upload_is_cut_at_the_end_of_a_bank():
    music = b"\x0D\xE0" * 8 + b"\x0E\x02\x0D\xE0\x17"
    at = 0x00FFFF - 4 - 16 - 2
    lines, raw = lines_of(block(0x0DD0, music) + END, at=at)
    first, second = lines[at], lines[0x018000]
    assert first[0] == 0x10000 - (at & 0xFFFF) and first[0] + second[0] == 4 + 21 + 4
    assert first[1][-2:] == ["db spc_be(spc_01_track_0DE0)&$FF", "base off"]
    assert second[1][:3] == ["base $0DE3", "db spc_be(spc_01_track_0DE0)>>8", "db $17"]


def test_the_driver_is_code_with_tables():
    from tools.sound import Driver

    code = b"\x1F\x03\x04\x07\x04\xAA\xBB\x6F"
    layout = SoundMap(table=0x008000, driver=Driver(at=0x0400, entries=(0x0400,), code_tables=((0x0403, 1),), data=(0x0405,)))
    lines, raw = lines_of(block(0x0400, code) + b"\x00\x00\x00\x04", layout=layout)
    assert lines[0x008100][1][1:] == [
        "base $0400",
        "arch spc700",
        "spc_0400:",
        "jmp (spc_0403+x)",
        "spc_0403:",
        "dw spc_0407",
        "spc_0405:",
        "db $AA,$BB",
        "spc_0407:",
        "ret",
        "arch 65816",
        "spc_01_end_0408:",
        "base off",
        "dw $0000,spc_0400",
    ]


def test_a_block_no_rule_covers_is_refused():
    with pytest.raises(ValueError, match=r"\$5000"):
        lines_of(block(0x5000, b"\x00") + END)


HINT = """sound:
- table: $01:8000
  driver: {at: 0x0400, entries: [0x0400], code_tables: [{at: 0x0403, count: 1}], data: [0x0405]}
  music: [0x0DD0]
pointer_tables:
- {at: $01:8000, form: sound_streams}
"""
DRIVER = block(0x0400, b"\x1F\x03\x04\x07\x04\xAA\xBB\x6F") + b"\x00\x00\x00\x04"
MUSIC = block(0x0DD0, b"\x0D\xE0" * 8 + b"\x0E\x02\x0D\xE0\x17") + END


def test_the_hint_describes_the_sound_data(tmp_path):
    from tools.hints import load_hints
    from tools.sound import Driver

    path = tmp_path / "hints.yaml"
    path.write_text(HINT.replace("[0x0DD0]\n", "[0x0DD0]\n  strays: [0xC3F0]\n"))
    assert load_hints(str(path)).sound == [SoundMap(0x018000, Driver(0x0400, (0x0400,), ((0x0403, 1),), (0x0405,)), music=(0x0DD0,), strays=(0xC3F0,))]


def test_the_sound_data_assembles_back_across_a_bank(tmp_path):
    from tests.helpers import assemble
    from tools.emit import emit
    from tools.hints import load_hints
    from tools.symbols import Symbols
    from tools.trace import trace

    path = tmp_path / "hints.yaml"
    path.write_text(HINT)
    music = 0x7FFF - 4 - 16 - 2
    table = b"\x06\x00\x00" + music.to_bytes(3, "little")
    rom = make_rom({0x018000: table + DRIVER, 0x018000 + music: MUSIC}, size=0x20000)
    written = emit(rom, trace(rom, [], load_hints(str(path))), Symbols(rom={}, ram={}), tmp_path / "asm")
    assert assemble(written[0]) == rom
    text = (tmp_path / "asm" / "bank_01.asm").read_text()
    assert "data_018006:\ndw spc_00_end_0408-spc_0400,$0400\n" in text
    assert "dw $0000,spc_0400" in text
    assert written.raw_sound_words == 0
