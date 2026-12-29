import pytest

from tests.test_steps import scheduler_rom
from tools.facts import read_facts
from tools.movie import OutOfStep
from tools.play_tas import StatesDiffer, play_parts, play_whole, saved_states

MOVIE = "steps\nwait 3\npress b 4\nlag none 1\nwait 2\n"


@pytest.fixture
def movie(tmp_path):
    path = tmp_path / "run.txt"
    path.write_text(MOVIE, encoding="ascii")
    return path


def test_a_whole_run_saves_states_and_facts(movie, tmp_path):
    states, facts = tmp_path / "states", tmp_path / "facts"
    assert play_whole(scheduler_rom(), movie, states, facts, every=4) == 10
    assert [at for at, _ in saved_states(states)] == [0, 4, 8, 10]
    assert 0x008300 in read_facts(facts / "run.log").ops


def test_parts_run_from_the_saved_states(movie, tmp_path):
    states, facts = tmp_path / "states", tmp_path / "facts"
    play_whole(scheduler_rom(), movie, states, facts, every=4)
    whole = set(read_facts(facts / "run.log").ops)
    (facts / "run.log").unlink()
    assert play_parts(scheduler_rom(), movie, states, facts, workers=2) == 10
    logs = sorted(facts.glob("run.*.log"))
    assert [log.name for log in logs] == ["run.000000.log", "run.000004.log", "run.000008.log"]
    assert set().union(*(read_facts(log).ops for log in logs)) <= whole


def test_a_part_that_ends_elsewhere_is_an_error(movie, tmp_path):
    states, facts = tmp_path / "states", tmp_path / "facts"
    play_whole(scheduler_rom(), movie, states, facts, every=4)
    movie.write_text(MOVIE.replace("lag none 1", "wait 1"), encoding="ascii")
    with pytest.raises(StatesDiffer, match="steps 4 to 8"):
        play_parts(scheduler_rom(), movie, states, facts, workers=1)


def test_a_new_whole_run_drops_the_old_states(movie, tmp_path):
    states, facts = tmp_path / "states", tmp_path / "facts"
    play_whole(scheduler_rom(), movie, states, facts, every=2)
    play_whole(scheduler_rom(), movie, states, facts, every=5)
    assert [at for at, _ in saved_states(states)] == [0, 5, 10]


def test_parts_need_a_whole_run_first(movie, tmp_path):
    with pytest.raises(FileNotFoundError, match="without --parts"):
        play_parts(scheduler_rom(), movie, tmp_path / "states", tmp_path / "facts", workers=1)


def test_a_run_out_of_step_names_the_step(movie, tmp_path):
    movie.write_text("steps\nwait 3\nexpect 0014 55\nwait 1\n", encoding="ascii")
    with pytest.raises(OutOfStep, match="step 4"):
        play_whole(scheduler_rom(), movie, tmp_path / "states", tmp_path / "facts", every=2)
