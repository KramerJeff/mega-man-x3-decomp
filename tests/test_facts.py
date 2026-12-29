import pytest

from tests.test_console import console as console, tiny_rom
from tools.facts import Facts, read_facts


def logged(console, tmp_path, code, more=(), frames=1):
    one = console(tiny_rom(bytes.fromhex(code), more), facts=True)
    for _ in range(frames):
        one.frame()
    one.write_facts(tmp_path / "log.txt")
    return read_facts(tmp_path / "log.txt")


def test_logs_registers_of_each_instruction(console, tmp_path):
    facts = logged(console, tmp_path, "18FBC230A20301F47E7EABAB80FE")
    op = facts.ops[0x008004]
    assert (op.m8, op.x8, op.dbs, op.dps) == ({0}, {0}, {0}, {0})
    assert facts.ops[0x008000].m8 == {1}
    last = facts.ops[0x00800C]
    assert last.dbs == {0x7E}
    assert (last.x_min, last.x_max) == (0x0103, 0x0103)


def test_logs_who_reads_rom_but_not_fetches(console, tmp_path):
    facts = logged(console, tmp_path, "AD009080FE")
    assert facts.reads[0x009000] == {0x008000}
    assert 0x008001 not in facts.reads


def test_logs_ram_code_and_its_reads(console, tmp_path):
    program = "18FBC230A9AF008F00207EA990808F02207EA980FE8F04207EE2305C00207E"
    facts = logged(console, tmp_path, program)
    assert 0x7E2000 in facts.ops
    assert facts.reads[0x009000] == {0x7E2000}


def test_logs_indirect_jumps(console, tmp_path):
    facts = logged(console, tmp_path, "A2027C0590", [(0x1007, b"\x00\x81"), (0x100, b"\x80\xFE")])
    assert (0x008002, 0x008100) in facts.jumps


def test_logs_a_return_used_as_a_jump(console, tmp_path):
    facts = logged(console, tmp_path, "F4FF8060", [(0x100, b"\x80\xFE")])
    assert facts.jumps == {(0x008003, 0x008100)}


def test_plain_return_is_not_a_jump(console, tmp_path):
    facts = logged(console, tmp_path, "20008180FE", [(0x100, b"\x60")])
    assert facts.jumps == set()


def test_logs_dma_source_size_and_port(console, tmp_path):
    program = "9C0043A9188D0143A9908D03439C02439C0443A9108D05439C0643A9018D0B4280FE"
    facts = logged(console, tmp_path, program)
    assert facts.dma[0x009000] == {(0x10, 0x18)}


def test_logs_cx4_code_and_data(console, tmp_path):
    start = "A9008D497FA9808D4A7FA9028D4B7F9C4D7F9C4E7F9C4F7F2C5E7F70FB80FE"
    words = bytes.fromhex("6760" "6062" "2E61" "001C" "00FC")
    facts = logged(console, tmp_path, "A9058D827F" + "A9908D817F" + start, [(0x10000, words[2:])])
    assert facts.cx4_code == set(range(0x028000, 0x028008))
    assert facts.cx4_reads == {0x059000}


def test_vector_reads_are_not_data(console, tmp_path):
    program = "58A9818D0042A9018D094280FE"
    facts = logged(console, tmp_path, program, [(0x7FEA, b"\x00\x81"), (0x100, b"\x40")], frames=3)
    assert 0x008100 in facts.ops
    assert 0x00FFEA not in facts.reads


def test_an_interrupt_after_a_jump_is_not_a_jump(console, tmp_path):
    program = "18FBA9818D00426C0590"
    more = [(0x1005, b"\x07\x80"), (0x7FEA, b"\x00\x81"), (0x100, b"\x40")]
    facts = logged(console, tmp_path, program, more, frames=5)
    assert 0x008100 in facts.ops
    assert facts.jumps == {(0x008007, 0x008007)}


def test_merge():
    first, second = Facts(), Facts()
    first.reads[1] = {2}
    second.reads[1] = {3}
    second.cx4_code.add(5)
    second.jumps.add((1, 2))
    first.add(second)
    assert first.reads == {1: {2, 3}}
    assert (first.cx4_code, first.jumps) == ({5}, {(1, 2)})


@pytest.mark.real_rom
def test_boot_code_is_logged(console, rom, tmp_path):
    one = console(rom, facts=True)
    for _ in range(120):
        one.frame()
    one.write_facts(tmp_path / "log.txt")
    facts = read_facts(tmp_path / "log.txt")
    assert 0x00D8BF in facts.ops
    assert any(address >= 0x7E2000 for address in facts.ops)


def test_joined_logs_merge(tmp_path):
    path = tmp_path / "log.txt"
    path.write_text("op 008000 0 1 00 0000 0001 0002 0003 0004\nop 008000 1 1 7E 0000 0000 0001 0005 0006\n")
    op = read_facts(path).ops[0x008000]
    assert (op.m8, op.dbs, op.x_min, op.x_max, op.y_min, op.y_max) == ({0, 1}, {0, 0x7E}, 0, 2, 3, 6)
