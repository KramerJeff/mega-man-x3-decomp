import pytest

from tools.port import Routine
from tools.port_project import Project, choose_movies, header_names, load_leaks, missed, movie_logs


def test_header_names_come_from_ram_fields_and_labels():
    names = header_names({0x7E09D8: "wram_player", 0x7F0010: "wram_far"}, {"OBJ_X": 5}, {0x06F324: "sine_table"})
    assert names == {"WRAM_PLAYER": 0x09D8, "WRAM_FAR": 0x10010, "OBJ_X": 5, "SINE_TABLE": 0x06F324}


def test_two_things_with_one_name_are_refused():
    with pytest.raises(ValueError, match="OBJ_X"):
        header_names({}, {"OBJ_X": 5}, {0x06F324: "obj_x"})


def test_leaks_are_read_from_yaml(tmp_path):
    path = tmp_path / "port.yaml"
    path.write_text("leaks:\n  - $29:B4FD\n")
    assert load_leaks(path) == {0x29B4FD}


def test_movies_are_chosen_to_reach_every_routine():
    hits = {"a": {1, 2}, "b": {3}, "c": {1}}
    assert choose_movies(hits, {1, 2, 3}, 4) == ["a", "b"]
    assert choose_movies(hits, {1}, 4, {"a": 9, "b": 9, "c": 2}) == ["c"]
    assert choose_movies(hits, {9}, 4) == ["a"]


def test_each_frame_movie_has_its_log(tmp_path):
    for name, text in {"walk": "wait 4\n", "kit": "wait 4\n", "tas": "# steps\n"}.items():
        (tmp_path / f"{name}.txt").write_text(text)
    for name in ("walk.log", "kit.1.log", "tas.000000.log"):
        (tmp_path / name).write_text("")
    assert movie_logs(tmp_path, [tmp_path / "walk.txt", tmp_path / "kit.txt"]) == {"walk": tmp_path / "walk.log", "kit": tmp_path / "kit.1.log"}
    with pytest.raises(FileNotFoundError, match="lost"):
        movie_logs(tmp_path, [tmp_path / "lost.txt"])


def test_missed_instructions_are_grouped():
    covered = bytearray(0x200000)
    covered[0x10] = 1
    project = Project([Routine("one", 0x8010, True, True, None, "rts")], {}, {0x8010, 0x8012, 0x8013, 0x8015}, {"one": (0x8010, 0x8012, 0x8013, 0x8015)}, {}, {})
    assert missed(project, "one", bytes(covered)) == [0x8012, 0x8013, 0x8015]


@pytest.mark.real_rom
def test_the_project_knows_every_routine():
    from tools.port_project import load_project

    project = load_project()
    by_name = {r.name: r for r in project.routines}
    assert len(by_name) == len(project.routines) > 6000
    assert by_name["set_anim"].returns == "rtl"
    assert by_name["player_walk"].pages == (0x09D8,)
    assert len(by_name["set_anim"].pages) > 1
    assert by_name["demo_end"].pages == (0,)
    assert by_name["demo_draw_unless_frozen"].pages == (0,)
    assert project.table_ends[0x00802B] == 0x088624
    assert by_name["task_wait"].task == "waits" and by_name["task_wait"].takes_a
    assert by_name["task_end"].task == "ends"
    assert by_name["task_fade_in"].task == "may_wait"
    assert set().union(*map(set, project.bodies.values())) == project.code
    assert by_name["fade_in"].task == "may_wait"
    assert by_name["set_anim"].task == "none"
    assert (0x088000, 0x7E2000, 0x624) in project.ram_code
    assert project.names["TASK_WAIT_LAYER_3"] == 0x0096BF
    assert by_name["load_palette_set"].wide_index
    assert 0x13C002 in project.reads_rom
    assert project.names["WRAM_GAME_MODE"] == 0x38
    assert project.names["SHOT_DAMAGE_TABLE"] == 0x06E4A5
    assert project.files["set_anim"].startswith("objects/")


def test_routines_that_call_a_waiting_one_may_wait():
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import may_wait
    from tools.trace import Entry, trace

    chunks = {0x8000: "20 10 80 60", 0x8010: "4C 20 80", 0x8020: "20 30 80 60", 0x8030: "60", 0x8040: "20 30 80 20 30 80 60"}
    rom = make_rom({a: bytes.fromhex(t) for a, t in chunks.items()})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8040, True, True)], Hints())
    assert may_wait(cm, set(chunks), {0x8020}) == {0x8000, 0x8010}


def test_code_that_nothing_calls_or_enters_is_a_routine():
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import never_entered
    from tools.trace import Entry, trace

    rom = make_rom({0x8000: bytes.fromhex("20 10 80 60"), 0x8010: bytes.fromhex("60"), 0x8020: bytes.fromhex("80 FE")})
    cm = trace(rom, [Entry(0x8000, True, True), Entry(0x8018, True, True)], Hints())
    assert 0x8000 in never_entered(cm)
    assert 0x8010 not in never_entered(cm)


def ends_of(code, labels, reads=(), bodies=None):
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import table_ends
    from tools.trace import Entry, trace

    cm = trace(make_rom({0x8000: bytes.fromhex(code)}), [Entry(0x8000, True, False)], Hints())
    return table_ends(cm, bodies or {"one": tuple(cm.instrs)}, labels, set(reads))


def test_a_table_ends_at_the_next_label():
    assert ends_of("BD 00 81 60", {0x068100: "first", 0x068110: "second"}) == {0x8000: 0x068110}


def test_a_table_that_starts_at_one_ends_at_the_label_after_it():
    assert ends_of("BD FF 80 60", {0x068100: "first", 0x068110: "second"}) == {0x8000: 0x068110}


def test_tables_read_in_one_routine_may_overlap():
    assert ends_of("BD 00 81 BD 40 81 60", {0x068100: "sine", 0x068140: "cosine", 0x068180: "next"}) == {0x8000: 0x068180, 0x8003: 0x068180}


def test_the_children_of_a_table_belong_to_it():
    assert ends_of("BD 00 81 60", {0x068100: "moves", 0x068110: "moves_00", 0x068120: "moved"}) == {0x8000: 0x068120}


def test_a_label_the_game_read_across_is_no_end():
    assert ends_of("BD 00 81 60", {0x068100: "first", 0x068108: "inside", 0x068110: "second"}, [(0x068100, 16, 0x8000)]) == {0x8000: 0x068110}


def test_the_neighbours_of_an_instruction_that_reads_rom_read_it_too():
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import rom_readers
    from tools.trace import Entry, trace

    rom = make_rom({0x8000: bytes.fromhex("BD 00 00 BD 01 00 B9 00 00 60"), 0x8020: bytes.fromhex("BD 00 00 60")})
    cm = trace(rom, [Entry(0x8000, True, False), Entry(0x8020, True, False)], Hints())
    bodies = {"one": (0x8000, 0x8003, 0x8006, 0x8009), "two": (0x8020, 0x8023)}
    assert rom_readers(cm, bodies, {0x8000}) == {0x8000, 0x8003}


def test_code_that_sets_its_own_data_bank_reads_rom():
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import rom_readers
    from tools.trace import Entry, trace

    rom = make_rom({0x8000: bytes.fromhex("A9 05 48 AB BD 00 00 60"), 0x8020: bytes.fromhex("A9 06 48 AB BD 00 00 60")})
    cm = trace(rom, [Entry(0x8000, True, False), Entry(0x8020, True, False)], Hints())
    assert rom_readers(cm, {"one": (0x8000, 0x8002, 0x8003, 0x8004, 0x8007), "two": (0x8020, 0x8022, 0x8023, 0x8024, 0x8027)}, set()) == {0x8004}


def test_what_one_reader_crossed_holds_for_every_reader_of_the_table():
    code = "BD 00 81 BD 00 81 60"
    assert ends_of(code, {0x068100: "first", 0x068108: "inside", 0x068110: "second"}, [(0x068100, 16, 0x8000)]) == {0x8000: 0x068110, 0x8003: 0x068110}


def test_code_before_the_first_entry_the_game_read_is_no_end():
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import table_ends
    from tools.trace import Entry, trace

    cm = trace(make_rom({0x8000: bytes.fromhex("BD 00 81 60"), 0x068102: bytes.fromhex("60")}), [Entry(0x8000, True, False), Entry(0x068102, True, True)], Hints())
    labels = {0x068108: "songs", 0x068120: "next"}
    assert table_ends(cm, {"one": (0x8000,)}, labels, {(0x068110, 2, 0x8000)}) == {0x8000: 0x068120}


def pages_of(chunks, known, logged, entries=(), starts=None):
    from tests.helpers import make_rom
    from tools.hints import Hints
    from tools.port_project import find_pages
    from tools.trace import Entry, trace

    cm = trace(make_rom({a: bytes.fromhex(t) for a, t in chunks.items()}), [Entry(at, True, True) for at in (0x8000, *entries)], Hints())
    return find_pages(cm, starts or set(chunks), known, logged)


def test_a_logged_page_is_a_page_of_the_routine():
    assert pages_of({0x8000: "60"}, {}, {0x8000: {0x0D18, 0x0D58}}) == {0x8000: (0x0D18, 0x0D58)}


def test_a_known_page_beats_the_logs():
    assert pages_of({0x8000: "60"}, {0x8000: 0x09D8}, {0x8000: {0x0D18}}) == {0x8000: (0x09D8,)}


def test_a_routine_the_logs_miss_has_the_pages_of_its_callers():
    chunks = {0x8000: "20 10 80 60", 0x8010: "4C 20 80", 0x8020: "60"}
    assert pages_of(chunks, {}, {0x8000: {0}}) == {0x8000: (0,), 0x8010: (0,), 0x8020: (0,)}


def test_a_caller_that_changes_the_page_says_nothing():
    chunks = {0x8000: "5B 20 10 80 60", 0x8010: "60"}
    assert pages_of(chunks, {}, {0x8000: {0}}) == {0x8000: (0,), 0x8010: ()}


def test_a_caller_that_puts_the_page_back_still_has_it():
    chunks = {0x8000: "0B F4 00 03 2B 20 10 80 2B 20 20 80 60", 0x8010: "60", 0x8020: "60"}
    assert pages_of(chunks, {}, {0x8000: {0}}) == {0x8000: (0,), 0x8010: (), 0x8020: (0,)}


def test_the_page_logged_at_a_call_is_a_page_of_what_it_calls():
    chunks = {0x8000: "5B 20 10 80 60", 0x8010: "60"}
    assert pages_of(chunks, {}, {0x8000: {0}, 0x8001: {0x0300, 0x0340}}) == {0x8000: (0,), 0x8010: (0x0300, 0x0340)}


def test_a_routine_nothing_calls_has_the_pages_of_what_it_calls():
    chunks = {0x8000: "20 10 80 20 20 80 60", 0x8010: "60", 0x8020: "60"}
    assert pages_of(chunks, {}, {0x8010: {0, 0x0300}, 0x8020: {0, 0x0400}})[0x8000] == (0,)


def test_a_routine_nothing_calls_has_the_pages_of_the_one_it_runs_into():
    found = pages_of({0x8000: "80 0F", 0x8010: "EA 60", 0x8020: "80 EF"}, {0x8000: 0x0000}, {}, (0x8020,), {0x8000, 0x8020})
    assert found == {0x8000: (0,), 0x8020: (0,)}
