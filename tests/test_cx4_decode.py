import pytest

from tests.helpers import assemble
from tools.cx4_decode import MACROS, decode, encode, format_op, macro_lines
from tools.rom import snes_to_pc


@pytest.mark.parametrize("word, text", [
    (0x0000, "%cx_nop()"),
    (0x0805, "%cx_jump($05)"),
    (0x0A05, "%cx_jump_far($05)"),
    (0x0C05, "%cx_jump_eq($05)"),
    (0x1C00, "%cx_wait()"),
    (0x2501, "%cx_skip_cs()"),
    (0x2600, "%cx_skip_ne()"),
    (0x2832, "%cx_call($32)"),
    (0x3C00, "%cx_return()"),
    (0x4000, "%cx_next_address()"),
    (0x5061, "%cx_cmp(0, !cx_r1)"),
    (0x0405, None),
    (0x5A00, "%cx_sign16()"),
    (0x6060, "%cx_load(!cx_r0)"),
    (0x6405, "%cx_load_imm($05)"),
    (0x612E, "%cx_load_data(!cx_rom_read)"),
    (0x6C07, "%cx_ram_read_at(0, $07)"),
    (0x6900, "%cx_ram_read(1)"),
    (0x7000, "%cx_table()"),
    (0x7601, "%cx_table_at($201)"),
    (0x7C06, "%cx_page($06)"),
    (0x7D00, "%cx_page_high($00)"),
    (0x8268, "%cx_add(8, !cx_r8)"),
    (0x8640, "%cx_add_imm(8, $40)"),
    (0x9861, "%cx_mul(!cx_r1)"),
    (0xC408, "%cx_shr_imm($08)"),
    (0xE01C, "%cx_store(!cx_ram_pointer)"),
    (0xE12E, "%cx_store_data(!cx_rom_read)"),
    (0xEE0E, "%cx_ram_write_at(2, $0E)"),
    (0xF063, "%cx_swap(!cx_r3)"),
    (0xF800, "%cx_clear()"),
    (0xFC00, "%cx_stop()"),
])
def test_formats(word, text):
    op = decode(word)
    assert (format_op(op) if op else None) == text


def test_every_word_survives_or_is_refused():
    for word in range(0x10000):
        op = decode(word)
        assert op is None or encode(op) == word


def test_asar_builds_the_same_words(tmp_path):
    words = sorted({w for w in range(0x10000) if (op := decode(w)) and (w & 0xFF) in (0, 1, 5, 0x63, 0x5E, 0xFF)})
    lines = ["lorom", *macro_lines(), "org $008000", "cx4_program:"]
    lines += [format_op(decode(w)) for w in words]
    (tmp_path / "main.asm").write_text("\n".join(lines) + "\n")
    data = assemble(tmp_path / "main.asm")
    start = snes_to_pc(0x8000)
    assert [int.from_bytes(data[start + 2 * i:start + 2 * i + 2], "little") for i in range(len(words))] == words


def test_labels_become_page_and_offset(tmp_path):
    lines = ["lorom", *macro_lines(), "org $008000", "cx4_program:", "%cx_page(cx_page(there))", "%cx_jump_far(cx_offset(there))"]
    lines += ["org $008204", "there:", "%cx_stop()"]
    (tmp_path / "main.asm").write_text("\n".join(lines) + "\n")
    assert assemble(tmp_path / "main.asm")[:4] == b"\x01\x7C\x02\x0A"


def test_macro_names_are_unique():
    assert len(MACROS) == len({m.name for m in MACROS})
