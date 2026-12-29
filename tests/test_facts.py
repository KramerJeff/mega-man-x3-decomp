import pytest

from tools.facts import Facts, Pointer, read_facts, read_pointers

LOG = """op 008000 1 1 0;80 0 2 4 1 3
op 008000 0 1 7E 0 0 9 1 1
read 018000 3 80
dma 068000 32 2118
jump 008010 009000
ptr word 018000 018001 - 008020 009000
cx4code 028000 2
cx4read 02A000 1
"""


@pytest.fixture
def log(tmp_path):
    path = tmp_path / "log.txt"
    path.write_text(LOG)
    return path


def test_two_lines_for_one_instruction_are_joined(log):
    op = read_facts(log).ops[0x008000]
    assert (op.m8, op.x8, op.dbs, op.dps) == ({0, 1}, {1}, {0, 0x80, 0x7E}, {0})
    assert (op.x_min, op.x_max, op.y_min, op.y_max) == (0, 9, 1, 3)


def test_the_other_lines_are_read(log):
    facts = read_facts(log)
    assert facts.reads == {0x018000: {0x80}, 0x018001: {0x80}, 0x018002: {0x80}}
    assert facts.dma == {0x068000: {(32, 0x2118)}}
    assert facts.jumps == {(0x008010, 0x009000)}
    assert (facts.cx4_code, facts.cx4_reads) == ({0x028000, 0x028001}, {0x02A000})


def test_pointers_alone_can_be_read(log):
    pointer = Pointer("word", (0x018000,), (0x018001,), (), 0x008020, 0x009000)
    assert read_pointers(log) == {pointer}
    assert read_facts(log).pointers == {pointer}


def test_an_unknown_line_is_an_error(tmp_path):
    path = tmp_path / "log.txt"
    path.write_text("other 1\n")
    with pytest.raises(ValueError, match="unknown line"):
        read_facts(path)


def test_logs_add_up(log):
    total = Facts()
    total.add(read_facts(log))
    total.add(read_facts(log))
    assert total.reads == read_facts(log).reads
