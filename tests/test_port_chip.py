import pytest

from tests.test_console import tiny_rom
from tools.port import PORT
from tools.port_chip import ChipJob, build_chip, find_jobs, run_chip_checks

PROGRAM = 0x10000
HALT = [0x00, 0xFC]
DOUBLE = bytes([0x60, 0x60, 0x60, 0x80, 0x60, 0xE0, *HALT])
START = bytes([
    0x18, 0xFB, 0xE2, 0x30,
    0x9C, 0x49, 0x7F, 0xA9, 0x80, 0x8D, 0x4A, 0x7F, 0xA9, 0x02, 0x8D, 0x4B, 0x7F,
    0xE6, 0x10, 0xA5, 0x10, 0x8D, 0x80, 0x7F,
    0x9C, 0x81, 0x7F, 0x9C, 0x4D, 0x7F, 0x9C, 0x4E, 0x7F, 0x9C, 0x4F, 0x7F,
    0xAD, 0x5E, 0x7F, 0x29, 0x40, 0xD0, 0xF9, 0x80, 0xE4,
])
JOBS = [ChipJob("double_it", 0x028000)]
RIGHT = "CHIP_JOB(double_it, CHIP_R(0)) { c->r[0] = (c->r[0] * 2u) & 0xFFFFFFu; }\n"
WRONG = "CHIP_JOB(double_it, CHIP_R(0)) { c->r[0] = (c->r[0] * 2u + 1u) & 0xFFFFFFu; }\n"


def check(tmp_path, source, tries=0):
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "jobs.c").write_text('#include "chip.h"\n' + source)
    library = build_chip(tmp_path / "out", folder, JOBS)
    return run_chip_checks(library, tiny_rom(START, [(PROGRAM, DOUBLE)]), [(0, ())] * 3, tries=tries)[0]


def test_a_right_job_passes(tmp_path):
    found = check(tmp_path, RIGHT)
    assert found.same > 5
    assert found.different == 0


def test_a_wrong_job_fails_and_says_where(tmp_path):
    found = check(tmp_path, WRONG)
    assert found.different > 5
    assert "r0 is" in found.message


def test_a_stray_write_to_the_chip_ram_is_seen(tmp_path):
    found = check(tmp_path, RIGHT.replace("{ ", "{ c->ram[0x123] = 7u; "))
    assert "RAM 6123 is 07 not 00" in found.message


def test_random_registers_reach_what_the_game_did_not(tmp_path):
    source = "CHIP_JOB(double_it, CHIP_R(0)) { c->r[0] = c->r[0] > 0xFFu ? 1u : c->r[0] * 2u; }\n"
    assert check(tmp_path, source).different == 0
    folder = tmp_path / "b"
    folder.mkdir()
    assert check(folder, source, tries=40).different > 0


def test_a_job_that_is_not_in_the_rom_is_refused(tmp_path):
    with pytest.raises(ValueError, match="triple_it"):
        check(tmp_path, RIGHT.replace("double_it", "triple_it"))


def test_jobs_are_found_in_the_source(tmp_path):
    (tmp_path / "a.c").write_text(RIGHT)
    assert find_jobs(tmp_path) == {"double_it": "CHIP_R(0)"}


def test_a_job_the_game_never_starts_runs_from_a_borrowed_state(tmp_path):
    folder = tmp_path / "src"
    folder.mkdir()
    (folder / "jobs.c").write_text('#include "chip.h"\nCHIP_JOB(add_one, CHIP_R(1)) { c->r[1] = (c->r[1] * 2u) & 0xFFFFFFu; }\n')
    other = bytes([0x61, 0x60, 0x61, 0x80, 0x61, 0xE0, *HALT])
    library = build_chip(tmp_path / "out", folder, [ChipJob("add_one", 0x028210)])
    found = run_chip_checks(library, tiny_rom(START, [(PROGRAM, DOUBLE), (PROGRAM + 0x210, other)]), [(0, ())] * 3, tries=40)[0]
    assert found.hits == 0
    assert found.same == 40
    assert found.different == 0


def test_past_the_end_of_the_rom_the_chip_reads_nothing(tmp_path):
    source = tmp_path / "jobs.c"
    header = (PORT / "cx4" / "common.h").as_posix()
    source.write_text(f'#include "{header}"\n' + RIGHT.replace("* 2u)", "* 2u + bus8(c, 0x408000u))"))
    library = build_chip(tmp_path / "out", [source, PORT / "cx4" / "common.c"], JOBS)
    rom = bytearray(tiny_rom(START, [(PROGRAM, DOUBLE)]).ljust(0x200000, b"\0"))
    rom[0x180000] = 1
    found = run_chip_checks(library, bytes(rom), [(0, ())] * 3)[0]
    assert found.same > 5
    assert found.different == 0
