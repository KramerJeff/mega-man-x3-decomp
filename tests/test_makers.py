from tests.helpers import make_rom
from tools.hints import Entry, Hints
from tools.makers import Values, byte_stores, find_makers, format_makers
from tools.trace import trace

LISTS = {"enemies": (0x0D18, 0x40, 15)}


def code_map(code, m8=True, x8=True):
    return trace(make_rom({0x8000: code}), [Entry(0x8000, m8, x8)], Hints())


def values(code, reg="a", at=None, **flags):
    cm = code_map(code, **flags)
    stores = [a for a, i in cm.instrs.items() if i.mnemonic in ("STA", "STX", "STY")]
    return Values(cm).find(at or stores[0], reg)


def test_a_loaded_number_is_found():
    assert values(b"\xA9\x12\x95\x0A\x60") == ({0x12}, set())


def test_both_ways_of_a_branch_are_found():
    assert values(b"\xA9\x12\xD0\x02\xA9\x13\x95\x0A\x60") == ({0x12, 0x13}, set())


def test_a_step_up_is_counted():
    assert values(b"\xA9\x12\x1A\x95\x0A\x60") == ({0x13}, set())


def test_the_number_can_come_from_the_caller():
    assert values(b"\xA9\x21\x20\x06\x80\x60\x95\x0A\x60") == ({0x21}, set())


def test_a_number_from_memory_is_reported_with_its_place():
    assert values(b"\xA5\x10\x95\x0A\x60") == (set(), {0x8000})


def test_a_routine_that_keeps_the_register_is_passed():
    assert values(b"\xA9\x21\x20\x08\x80\x95\x0A\x60\xE6\x10\x60") == ({0x21}, set())


def test_a_routine_that_changes_the_register_is_reported():
    assert values(b"\xA9\x21\x20\x08\x80\x95\x0A\x60\xA5\x10\x60") == (set(), {0x8002})


def test_a_routine_without_a_caller_is_reported():
    assert values(b"\x95\x0A\x60") == (set(), {0x8000})


def test_a_word_gives_its_low_and_high_byte():
    code = b"\xA9\x34\x12\x95\x0A\x60"
    assert values(code, m8=False) == ({0x34}, set())
    assert values(code, "b", m8=False) == ({0x12}, set())


def test_a_byte_load_keeps_the_high_byte():
    assert values(b"\xA9\x05\xEB\xA9\x07\x95\x0A\x60", "b") == ({0x05}, set())


def test_a_number_moved_from_an_index_register_is_found():
    assert values(b"\xA0\x44\x98\x95\x0A\x60") == ({0x44}, set())


def test_stores_to_a_field_are_found_in_every_form():
    code = b"\x95\x0A\x9D\x0A\x00\x85\x0A\x8D\x22\x0D\x9D\x22\x0D\x8D\x23\x0D\x9E\x0A\x00\x60"
    found = byte_stores(code_map(code), 0x0A, LISTS)
    assert [(at, reg) for at, reg in found] == [(0x8002, "a"), (0x8005, "a"), (0x8007, "a"), (0x800A, "a"), (0x8010, "0")]


def test_a_word_store_one_byte_before_the_field_writes_its_high_byte():
    code = b"\x9D\x09\x00\x9D\x0A\x00\x60"
    assert list(byte_stores(code_map(code, m8=False), 0x0A, LISTS)) == [(0x8000, "b"), (0x8003, "a")]


def test_the_list_comes_from_the_slot_finder():
    code = b"\x20\x08\x80\xA9\x12\x9D\x0A\x00\xA6\x10\x60"
    found = list(find_makers(code_map(code), {0x8008: "enemies"}, LISTS))
    assert found == [(0x8005, {"enemies"}, {0x12}, set())]


def test_a_store_at_a_fixed_place_names_its_list():
    assert list(find_makers(code_map(b"\xA9\x12\x8D\x22\x0D\x60"), {}, LISTS)) == [(0x8002, {"enemies"}, {0x12}, set())]


def test_the_report_gives_each_type_its_makers_and_the_open_places():
    makers = [(0x8005, {"enemies"}, {0x12}, set()), (0x8010, {"effects"}, set(), {0x800E})]
    names = {0x8000: "make_it", 0x800C: "make_other"}
    assert format_makers(makers, names) == ["effects ?? make_other+4 from make_other+2", "enemies 12 make_it+5"]
