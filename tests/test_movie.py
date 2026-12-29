import pytest

from tools.console import DROPPED, LAGGED, PLAYED
from tools.movie import Movie, OutOfStep, Recorder, Step, parse_movie, write_movie


def frames(text):
    return [(step.buttons, dict(step.pokes)) for step in parse_movie(text).frames()]


def test_waits_and_presses():
    assert frames("wait 2\npress b+right 1\n") == [(0, {}), (0, {}), (0x81, {})]


def test_blank_lines_are_skipped():
    assert frames("\nwait 1\n\n") == [(0, {})]


def test_poke_lands_on_the_next_frame_only():
    assert frames("poke 1FB3 09\nwait 2") == [(0, {0x1FB3: 9}), (0, {})]


def test_hold_lands_on_every_frame_until_released():
    assert frames("hold 09FF 10\nwait 2\nrelease\nwait 1") == [(0, {0x9FF: 0x10}), (0, {0x9FF: 0x10}), (0, {})]


@pytest.mark.parametrize("line", ["jump 3", "press fire 2", "wait", "poke 20000 1", "poke 10 100", "wait x"])
def test_wrong_lines_name_their_number(line):
    with pytest.raises(ValueError, match="line 2"):
        parse_movie("wait 1\n" + line)


def test_recorded_buttons_become_runs(tmp_path):
    path = tmp_path / "a.txt"
    write_movie(path, ["hold 09FF 10"], [0, 0, 0x81, 0x81, 0x81, 8])
    assert path.read_text() == "hold 09FF 10\nwait 2\npress b+right 3\npress start 1\n"
    assert [step.buttons for step in parse_movie(path.read_text()).frames()] == [0, 0, 0x81, 0x81, 0x81, 8]


def test_play_feeds_the_console():
    class Fake:
        ram = bytearray(0x20000)
        seen = []

        def frame(self, buttons, draw):
            self.seen.append((buttons, self.ram[5], draw))

    movie = Movie([Step(1, ()), Step(2, ((5, 7),))])
    assert movie.play(Fake()) == 2
    assert Fake.seen == [(1, 0, False), (2, 7, False)]


class Counter:
    def __init__(self):
        self.ram = bytearray(0x20000)
        self.seen = []

    def frame(self, buttons, draw=False):
        self.ram[0] += 1
        self.seen.append((buttons, self.ram[9]))


def test_recorder_writes_what_it_did():
    console = Counter()
    recorder = Recorder(console)
    recorder.until(lambda ram: ram[0] == 3)
    recorder.hold(9, 7)
    recorder.run(2, 0x81)
    recorder.release()
    recorder.poke(9, 1)
    recorder.run(1)
    assert recorder.lines == ["wait 3", "hold 0009 07", "press b+right 2", "release", "poke 0009 01", "wait 1"]
    again = Counter()
    parse_movie("\n".join(recorder.lines)).play(again)
    assert again.seen == console.seen


def test_recorder_gives_up():
    with pytest.raises(TimeoutError):
        Recorder(Counter()).until(lambda ram: False, limit=5)


def test_a_steps_movie_holds_the_timing_of_a_tas():
    movie = parse_movie("steps\nexpect 0010 07\nwait 1\nlag y 2\ndrop none 1\ncut 3\npress b+right 1\n")
    assert movie.is_steps
    assert [(step.kind, step.cut, step.buttons) for step in movie.steps] == [
        (PLAYED, 0, 0), (LAGGED, 0, 2), (LAGGED, 0, 2), (DROPPED, 0, 0), (PLAYED, 3, 0x81),
    ]
    assert movie.steps[0].expects == ((0x10, 7),)
    assert movie.steps[1].expects == ()


@pytest.mark.parametrize("line", ["lag y 1", "drop none 1", "cut 2"])
def test_tas_timing_needs_a_steps_movie(line):
    with pytest.raises(ValueError, match="line 1"):
        parse_movie(line)


class Stepper:
    def __init__(self):
        self.ram = bytearray(0x20000)
        self.done = []

    def start_steps(self):
        self.done.append("start")

    def step(self, buttons, kind, cut):
        self.done.append((buttons, kind, cut))


def test_a_steps_movie_is_played_in_steps():
    console = Stepper()
    assert parse_movie("steps\nwait 1\ncut 2\npress b 1\n").play(console) == 2
    assert console.done == ["start", (0, PLAYED, 0), (1, PLAYED, 2)]


def test_a_broken_expect_names_the_step():
    movie = parse_movie("steps\nwait 4\nexpect 0010 07\nwait 1\n")
    with pytest.raises(OutOfStep, match=r"step 5: \$0010 is 00, not 07"):
        movie.play(Stepper())


def test_part_of_a_movie_can_be_played():
    movie = parse_movie("steps\nwait 1\npress b 1\npress y 1\nwait 1\n")
    console = Stepper()
    movie.play_part(console, 1, 3)
    assert console.done == [(1, PLAYED, 0), (2, PLAYED, 0)]


def test_a_broken_expect_in_a_part_names_the_step_of_the_whole():
    movie = parse_movie("steps\nwait 4\nexpect 0010 07\nwait 1\n")
    with pytest.raises(OutOfStep, match="step 5"):
        movie.play_part(Stepper(), 3, 5)


def test_recorder_can_stop_early():
    console = Counter()
    recorder = Recorder(console)
    assert recorder.reaches(lambda ram: ram[0] == 3, 9, 1)
    assert not recorder.reaches(lambda ram: ram[0] == 9, 2)
    assert recorder.lines == ["press b 3", "wait 2"]
