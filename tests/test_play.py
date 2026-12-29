from tests.test_console import tiny_rom
from tools.play import LEVEL, play


def test_plays_a_movie_and_logs_it(tmp_path):
    movie = tmp_path / "short.txt"
    movie.write_text("wait 2\npoke 0010 07\nwait 1\n", encoding="ascii")
    result = play(tiny_rom(bytes.fromhex("E60780FC")), movie, tmp_path)
    assert result.frames == 3
    assert result.ram[0x10] == 7
    assert "op 008000" in (tmp_path / "short.log").read_text()


def test_the_level_shown_is_x3s():
    assert LEVEL == 0x1FAE
