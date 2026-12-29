from pathlib import Path

import pytest

from tools.logged import PATH, load_logged
from tools.movie import load_movie

MOVIES = sorted((Path(__file__).resolve().parent.parent / "movies").glob("*.txt"))


@pytest.mark.parametrize("path", MOVIES, ids=lambda path: path.stem)
def test_every_movie_can_be_read(path):
    assert load_movie(path).steps


@pytest.mark.parametrize("path", [path for path in MOVIES if path.stem.startswith("tas_")], ids=lambda path: path.stem)
def test_a_tas_checks_ram_and_never_writes_it(path):
    movie = load_movie(path)
    assert movie.is_steps
    assert not any(step.pokes for step in movie.steps)
    assert sum(bool(step.expects) for step in movie.steps) > 100


def test_the_log_covers_a_whole_game():
    banks = {address >> 16 for address in load_logged(PATH)}
    assert len(load_logged(PATH)) > 70000
    assert {0x00, 0x7E} <= {bank & 0x7F for bank in banks}
