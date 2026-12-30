import re

import pytest

from tests.test_console import tiny_rom
from tools.port import PORT, Routine, build_port, find_ported, generate, return_kinds, run_checks
from tools.hints import Hints
from tools.trace import Entry, trace

START = bytes([0x18, 0xFB, 0xC2, 0x30, 0xA2, 0xFF, 0x1F, 0x9A, 0xE2, 0x30])
LOOP = bytes([0x20, 0x00, 0x81, 0x22, 0x10, 0x81, 0x00, 0x80, 0xF7])
COUNT = bytes([0xA5, 0x40, 0x18, 0x69, 0x01, 0x85, 0x40, 0x60])
TWICE = bytes([0x20, 0x00, 0x81, 0x20, 0x00, 0x81, 0xA9, 0x05, 0x8D, 0x21, 0x21, 0x6B])
ROM = tiny_rom(START + LOOP, [(0x100, COUNT), (0x110, TWICE)])
ROUTINES = [Routine("count_up", 0x008100, True, True, None, "rts"), Routine("count_twice", 0x008110, True, True, None, "rtl")]
NAMES = {"WRAM_COUNTER": 0x40}
GOOD_COUNT = "ROUTINE(count_up) { set_ram8(g, WRAM_COUNTER, (uint8_t)(ram8(g, WRAM_COUNTER) + 1u)); }\n"
BAD_COUNT = "ROUTINE(count_up) { set_ram8(g, WRAM_COUNTER, (uint8_t)(ram8(g, WRAM_COUNTER) + 2u)); }\n"
GOOD_TWICE = "ROUTINE(count_twice) { count_up(g); count_up(g); reg_write8(g, 0x2121u, 5u); }\n"


def check(tmp_path, source, frames=2, routines=ROUTINES):
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\n' + source)
    library = build_port(tmp_path / "out", folder, routines, NAMES)
    return {r.name: r for r in run_checks(library, ROM, [(0, ())] * frames)}


def test_a_right_routine_passes(tmp_path):
    found = check(tmp_path, GOOD_COUNT)
    assert found["count_up"].same > 5
    assert found["count_up"].different == 0


def test_a_wrong_routine_fails_and_says_where(tmp_path):
    found = check(tmp_path, BAD_COUNT)
    assert found["count_up"].different > 0
    assert "7E0040" in found["count_up"].message


def test_a_routine_not_in_c_runs_from_the_rom(tmp_path):
    found = check(tmp_path, GOOD_TWICE)
    assert list(found) == ["count_twice"]
    assert found["count_twice"].same > 5
    assert found["count_twice"].different == 0


def test_a_missing_hardware_write_is_seen(tmp_path):
    found = check(tmp_path, "ROUTINE(count_twice) { count_up(g); count_up(g); }\n")
    assert found["count_twice"].different > 0
    assert "colour address" in found["count_twice"].message


def test_a_declared_return_value_is_compared(tmp_path):
    good = "ROUTINE_RETURNS(count_up, OUT_A) { g->a = (uint16_t)((g->a & 0xFF00u) | (uint8_t)(ram8(g, 0x40u) + 1u)); set_ram8(g, 0x40u, (uint8_t)g->a); }\n"
    assert check(tmp_path, good)["count_up"].different == 0


def test_a_wrong_return_value_fails(tmp_path):
    bad = "ROUTINE_RETURNS(count_up, OUT_A) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); }\n"
    found = check(tmp_path, bad)["count_up"]
    assert found.different > 0
    assert "A is" in found.message


def test_the_low_half_of_a_is_ignored_when_only_the_high_half_is_read(tmp_path):
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", frozenset({"OUT_A_HIGH"})), ROUTINES[1]]
    code = "ROUTINE(count_up) {{ g->a = (uint16_t)(g->a {0}); set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); }}\n"
    assert check(tmp_path, code.format("^ 0x55u"), routines=routines)["count_up"].different == 0
    assert check(tmp_path / "high", code.format("^ 0x5500u"), routines=routines)["count_up"].different > 0


def test_the_checks_do_not_change_the_game(tmp_path):
    from tools.console import Console

    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\n' + GOOD_COUNT)
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    kept = []
    run_checks(library, ROM, [(0, ())] * 3, kept=kept)
    console = Console(ROM)
    for _ in range(3):
        console.frame(0, False)
    assert kept[0] == bytes(console.ram)
    console.close()


def test_ported_routines_are_found_in_the_source(tmp_path):
    (tmp_path / "deep").mkdir()
    (tmp_path / "deep" / "a.c").write_text("ROUTINE(one)\n{\n}\nstatic void two(Game *g) {}\nROUTINE_RETURNS(three, OUT_A | OUT_CARRY) {\n}\n")
    assert find_ported(tmp_path) == {"one": "0", "three": "OUT_A | OUT_CARRY"}


def test_a_routine_written_twice_is_refused(tmp_path):
    (tmp_path / "a.c").write_text("ROUTINE(one) {}\n")
    (tmp_path / "b.c").write_text("ROUTINE(one) {}\n")
    with pytest.raises(ValueError, match="one"):
        find_ported(tmp_path)


def test_return_kinds_follow_jumps():
    code = bytes([0x20, 0x10, 0x80, 0x22, 0x20, 0x80, 0x00, 0x60])
    from tests.helpers import make_rom

    rom = make_rom({0x8000: code, 0x8010: b"\x4C\x30\x80", 0x8020: b"\x6B", 0x8030: b"\x60"})
    cm = trace(rom, [Entry(0x8000, True, True)], Hints())
    assert return_kinds(cm, {0x8000, 0x8010, 0x8020}) == {0x8000: "rts", 0x8010: "rts", 0x8020: "rtl"}


def test_analysis_outputs_are_enforced_on_top_of_declared_ones(tmp_path):
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); }\n')
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", frozenset({"OUT_A8"})), ROUTINES[1]]
    library = build_port(tmp_path / "out", folder, routines, NAMES)
    found = run_checks(library, ROM, [(0, ())] * 2)[0]
    assert found.different > 0
    assert "A is" in found.message


def test_random_states_reach_a_branch_the_game_did_not_take(tmp_path):
    branchy = bytes([0xA5, 0x41, 0xF0, 0x04, 0xA9, 0x07, 0x85, 0x42, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, branchy), (0x110, TWICE)])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    code = {0x8100, 0x8102, 0x8104, 0x8106, 0x8108}
    assert run_checks(library, rom, [(0, ())] * 2)[0].different == 0
    found = run_checks(library, rom, [(0, ())] * 2, tries=40, code=code)[0]
    assert found.different > 0
    assert "7E0042" in found.message


def test_a_random_state_that_leaves_the_known_code_is_not_counted(tmp_path):
    wild = bytes([0xA5, 0x41, 0xF0, 0x02, 0x80, 0x10, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, wild), (0x110, TWICE), (0x116, bytes([0xE6, 0x50, 0x60]))])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    found = run_checks(library, rom, [(0, ())] * 2, tries=40, code={0x8100, 0x8102, 0x8104, 0x8106})[0]
    assert found.different == 0
    assert found.outside > 0


def test_some_random_states_have_every_object_slot_taken(tmp_path):
    scan = bytes([0xAD, 0x18, 0x0D, 0xF0, 0x08, 0xAD, 0x98, 0x10, 0xF0, 0x03, 0xE6, 0x42, 0x60, 0x60])
    rom = tiny_rom(START + LOOP, [(0x100, scan), (0x110, TWICE)])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    code = {0x8100, 0x8103, 0x8105, 0x8108, 0x810A, 0x810C, 0x810D}
    assert run_checks(library, rom, [(0, ())] * 2, tries=60, code=code)[0].different > 0


PAUSE = bytes([0xE6, 0x50, 0xA9, 0x33, 0x60])
JOB = bytes([0xA9, 0x01, 0x85, 0x40, 0x20, 0x30, 0x81, 0xA5, 0x50, 0x85, 0x41, 0x60])
FOREVER = bytes([0xE6, 0x40, 0x20, 0x30, 0x81, 0x80, 0xF9])
TASK_ROUTINES = [
    Routine("job", 0x008100, True, True, None, "rts", task="may_wait"),
    Routine("pause", 0x008130, True, True, None, "rts", task="waits"),
]
JOB_LOOP = bytes([0x20, 0x00, 0x81, 0x80, 0xFB])


def check_job(tmp_path, code, source):
    rom = tiny_rom(START + JOB_LOOP, [(0x100, code), (0x130, PAUSE)])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\n' + source)
    library = build_port(tmp_path / "out", folder, TASK_ROUTINES, NAMES)
    return run_checks(library, rom, [(0, ())] * 2)[0]


def test_a_routine_that_waits_is_checked_before_and_after_each_wait(tmp_path):
    found = check_job(tmp_path, JOB, "ROUTINE(job) { set_ram8(g, 0x40u, 1u); pause(g); set_ram8(g, 0x41u, ram8(g, 0x50u)); }\n")
    assert found.same > 5
    assert found.different == 0


def test_a_mistake_before_a_wait_is_seen(tmp_path):
    found = check_job(tmp_path, JOB, "ROUTINE(job) { pause(g); set_ram8(g, 0x41u, ram8(g, 0x50u)); }\n")
    assert found.different > 0
    assert "at wait 1" in found.message


def test_a_missing_wait_is_seen(tmp_path):
    found = check_job(tmp_path, JOB, "ROUTINE(job) { set_ram8(g, 0x40u, 1u); set_ram8(g, 0x41u, 2u); }\n")
    assert found.different > 0
    assert "waited 0 times not 1" in found.message


def test_an_endless_task_is_checked_for_some_waits(tmp_path):
    found = check_job(tmp_path, FOREVER, "ROUTINE(job) { for (;;) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); pause(g); } }\n")
    assert found.same > 0
    assert found.different == 0


def test_a_mistake_in_an_endless_task_is_seen(tmp_path):
    found = check_job(tmp_path, FOREVER, "ROUTINE(job) { for (;;) { set_ram8(g, 0x40u, 7u); pause(g); } }\n")
    assert found.different > 0


def test_many_short_runs_of_one_routine_are_not_a_hang(tmp_path, monkeypatch):
    from tools import port

    stopped = []
    monkeypatch.setattr(port, "HANG_SECONDS", 0.6)
    monkeypatch.setattr(port.os, "_exit", stopped.append)
    found = check_job(tmp_path, FOREVER, "ROUTINE(job) { for (;;) { set_ram8(g, 0x40u, (uint8_t)(ram8(g, 0x40u) + 1u)); pause(g); } }\n")
    assert found.different == 0
    assert stopped == []


def test_a_random_state_that_jumps_past_a_table_is_not_counted(tmp_path):
    table = bytes([0xA6, 0x41, 0x7C, 0x00, 0x82])
    rom = tiny_rom(START + LOOP, [(0x100, table), (0x110, TWICE), (0x200, b"\x30\x81" + b"\x40\x81" * 128), (0x130, b"\x60"), (0x140, bytes([0xE6, 0x50, 0x60]))])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { (void)g; }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    code = {0x8100, 0x8102, 0x8130, 0x8140, 0x8142}
    found = run_checks(library, rom, [(0, ())] * 2, tries=40, code=code, jumps={0x8102: [0x8130]})[0]
    assert found.different == 0
    assert found.outside > 0


def test_a_borrowed_state_reads_work_ram(tmp_path):
    read = bytes([0xAD, 0x41, 0x00, 0x8D, 0x42, 0x00, 0x60])
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0xA9, 0x7F, 0x48, 0xAB, 0xE6, 0x41, 0xEE, 0x41, 0x00, 0x80, 0xF9])
    rom = tiny_rom(START + loop, [(0x100, read), (0x110, TWICE)])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\nROUTINE(count_up) { set_ram8(g, 0x42u, ram8(g, 0x41u)); }\n')
    library = build_port(tmp_path / "out", folder, ROUTINES, NAMES)
    found = run_checks(library, rom, [(0, ())] * 4, tries=20, code={0x8100, 0x8103, 0x8106})[0]
    assert found.same > 0
    assert found.different == 0


def check_one(tmp_path, routine, source, start=START + LOOP, routines=ROUTINES, more=(), frames=2, **options):
    rom = tiny_rom(start, [(0x100, routine), (0x110, TWICE), *more])
    folder = tmp_path / "src"
    folder.mkdir(parents=True)
    (folder / "game.c").write_text('#include "game.h"\n' + source)
    library = build_port(tmp_path / "out", folder, routines, NAMES)
    return run_checks(library, rom, [(0, ())] * frames, **options)[0]


def test_a_wide_index_reaches_a_rom_routine_entered_both_ways(tmp_path):
    store = bytes([0x08, 0xC2, 0x10, 0x86, 0x44, 0x28, 0x60])
    call = bytes([0xC2, 0x10, 0xA2, 0x34, 0x12, 0x20, 0x30, 0x81, 0xE2, 0x10, 0x60])
    routines = [Routine("caller", 0x008100, True, True, None, "rts"), Routine("store", 0x008130, True, True, None, "rts", wide_index=True)]
    found = check_one(tmp_path, call, "ROUTINE(caller) { g->x = 0x1234u; store(g); }\n", routines=routines, more=[(0x130, store)])
    assert found.same > 0
    assert found.different == 0


def test_a_screen_effect_that_runs_meanwhile_does_not_count(tmp_path):
    effect = bytes([0xA9, 0x40, 0x8D, 0x50, 0x43, 0xA9, 0x00, 0x8D, 0x52, 0x43, 0xA9, 0x82, 0x8D, 0x53, 0x43, 0x9C, 0x54, 0x43, 0xA9, 0x20, 0x8D, 0x0C, 0x42])
    slow = bytes([0xA2, 0x00, 0xCA, 0xD0, 0xFD, 0x60])
    more = [(0x200, b"".join(bytes([0x81, i, 0x84]) for i in range(200)))]
    found = check_one(tmp_path, slow, "ROUTINE(count_up) { (void)g; }\n", start=START + effect + LOOP[:3] + bytes([0x80, 0xFB]), more=more, frames=4, limit=2000)
    assert found.same > 0
    assert found.different == 0


def test_a_cx4_started_before_the_routine_has_finished(tmp_path):
    copy = bytes([0xA9, 0x00, 0x8D, 0x40, 0x7F, 0xA9, 0x80, 0x8D, 0x41, 0x7F, 0x9C, 0x42, 0x7F, 0xA9, 0x00, 0x8D, 0x43, 0x7F, 0xA9, 0x02, 0x8D, 0x44, 0x7F])
    start = bytes([0x9C, 0x45, 0x7F, 0xA9, 0x60, 0x8D, 0x46, 0x7F, 0x9C, 0x47, 0x7F])
    ask = bytes([0xA2, 0x00, 0xCA, 0xD0, 0xFD, 0xAD, 0x5E, 0x7F, 0x29, 0x40, 0x85, 0x44, 0x60])
    found = check_one(tmp_path, ask, "ROUTINE(count_up) { set_ram8(g, 0x44u, reg_read8(g, 0x7F5Eu) & 0x40u); }\n", start=START + copy + start + LOOP[:3] + bytes([0x80, 0xF0]), frames=1, limit=2)
    assert found.same > 0
    assert found.different == 0


WILD = bytes([0xA6, 0x41, 0xBD, 0x00, 0x00, 0x8D, 0x44, 0x00, 0x60])
WILD_LOOP = bytes([0xC2, 0x10, 0x20, 0x00, 0x81, 0x80, 0xFB])
WILD_ROUTINES = [Routine("follow", 0x008100, True, False, None, "rts")]
WILD_CODE = {0x8100, 0x8102, 0x8105, 0x8108}


def test_a_random_pointer_out_of_work_ram_is_not_counted(tmp_path):
    source = "ROUTINE(follow) { set_ram8(g, 0x44u, ram8(g, ram16(g, 0x41u))); }\n"
    found = check_one(tmp_path, WILD, source, start=START + WILD_LOOP, routines=WILD_ROUTINES, tries=60, code=WILD_CODE, more=[(0x200, b"\x55" * 0x7D00)])
    assert found.different == 0
    assert found.outside > 0


def test_a_random_pointer_into_rom_counts_where_the_game_reads_rom(tmp_path):
    source = "ROUTINE(follow) { set_ram8(g, 0x44u, ram8(g, ram16(g, 0x41u))); }\n"
    found = check_one(tmp_path, WILD, source, start=START + WILD_LOOP, routines=WILD_ROUTINES, tries=60, code=WILD_CODE, more=[(0x200, b"\x55" * 0x7D00)], reads_rom={0x8102})
    assert found.different > 0


def test_random_states_leave_code_in_ram_alone(tmp_path):
    setup = bytes([0xC2, 0x30, 0xA2, 0xFF, 0x01, 0x9A, 0xE2, 0x30, 0xA9, 0xE6, 0x8F, 0x00, 0x20, 0x7E, 0xA9, 0x44, 0x8F, 0x01, 0x20, 0x7E, 0xA9, 0x6B, 0x8F, 0x02, 0x20, 0x7E])
    found = check_one(tmp_path, bytes([0x22, 0x00, 0x20, 0x7E, 0x60]), "ROUTINE(count_up) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); }\n", start=START + setup + LOOP[:3] + bytes([0x80, 0xFB]), tries=60, code={0x8100, 0x8104})
    assert found.same > 60
    assert found.different == 0


def test_c_code_finds_the_cx4_done(tmp_path):
    copy = [0xA9, 0x00, 0x8D, 0x40, 0x7F, 0xA9, 0x80, 0x8D, 0x41, 0x7F, 0x9C, 0x42, 0x7F, 0xA9, 0x00, 0x8D, 0x43, 0x7F, 0xA9, 0x02, 0x8D, 0x44, 0x7F, 0x9C, 0x45, 0x7F, 0xA9, 0x60, 0x8D, 0x46, 0x7F, 0x9C, 0x47, 0x7F]
    ask = bytes([*copy, 0xA2, 0x00, 0xCA, 0xD0, 0xFD, 0xAD, 0x5E, 0x7F, 0x29, 0x40, 0x85, 0x44, 0x60])
    writes = "".join(f"reg_write8(g, 0x{at:X}u, 0x{value:X}u); " for at, value in ((0x7F40, 0), (0x7F41, 0x80), (0x7F42, 0), (0x7F43, 0), (0x7F44, 2), (0x7F45, 0), (0x7F46, 0x60), (0x7F47, 0)))
    routines = [Routine("ask", 0x008200, True, True, None, "rts")]
    found = check_one(tmp_path, b"\x60", f"ROUTINE(ask) {{ {writes} set_ram8(g, 0x44u, reg_read8(g, 0x7F5Eu) & 0x40u); }}\n", start=START + bytes([0x20, 0x00, 0x82, 0x80, 0xFB]), routines=routines, more=[(0x200, ask)])
    assert found.same > 0
    assert found.different == 0


def test_a_random_pointer_into_empty_space_is_not_counted(tmp_path):
    read = bytes([0xB2, 0x41, 0x8D, 0x44, 0x00, 0x60])
    found = check_one(tmp_path, read, "ROUTINE(count_up) { set_ram8(g, 0x44u, ram8(g, ram16(g, 0x41u))); }\n", start=START + LOOP[:3] + bytes([0x80, 0xFB]), tries=60, code={0x8100, 0x8102, 0x8105}, reads_rom={0x8100}, frames=1)
    assert found.outside > 0


def test_a_random_index_past_the_end_of_a_table_is_not_counted(tmp_path):
    read = bytes([0xA6, 0x41, 0xBD, 0x00, 0x82, 0x85, 0x44, 0x60])
    source = "ROUTINE(count_up) { uint8_t i = ram8(g, 0x41u); set_ram8(g, 0x44u, i < 8u ? 0x55u : 0u); }\n"
    options = dict(start=START + LOOP[:3] + bytes([0x80, 0xFB]), more=[(0x200, b"\x55" * 0x200)], tries=60, code={0x8100, 0x8102, 0x8105, 0x8107})
    assert check_one(tmp_path / "a", read, source, **options).different > 0
    found = check_one(tmp_path / "b", read, source, ends={0x8102: 0x8208}, **options)
    assert found.different == 0
    assert found.outside > 0


def test_a_jump_index_past_its_table_is_not_counted_even_if_it_lands_well(tmp_path):
    table = bytes([0xA6, 0x41, 0x7C, 0x00, 0x82])
    more = [(0x200, b"\x30\x81" + b"\x40\x81" * 128), (0x130, b"\x60"), (0x140, bytes([0xE6, 0x50, 0x60]))]
    code = {0x8100, 0x8102, 0x8130, 0x8140, 0x8142}
    found = check_one(tmp_path, table, "ROUTINE(count_up) { if (ram8(g, 0x41u) == 2u) { set_ram8(g, 0x50u, (uint8_t)(ram8(g, 0x50u) + 1u)); } }\n", more=more, tries=60, code=code, jumps={0x8102: [0x8130, 0x8140]}, ends={0x8102: 0x8204})
    assert found.different == 0
    assert found.outside > 0


def test_a_random_pointer_into_scratch_is_not_counted(tmp_path):
    source = "ROUTINE(follow) { uint16_t at = ram16(g, 0x41u); set_ram8(g, 0x44u, at != 0u && at < 0x20u ? 9u : mem8(g, at)); }\n"
    found = check_one(tmp_path, WILD, source, start=START + WILD_LOOP, routines=WILD_ROUTINES, tries=200, code=WILD_CODE, reads_rom={0x8102})
    assert found.same > 60
    assert found.different == 0


RAM_LOOP = b"".join(bytes([0xA9, value, 0x8F, 0x00 + i, 0x20, 0x7E]) for i, value in enumerate([0xE6, 0x44, 0x20, 0x06, 0x20, 0x6B, 0xE6, 0x45, 0x60]))
RAM_ROUTINES = [Routine("outer", 0x008200, True, True, None, "rtl"), Routine("inner", 0x008206, True, True, None, "rts")]


def test_a_routine_that_runs_from_ram_is_found(tmp_path):
    block = bytes([0xE6, 0x44, 0x20, 0x06, 0x20, 0x6B, 0xE6, 0x45, 0x60])
    source = "ROUTINE(outer) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); inner(g); }\n"
    found = check_one(tmp_path, b"\x60", source, start=START + RAM_LOOP + bytes([0x22, 0x00, 0x20, 0x7E, 0x80, 0xFA]), routines=RAM_ROUTINES, more=[(0x200, block)], ram_code=[(0x008200, 0x7E2000, 9)], tries=20, code={0x8200, 0x8202, 0x8205, 0x8206, 0x8208})
    assert found.same >= 60
    assert found.different == 0


def test_a_routine_that_ends_an_interrupt_is_checked(tmp_path):
    handler = bytes([0xE6, 0x44, 0x40])
    loop = bytes([0x4B, 0xF4, 0x12, 0x80, 0x08, 0x4C, 0x00, 0x81, 0x80, 0xF6])
    found = check_one(tmp_path, handler, "ROUTINE(count_up) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); }\n", start=START + loop)
    assert found.same > 5
    assert found.different == 0


def test_the_cx4_registers_are_compared(tmp_path):
    write = bytes([0xEE, 0x80, 0x7F, 0xA9, 0x07, 0x8D, 0x81, 0x7F, 0x60])
    found = check_one(tmp_path, write, "ROUTINE(count_up) { reg_write8(g, 0x7F80u, (uint8_t)(reg_read8(g, 0x7F80u) + 1u)); }\n", start=START + LOOP[:3] + bytes([0x80, 0xFB]))
    assert found.different > 0
    assert "Cx4 register" in found.message


def test_a_forgotten_data_bank_is_seen(tmp_path):
    found = check_one(tmp_path, bytes([0xA9, 0x18, 0x48, 0xAB, 0x60]), "ROUTINE(count_up) { (void)g; }\n")
    assert found.different > 0
    assert "data bank is" in found.message


def test_a_changed_data_bank_can_be_right(tmp_path):
    found = check_one(tmp_path, bytes([0xA9, 0x18, 0x48, 0xAB, 0x60]), "ROUTINE(count_up) { g->db = 0x18u; }\n")
    assert found.same > 0
    assert found.different == 0


def test_a_wrong_data_bank_at_a_wait_is_seen(tmp_path):
    found = check_job(tmp_path, JOB, "ROUTINE(job) { set_ram8(g, 0x40u, 1u); g->db = 0x18u; pause(g); set_ram8(g, 0x41u, ram8(g, 0x50u)); }\n")
    assert found.different > 0
    assert "at wait 1" in found.message


def test_a_right_data_bank_at_a_wait_is_right(tmp_path):
    code = bytes([0xA9, 0x18, 0x48, 0xAB]) + JOB
    source = "ROUTINE(job) { g->db = 0x18u; set_ram8(g, 0x40u, 1u); pause(g); set_ram8(g, 0x41u, ram8(g, 0x50u)); }\n"
    found = check_job(tmp_path, code, source)
    assert found.same > 0
    assert found.different == 0, found.message


def test_a_borrowed_state_uses_a_page_of_the_routine(tmp_path):
    seen = {}
    for name, pages in (("a", (0x0300, 0x0340)), ("b", ())):
        routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=pages), ROUTINES[1]]
        loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0x80, 0xFE])
        source = "ROUTINE(count_up) { if (g->dp == 0x200u) { return; } set_obj8(g, 0x40u, (uint8_t)(obj8(g, 0x40u) + 1u)); }\n"
        seen[name] = check_one(tmp_path / name, COUNT, source, start=START + loop, routines=routines, tries=20, code={0x8100, 0x8102, 0x8103, 0x8105, 0x8107}, frames=4)
    assert seen["a"].same > 0 and seen["a"].different == 0
    assert seen["b"].different > 0


def test_a_random_pointer_into_the_stack_of_the_routine_is_not_counted(tmp_path):
    source = "ROUTINE(follow) { uint16_t at = ram16(g, 0x41u); set_ram8(g, 0x44u, at > 0x1F80u && at <= 0x1FFDu ? 9u : mem8(g, at)); }\n"
    start = START + bytes([0xC2, 0x10, 0xA2, 0xFE, 0x1F, 0x86, 0x41, 0x20, 0x00, 0x81, 0x80, 0xFB])
    found = check_one(tmp_path, WILD, source, start=start, routines=WILD_ROUTINES, tries=200, code=WILD_CODE, reads_rom={0x8102})
    assert found.outside > 0
    assert found.different == 0


def test_a_random_page_in_the_stack_of_the_routine_is_not_counted(tmp_path):
    follow = bytes([0x0B, 0xD4, 0x41, 0x2B, 0xA5, 0x05, 0x2B, 0x8D, 0x44, 0x00, 0x60])
    source = "ROUTINE(count_up) { uint16_t at = ram16(g, 0x41u); set_ram8(g, 0x44u, at >= 0x1F80u && at <= 0x1FF8u ? 9u : at >= 0x2000u ? 5u : ram8(g, (uint16_t)(at + 5u))); }\n"
    start = START + bytes([0xC2, 0x10, 0xA2, 0xFA, 0x1F, 0x86, 0x41, 0xE2, 0x10, 0x20, 0x00, 0x81, 0x80, 0xFB])
    code = {0x8100, 0x8101, 0x8103, 0x8104, 0x8106, 0x8107, 0x810A}
    found = check_one(tmp_path, follow, source, start=start, tries=200, code=code)
    assert found.outside > 0
    assert found.different == 0


def test_an_index_is_compared_at_the_width_it_came_back_with(tmp_path):
    load = bytes([0xE2, 0x10, 0xA0, 0x12, 0x60])
    start = START + bytes([0xC2, 0x10, 0x20, 0x00, 0x81, 0x80, 0xF9])
    routines = [Routine("count_up", 0x008100, True, False, None, "rts"), ROUTINES[1]]
    assert check_one(tmp_path / "a", load, "ROUTINE_RETURNS(count_up, OUT_Y) { g->y = 0x3412u; }\n", start=start, routines=routines).different == 0
    assert check_one(tmp_path / "b", load, "ROUTINE_RETURNS(count_up, OUT_Y) { g->y = 0x3413u; }\n", start=start, routines=routines).different > 0


def test_a_call_with_the_other_accumulator_width_is_not_counted(tmp_path):
    clear = bytes([0x64, 0x42, 0x60])
    loop = bytes([0xA9, 0x07, 0x85, 0x43, 0xC2, 0x20, 0x20, 0x00, 0x81, 0xE2, 0x20, 0x80, 0xF3])
    source = "ROUTINE(count_up) { set_ram8(g, 0x42u, 0u); }\n"
    found = check_one(tmp_path, clear, source, start=START + loop)
    assert found.outside > 0
    assert found.different == 0


def test_a_crash_in_c_names_the_routine(tmp_path):
    with pytest.raises(RuntimeError, match="count_up crashed in C"):
        check(tmp_path, "ROUTINE(count_up) { volatile uint8_t *nowhere = (volatile uint8_t *)(uintptr_t)(g->dp + 8u); *nowhere = 1u; }\n")


def test_a_random_state_that_runs_out_of_stack_is_not_counted(tmp_path):
    deep = bytes([0xA5, 0x41, 0xF0, 0x03, 0x20, 0x00, 0x81, 0x60])
    start = START + bytes([0xC2, 0x30, 0xA2, 0xFF, 0x01, 0x9A, 0xE2, 0x30]) + bytes([0x64, 0x41]) + LOOP[:3] + bytes([0x80, 0xFB])
    found = check_one(tmp_path, deep, "ROUTINE(count_up) { if (ram8(g, 0x41u) != 0u) { set_ram8(g, 0x44u, 9u); } }\n", start=start, tries=60, code={0x8100, 0x8102, 0x8104, 0x8107})
    assert found.outside > 0
    assert found.different == 0


def test_a_random_long_pointer_into_empty_space_is_not_counted(tmp_path):
    read = bytes([0xA7, 0x41, 0x8D, 0x48, 0x00, 0x60])
    start = START + bytes([0xA9, 0x60, 0x85, 0x41, 0x64, 0x42, 0xA9, 0x7E, 0x85, 0x43]) + LOOP[:3] + bytes([0x80, 0xFB])
    found = check_one(tmp_path, read, "ROUTINE(count_up) { set_ram8(g, 0x48u, mem8(g, ram24(g, 0x41u))); }\n", start=start, tries=200, code={0x8100, 0x8102, 0x8105})
    assert found.outside > 0
    assert found.different == 0


def follow_test(tmp_path, read, wild, pointer, more=(), setup=(), wide=True, **options):
    set_pointer = b"".join(bytes([0xA9, value, 0x85, 0x41 + i]) for i, value in enumerate(pointer))
    start = START + set_pointer + bytes(setup) + (bytes([0xC2, 0x10]) if wide else b"") + LOOP[:3] + bytes([0x80, 0xFB])
    source = f"ROUTINE(follow) {{ uint16_t at = ram16(g, 0x41u); set_ram8(g, 0x48u, ({wild}) ? 9u : mem8(g, {options.pop('address')})); }}\n"
    code = set(range(0x8100, 0x8100 + len(read)))
    routines = WILD_ROUTINES if wide else [Routine("follow", 0x008100, True, True, None, "rts")]
    found = check_one(tmp_path, bytes(read), source, start=start, routines=routines, more=more, tries=300, code=code, **options)
    assert found.same > 0
    assert found.outside > 0
    assert found.different == 0, found.message


STORE = [0x8F, 0x48, 0x00, 0x00, 0x60]


def test_a_random_null_object_is_not_counted(tmp_path):
    follow_test(tmp_path, [0xA6, 0x41, 0xBD, 0x05, 0x00, *STORE], "at == 0u", (0x00, 0x01), address="at + 5u")


def test_a_random_object_on_the_direct_page_must_be_in_work_ram(tmp_path):
    follow_test(tmp_path, [0xA6, 0x41, 0xB5, 0x05, *STORE], "at < 0x1Bu || at >= 0x1FFBu", (0x00, 0x01), address="at + 5u", more=[(0x200, b"\x55" * 0x7D00)])


def test_a_random_pointer_into_page_zero_is_not_counted(tmp_path):
    follow_test(tmp_path / "a", [0xB2, 0x41, *STORE], "at < 0x100u", (0x50, 0x01), address="at", wide=False)
    follow_test(tmp_path / "b", [0xA7, 0x41, *STORE], "at < 0x100u && ((ram8(g, 0x43u) & 0x40u) == 0u || (ram8(g, 0x43u) & 0x7Fu) == 0x7Eu)", (0x50, 0x01, 0x7E), address="ram24(g, 0x41u)", wide=False)
    follow_test(tmp_path / "c", [0xB2, 0x41, *STORE], "at < 0x100u", (0x50, 0x01), address="0x7E0000u | at", wide=False, setup=[0xA9, 0x7E, 0x48, 0xAB])


def test_a_random_index_across_the_end_of_a_bank_is_not_counted(tmp_path):
    follow_test(tmp_path / "a", [0xA6, 0x41, 0xBD, 0x00, 0xF0, *STORE], "at >= 0x1000u", (0x50, 0x0F), address="0x7E0000u + 0xF000u + at", setup=[0xA9, 0x7E, 0x48, 0xAB])
    follow_test(tmp_path / "b", [0xA6, 0x41, 0xBF, 0x00, 0xF0, 0x7F, *STORE], "at >= 0x1000u", (0x50, 0x0F), address="0x7F0000u + 0xF000u + at")
    follow_test(tmp_path / "c", [0xA6, 0x41, 0xBF, 0x00, 0x03, 0x00, *STORE], "at >= 0x1D00u", (0x50, 0x1C), address="0x0300u + at")
    follow_test(tmp_path / "d", [0xA6, 0x41, 0xBF, 0x00, 0xF0, 0x7E, *STORE], "at >= 0x1000u", (0x50, 0x0F), address="0x7E0000u + 0xF000u + at")


def test_a_random_long_pointer_that_writes_to_rom_is_not_counted(tmp_path):
    setup = [value for i, byte in enumerate((0x50, 0x31, 0x7E)) for value in (0xA9, byte, 0x85, 0x41 + i)]
    write = bytes([0xA9, 0x07, 0x87, 0x41, 0x60])
    routines = [Routine("follow", 0x008100, True, True, None, "rts")]
    found = check_one(tmp_path, write, "ROUTINE(follow) { set_a8(g, 7u); uint32_t at = ram24(g, 0x41u); if ((at & 0x400000u) != 0u) { set_ram8(g, at, 7u); } else if ((at & 0xFFFFu) < 0x2000u) { set_ram8(g, at & 0x1FFFu, 7u); } else { reg_write8(g, at & 0xFFFFu, 7u); } }\n", start=START + bytes(setup) + LOOP[:3] + bytes([0x80, 0xFB]), routines=routines, tries=300, code=set(range(0x8100, 0x8105)))
    assert found.same > 0
    assert found.outside < found.tried // 2
    assert found.outside > 0
    assert found.different == 0, found.message


LONG_LOOP = bytes([0x20, 0x00, 0x82, 0x80, 0xFB])
LONG_ROUTINES = [Routine("long_one", 0x008200, True, True, None, "rts")]
DMA_COPY = [0x9C, 0x21, 0x21, 0x9C, 0x00, 0x43, 0xA9, 0x22, 0x8D, 0x01, 0x43, 0xA5, 0x41, 0x8D, 0x02, 0x43, 0xA5, 0x42, 0x8D, 0x03, 0x43, 0x9C, 0x04, 0x43, 0xA9, 0x02, 0x8D, 0x05, 0x43, 0x9C, 0x06, 0x43, 0xA9, 0x01, 0x8D, 0x0B, 0x42, 0x60]


def test_a_random_copy_out_of_scratch_is_not_counted(tmp_path):
    writes = [("0x2121u", "0u"), ("0x4300u", "0u"), ("0x4301u", "0x22u"), ("0x4302u", "(uint8_t)at"), ("0x4303u", "(uint8_t)(at >> 8)"), ("0x4304u", "0u"), ("0x4305u", "2u"), ("0x4306u", "0u"), ("0x420Bu", "at < 0x20u ? 0u : 1u")]
    body = " ".join(f"reg_write8(g, {port}, {value});" for port, value in writes)
    start = START + bytes([0xA9, 0x10, 0x85, 0x41, 0xA9, 0x01, 0x85, 0x42]) + LONG_LOOP
    found = check_one(tmp_path, b"\x60", f"ROUTINE(long_one) {{ uint16_t at = ram16(g, 0x41u); {body} }}\n", start=start, routines=LONG_ROUTINES, more=[(0x200, bytes(DMA_COPY))], tries=200, code=set(range(0x8200, 0x8230)))
    assert found.same > 0
    assert found.outside > 0
    assert found.different == 0, found.message


def test_sprites_written_across_the_start_of_the_blank_are_not_counted(tmp_path):
    slow = bytes([0x9C, 0x02, 0x21, 0x9C, 0x03, 0x21, 0xA9, 0x07, 0x8D, 0x04, 0x21, 0xA0, 0x10, 0xA2, 0x00, 0xCA, 0xD0, 0xFD, 0x88, 0xD0, 0xF8, 0xA9, 0x09, 0x8D, 0x04, 0x21, 0x8D, 0x04, 0x21, 0x60])
    source = "ROUTINE(long_one) { reg_write8(g, 0x2102u, 0u); reg_write8(g, 0x2103u, 0u); reg_write8(g, 0x2104u, 7u); reg_write8(g, 0x2104u, 9u); reg_write8(g, 0x2104u, 9u); }\n"
    start = START + bytes([0xA9, 0x0F, 0x8D, 0x00, 0x21]) + LONG_LOOP
    found = check_one(tmp_path, b"\x60", source, start=start, routines=LONG_ROUTINES, more=[(0x200, slow)], frames=12, limit=2000)
    assert found.same > 0
    assert found.outside > 0
    assert found.different == 0, found.message


def test_random_states_leave_a_stub_in_low_ram_alone(tmp_path):
    stub = bytes([0xE6, 0x44, 0x60])
    setup = b"".join(bytes([0xA9, value, 0x8D, i, 0x03]) for i, value in enumerate(stub))
    source = "ROUTINE(count_up) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); }\n"
    found = check_one(tmp_path, bytes([0x20, 0x00, 0x03, 0x60]), source, start=START + setup + LOOP[:3] + bytes([0x80, 0xFB]), more=[(0x200, stub)], ram_code=[(0x008200, 0x000300, 3)], tries=100, code={0x8100, 0x8103, 0x8200, 0x8202})
    assert found.same > 60
    assert found.different == 0, found.message


def test_a_routine_that_takes_long_gets_the_time_it_needs(tmp_path):
    slow = bytes([0xA2, 0x80, 0xA0, 0x00, 0x88, 0xD0, 0xFD, 0xCA, 0xD0, 0xF8, 0xE6, 0x44, 0x60])
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x300,)), ROUTINES[1]]
    source = "ROUTINE(count_up) { set_obj8(g, 0x44u, (uint8_t)(obj8(g, 0x44u) + 1u)); }\n"
    found = check_one(tmp_path, slow, source, start=START + loop, routines=routines, tries=12, code=set(range(0x8100, 0x810D)), frames=1)
    assert found.endless > 0
    assert found.same > 0
    assert found.different == 0, found.message


def test_a_borrowed_page_holds_a_live_object(tmp_path):
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0xA9, 0x01, 0x8D, 0x58, 0x0D, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x0D18, 0x0D58, 0x0D98)), ROUTINES[1]]
    source = "ROUTINE(count_up) { if (g->dp != 0x0D58u) { return; } set_obj8(g, 0x40u, (uint8_t)(obj8(g, 0x40u) + 1u)); }\n"
    found = check_one(tmp_path, COUNT, source, start=START + loop, routines=routines, tries=40, code={0x8100, 0x8102, 0x8103, 0x8105, 0x8107}, frames=4)
    assert found.same > 0
    assert found.different == 0, found.message


def test_a_routine_is_tried_without_a_live_object_when_none_comes(tmp_path):
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x0D18,)), ROUTINES[1]]
    source = "ROUTINE(count_up) { set_obj8(g, 0x40u, (uint8_t)(obj8(g, 0x40u) + 1u)); }\n"
    found = check_one(tmp_path, COUNT, source, start=START + loop, routines=routines, tries=12, code={0x8100, 0x8102, 0x8103, 0x8105, 0x8107}, frames=60)
    assert found.same > 0


def test_a_constant_pushed_with_a_wild_index_is_fine(tmp_path):
    push = bytes([0xF4, 0x34, 0x12, 0x68, 0x68, 0xE6, 0x44, 0x60])
    start = START + bytes([0xC2, 0x10, 0xA2, 0x00, 0x60]) + LOOP[:3] + bytes([0x80, 0xFB])
    source = "ROUTINE(follow) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); }\n"
    found = check_one(tmp_path, push, source, start=start, routines=WILD_ROUTINES, tries=40, code=set(range(0x8100, 0x8108)))
    assert found.outside == 0
    assert found.different == 0, found.message


def test_borrowed_states_come_from_many_frames(tmp_path):
    ready = bytes([0xAD, 0x50, 0x00, 0xC9, 0x5A, 0xD0, 0xF9, 0xE6, 0x44, 0x60])
    late = bytes([0xF4, 0x00, 0x02, 0x2B, 0xAD, 0x12, 0x42, 0x10, 0xFB, 0xAD, 0x12, 0x42, 0x30, 0xFB, 0xEE, 0x51, 0x00, 0xAD, 0x51, 0x00, 0xC9, 0x1E, 0xD0, 0xEC, 0xA9, 0x5A, 0x8D, 0x50, 0x00, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x300,)), ROUTINES[1]]
    source = "ROUTINE(count_up) { if (ram8(g, 0x50u) == 0x5Au) { set_obj8(g, 0x44u, (uint8_t)(obj8(g, 0x44u) + 1u)); } }\n"
    found = check_one(tmp_path, ready, source, start=START + late, routines=routines, tries=24, code=set(range(0x8100, 0x810A)), frames=200)
    assert found.same > 0
    assert found.different == 0, found.message


def test_the_return_address_a_routine_drops_is_not_compared(tmp_path):
    drop = bytes([0x68, 0x68, 0xA9, 0x07, 0x48, 0x68, 0xE6, 0x44, 0x60])
    routines = [Routine("drop", 0x008200, True, True, None, "rts")]
    source = "ROUTINE(drop) { set_ram8(g, 0x44u, (uint8_t)(ram8(g, 0x44u) + 1u)); }\n"
    found = check_one(tmp_path, bytes([0x20, 0x00, 0x82, 0x60]), source, start=START + LOOP[:3] + bytes([0x80, 0xFB]), routines=routines, more=[(0x200, drop)])
    assert found.same > 0
    assert found.different == 0, found.message


def test_a_random_page_in_the_hardware_registers_is_not_counted(tmp_path):
    read = [0x0B, 0xD4, 0x41, 0x2B, 0xA5, 0x05, 0x2B, *STORE]
    follow_test(tmp_path, read, "at >= 0x1FFBu || (at < 0x20u && at > 0u)", (0x10, 0x01), address="(uint16_t)(at + 5u)")


def test_a_random_page_between_the_hardware_registers_is_not_counted(tmp_path):
    read = [0x0B, 0xA5, 0x42, 0x29, 0x2A, 0xEB, 0xA9, 0x00, 0x5B, 0xA5, 0x45, 0x2B, 0x85, 0x48, 0x60]
    follow_test(tmp_path, read, "(at & 0x2000u) != 0u", (0x00, 0x01), address="(at & 0x2A00u) | 0x45u", wide=False)


def null_link(tmp_path, answer, tries=3, frames=4):
    read = bytes([0xA2, 0x00, 0x00, 0xBD, 0x05, 0x00, 0x85, 0x48, 0x60])
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, False, None, "rts", pages=(0x300,)), ROUTINES[1]]
    source = f"ROUTINE(count_up) {{ g->x = 0u; set_a8(g, {answer}); set_obj8(g, 0x48u, (uint8_t)g->a); }}\n"
    return check_one(tmp_path, read, source, start=START + loop, routines=routines, tries=tries, code={0x8100, 0x8103, 0x8106, 0x8108}, frames=frames)


def test_a_routine_with_no_clean_state_is_tried_with_empty_links(tmp_path):
    found = null_link(tmp_path, "mem8(g, g->x + 5u)")
    assert found.same > 0
    assert found.tried > 3
    assert found.different == 0, found.message


def test_a_mistake_seen_only_with_empty_links_says_so(tmp_path):
    found = null_link(tmp_path, "0x99u")
    assert found.different > 0
    assert "loose state" in found.message


def test_c_that_waits_for_ever_is_wrong_and_does_not_stop_the_check(tmp_path):
    found = check_one(tmp_path, COUNT, "ROUTINE(count_up) { for (;;) { wait_a_little(g); } }\n", limit=2)
    assert found.different > 0
    assert "never stops waiting" in found.message


def test_a_routine_that_never_returns_is_dropped_early(tmp_path):
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x300,)), ROUTINES[1]]
    found = check_one(tmp_path, bytes([0x80, 0xFE]), "ROUTINE(count_up) { (void)g; }\n", start=START + loop, routines=routines, tries=60, code={0x8100}, frames=2)
    assert 0 < found.endless <= 12


def test_a_borrowed_state_uses_the_usual_data_bank(tmp_path):
    read = bytes([0xAD, 0x00, 0x82, 0x85, 0x48, 0x60])
    loop = bytes([0xF4, 0x00, 0x02, 0x2B, 0xA9, 0x01, 0x48, 0xAB, 0x80, 0xFE])
    routines = [Routine("count_up", 0x008100, True, True, None, "rts", pages=(0x300,)), ROUTINES[1]]
    source = "ROUTINE(count_up) { set_a8(g, g->db); set_obj8(g, 0x48u, g->db == 6u ? mem8(g, 0x068200u) : 0x99u); }\n"
    found = check_one(tmp_path, read, source, start=START + loop, routines=routines, tries=6, code={0x8100, 0x8103, 0x8105}, reads_rom={0x8100}, frames=2)
    assert found.same > 0
    assert found.different == 0, found.message


def test_the_loose_pass_waits_until_a_movie_is_well_under_way(tmp_path):
    found = null_link(tmp_path, "mem8(g, g->x + 5u)", tries=60, frames=300)
    assert found.tried <= 60
    assert found.outside > 0


def test_hardware_registers_have_names(tmp_path):
    generate(tmp_path, [], {"OBJ_X": 5}, {})
    text = (tmp_path / "names.h").read_text()
    assert "#define VMAIN 0x2115u\n" in text and "#define OBJ_X 0x5u\n" in text


def test_every_copy_waits_until_it_starts():
    starts = re.compile(r"reg_write8\(g, (MDMAEN\w*|0x420Bu), 1u\)")
    early = [path.name for path in (PORT / "src").rglob("*.[ch]") if starts.search(path.read_text()) and path.name != "hardware.h"]
    assert early == []
