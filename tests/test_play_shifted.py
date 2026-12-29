from tests.test_console import tiny_rom
from tests.test_steps import scheduler_rom
from tools.movie import parse_movie
from tools.play_shifted import Difference, compare, first_difference, frame_movies, frame_sums, part_sums, saved_sums, step_inserts
from tools.play_tas import play_whole, saved_states

MOVIE = "wait 2\npoke 0010 07\nwait 2\n"


def rom(code):
    return tiny_rom(bytes.fromhex(code))


def difference(first, second):
    movie = parse_movie(MOVIE)
    return first_difference(frame_sums(rom(first), movie), rom(second), movie)


def test_the_same_game_moved_by_a_byte_has_no_difference():
    assert difference("E60780FC", "EAE60780FC") is None


def test_a_different_colour_is_found():
    assert difference("9C2121A9118D22218D222180FE", "9C2121A9128D22218D222180FE") == Difference(1, "colours")


def test_pokes_reach_both_and_the_frame_is_named():
    found = difference("9C2121A5108D22218D222180F4", "9C2121A5100A8D22218D222180F3")
    assert found == Difference(3, "colours")


def test_sums_are_saved_and_follow_the_movie(tmp_path):
    movie = tmp_path / "short.txt"
    movie.write_text(MOVIE)
    game = rom("E60780FC")
    first = saved_sums(game, movie, tmp_path)
    assert saved_sums(None, movie, tmp_path) == first
    movie.write_text(MOVIE + "wait 1\n")
    assert len(saved_sums(game, movie, tmp_path)) == len(first) + 1


def test_a_movie_of_steps_is_played_in_steps():
    movie = parse_movie("steps\nwait 3\nlag none 1\n")
    game = scheduler_rom()
    assert len(frame_sums(game, movie)) == 4
    assert first_difference(frame_sums(game, movie), game, movie) is None


SAME = (1, 1, 1)
OFF = (2, 1, 1)


def test_a_late_frame_that_catches_up_is_counted_apart():
    assert compare([SAME] * 6, [SAME, OFF, SAME, SAME, SAME, SAME]) == (None, 1)


def test_a_difference_that_stays_is_named_by_its_first_frame():
    assert compare([SAME] * 8, [SAME, OFF, SAME] + [OFF] * 5) == (Difference(4, "tiles"), 1)


def test_a_difference_at_the_end_is_not_excused():
    assert compare([SAME] * 3, [SAME, SAME, OFF]) == (Difference(3, "tiles"), 0)


def test_playing_one_frame_early_or_late_is_not_a_difference():
    frames = [(number, 1, 1) for number in range(12)]
    early = frames[:3] + frames[4:] + [frames[-1]]
    late = frames[:3] + [frames[2]] + frames[3:-1]
    assert compare(frames, early) == (None, 8)
    assert compare(frames, late) == (None, 9)


def test_playing_many_frames_late_is_a_difference():
    frames = [(number, 1, 1) for number in range(12)]
    assert compare(frames, frames[:1] * 5 + frames[:-5])[0] is not None


def test_sums_of_a_step_movie_come_from_its_saved_states(tmp_path):
    movie = tmp_path / "steps.txt"
    movie.write_text("steps\nwait 7\nlag none 1\n")
    game = scheduler_rom()
    play_whole(game, movie, tmp_path / "states", tmp_path / "facts", every=3)
    parts = part_sums(game, movie, saved_states(tmp_path / "states"), workers=2)
    assert parts == frame_sums(game, parse_movie(movie.read_text()))


def test_step_movies_keep_the_scheduler_in_place():
    assert step_inserts({0: None, 5: None}) == {0: "code_0081A3", 5: None}
    assert step_inserts({5: None}) == {5: None}


def test_only_movies_of_frames_are_played_by_default(tmp_path):
    (tmp_path / "a.txt").write_text("wait 1\n")
    (tmp_path / "b.txt").write_text("steps\nwait 1\n")
    assert frame_movies(tmp_path) == [tmp_path / "a.txt"]
