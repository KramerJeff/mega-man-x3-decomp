from types import SimpleNamespace

from tools.check_port import chosen, merge, play_on, report
from tools.port import Result, Routine, Stuck
from tools.port_project import Project

PROJECT = Project(
    [Routine("one", 0x8010, True, True, None, "rts"), Routine("two", 0x8020, True, True, None, "rts")],
    {}, set(), {"one": (0x8010, 0x8012), "two": (0x8020,)}, {"one": "a.asm", "two": "a.asm"}, {},
)


def test_results_of_several_movies_are_added():
    merged = merge([[Result("one", 3, 2, 0, 0, 0, 1)], [Result("one", 4, 1, 2, 0, 0, 1, "frame 3: bad;")]])
    assert merged["one"] == Result("one", 7, 3, 2, 0, 0, 2, "frame 3: bad;")


def test_the_report_names_wrong_and_unrun_routines():
    covered = bytearray(0x200000)
    covered[0x10] = 1
    results = {"one": Result("one", 3, 2, 1, message="frame 3: 7E0040 is 01 not 02;"), "two": Result("two")}
    text, good = report(PROJECT, results, bytes(covered))
    assert not good
    assert "WRONG one (1 of 3): frame 3: 7E0040 is 01 not 02;" in text
    assert "NOT RUN two" in text
    assert "one: not reached $00:8012" in text
    assert text.endswith("1 wrong, 0 right, 1 not run; 1 of 3 instructions reached")


def test_all_right_is_good():
    covered = bytearray(b"\x01" * 0x200000)
    results = {"one": Result("one", 3, 3), "two": Result("two", 1, 1)}
    text, good = report(PROJECT, results, bytes(covered))
    assert good
    assert text == "0 wrong, 2 right, 0 not run; 3 of 3 instructions reached"


def test_routines_that_never_return_are_left_out_unless_named():
    ported = {"one", "reset", "crash_loop"}
    assert chosen(ported, None) == {"one"}
    assert chosen(ported, ["reset"]) == {"reset"}


def test_a_stuck_routine_is_left_out_and_the_movie_goes_on():
    asked = []

    def play(only):
        asked.append(set(only))
        if "endless" in only:
            raise Stuck("endless", "does not end in C")
        return "done"

    stuck = {}
    assert play_on(play, {"endless", "fine"}, stuck) == "done"
    assert asked == [{"endless", "fine"}, {"fine"}] and stuck == {"endless": "does not end in C"}


def test_a_stuck_routine_is_reported_as_wrong():
    project = SimpleNamespace(bodies={"endless": ()})
    text, good = report(project, {}, b"", stuck={"endless": "does not end in C"})
    assert "WRONG endless: does not end in C" in text and not good and "1 wrong" in text


def test_the_ends_of_a_routine_are_checked_with_it():
    ported = {"maoh_part_scale_speed", "maoh_part_half_speed", "maoh_part_quarter_speed", "maoh_part_three_quarter_speed", "maoh_part_scale_speed_end"}
    assert chosen(ported, None) == {"maoh_part_scale_speed"}
    assert chosen(ported, ["maoh_part_half_speed"]) == {"maoh_part_half_speed"}
