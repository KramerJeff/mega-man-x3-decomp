from tests.helpers import assemble, make_rom
from tools.data_names import plan_data_names
from tools.emit import emit
from tools.symbols import Symbols
from tools.trace import Entry, Hints, trace
from tools.hints import DataTable, JumpTable


def test_a_label_takes_the_name_of_the_routine_that_reads_it():
    assert plan_data_names({0x9000}, {}, {0x9000: ["walk"]}, {}, []) == {0x9000: "walk_data"}


def test_the_first_reader_gives_the_name():
    assert plan_data_names({0x9000}, {}, {0x9000: ["walk", "run"]}, {}, []) == {0x9000: "walk_data"}


def test_several_labels_of_one_routine_are_numbered_in_address_order():
    names = plan_data_names({0x9000, 0x9010}, {}, {0x9010: ["walk"], 0x9000: ["walk"]}, {}, [])
    assert names == {0x9000: "walk_data", 0x9010: "walk_data_2"}


def test_a_jump_table_is_called_jumps():
    assert plan_data_names({0x9000}, {}, {}, {0x9000: ["walk"]}, []) == {0x9000: "walk_jumps"}


def test_a_label_reached_from_a_table_takes_the_tables_name_and_place():
    names = plan_data_names({0x9000, 0x9010, 0x9020}, {0x9000: "poses"}, {}, {}, [(0x9000, 0x9010), (0x9002, 0x9020)])
    assert names == {0x9010: "poses_00", 0x9020: "poses_01"}


def test_names_pass_down_through_nested_tables():
    names = plan_data_names({0x9000, 0x9010, 0x9020}, {0x9000: "poses"}, {}, {}, [(0x9000, 0x9010), (0x9010, 0x9020)])
    assert names == {0x9010: "poses_00", 0x9020: "poses_00_00"}


def test_a_reader_beats_a_table():
    names = plan_data_names({0x9000, 0x9010}, {0x9000: "poses"}, {0x9010: ["walk"]}, {}, [(0x9000, 0x9010)])
    assert names == {0x9010: "walk_data"}


def test_a_label_nothing_named_leads_to_gets_no_name():
    assert plan_data_names({0x9000, 0x9010}, {}, {0x9000: [None]}, {}, [(0x9000, 0x9010)]) == {}


def test_a_name_in_use_is_passed_over():
    names = plan_data_names({0x9000}, {}, {0x9000: ["walk"]}, {}, [], {"walk_data"})
    assert names == {0x9000: "walk_data_2"}


def test_a_table_in_another_bank_is_not_the_parent():
    assert plan_data_names({0x18000}, {0x9000: "poses"}, {}, {}, [(0x18010, 0x18000)]) == {}


def test_emit_writes_the_names(tmp_path):
    code = bytes([0xA2, 0x00, 0xBF, 0x10, 0x80, 0x00, 0x7C, 0x20, 0x80])
    rom = make_rom({0x8000: code, 0x8010: b"\x01\x02", 0x8020: b"\x30\x80", 0x8030: b"\x60"})
    hints = Hints(jump_tables=[JumpTable(0x8006, 0x8020, 1, 0)])
    cm = trace(rom, [Entry(0x8000, True, True)], hints)
    emit(rom, cm, Symbols(rom={0x8000: "walk", 0x8030: "walk_end"}), tmp_path, routines={0x8000, 0x8030})
    text = (tmp_path / "bank_00.asm").read_text().splitlines()
    assert "walk_data:" in text
    assert "lda.l walk_data,x" in text
    assert "walk_jumps:" in text
    assert "jmp.w (walk_jumps,x)" in text
    assert assemble(tmp_path / "main.asm") == rom


def test_emit_leaves_data_of_unnamed_routines_alone(tmp_path):
    rom = make_rom({0x8000: bytes([0xAF, 0x10, 0x80, 0x00, 0x60])})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    emit(rom, cm, Symbols(), tmp_path, routines={0x8000})
    assert "data_008010:" in (tmp_path / "bank_00.asm").read_text()


def test_a_table_is_called_after_the_field_its_values_go_to():
    names = plan_data_names({0x9000, 0x9010}, {}, {0x9000: ["walk"], 0x9010: ["walk"]}, {}, [], words={0x9000: "x_speed"})
    assert names == {0x9000: "walk_x_speed", 0x9010: "walk_data"}


def test_emit_finds_the_field_a_value_goes_to(tmp_path):
    code = bytes([0xBF, 0x20, 0x80, 0x00, 0x0A, 0x8F, 0x34, 0x12, 0x7E, 0xBF, 0x30, 0x80, 0x00, 0x18, 0x8F, 0x34, 0x12, 0x7E, 0x60])
    rom = make_rom({0x8000: code, 0x8020: b"\x01", 0x8030: b"\x02"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    emit(rom, cm, Symbols(rom={0x8000: "walk"}, ram={0x7E1234: "wram_player_speed"}), tmp_path, routines={0x8000})
    text = (tmp_path / "bank_00.asm").read_text().splitlines()
    assert "lda.l walk_player_speed,x" in text
    assert "lda.l walk_data,x" in text


def test_a_later_part_of_a_table_is_numbered_from_its_first_part():
    names = plan_data_names(
        {0x9000, 0x9005, 0x900A, 0xA000}, {0x9000: "packed"}, {}, {}, [(0x900A, 0xA000)], parts={0x9005, 0x900A}
    )
    assert names == {0x9005: "packed_part_1", 0x900A: "packed_part_2", 0xA000: "packed_part_2_00"}


def test_a_part_with_nothing_named_before_it_in_its_bank_stays_unnamed():
    assert plan_data_names({0x18005}, {0x9000: "packed"}, {}, {}, [], parts={0x18005}) == {}


def test_emit_labels_a_named_place_that_nothing_reads(tmp_path):
    rom = make_rom({0x8000: b"\x60", 0x8010: b"\x01\x02"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    emit(rom, cm, Symbols(rom={0x8000: "walk", 0x8010: "spare_room"}), tmp_path, routines={0x8000})
    assert "spare_room:" in (tmp_path / "bank_00.asm").read_text().splitlines()
    assert assemble(tmp_path / "main.asm") == rom
