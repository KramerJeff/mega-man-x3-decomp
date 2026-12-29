import math
import random

import pytest

from tests.test_cx4 import Chip
from tools.rom import load_rom, rom_path

pytestmark = pytest.mark.real_rom
SAMPLES = random.Random(2)


@pytest.fixture(scope="module")
def chip():
    rom = load_rom(rom_path())
    chip = Chip(rom=bytearray(rom))
    yield chip
    chip.close()


def signed(value):
    return value - 0x1000000 if value & 0x800000 else value


def run(chip, pc, *regs, page=2):
    for number, value in enumerate(regs):
        chip.set_reg(number, value & 0xFFFFFF)
    chip.finish(page, pc)
    return [signed(chip.reg(i)) for i in range(16)]


def angle(steps):
    return steps * math.tau / 512


def test_square_root_has_12_fraction_bits(chip):
    for value in (0, 1, 2, 255, 256, 1000, 65535, 0x7FFFFF):
        assert run(chip, 0x00, value)[0] & 0xFFFFFF == pytest.approx(math.sqrt(value) * 4096, abs=8, rel=1e-3)


def test_divide_rounds_to_nearest(chip):
    for a, b in ((7, 2), (100, 7), (-100, 7), (100, -7), (-9, -2), (3, 100)):
        assert abs(run(chip, 0x05, a, b)[0] - a / b) <= 1


def test_sine_and_cosine_of_a_512_step_circle(chip):
    for steps in range(0, 512, 5):
        assert run(chip, 0x07, steps)[0] / 0x800000 == pytest.approx(math.sin(angle(steps)), abs=0.013)
        assert run(chip, 0x0A, steps)[0] / 0x800000 == pytest.approx(math.cos(angle(steps)), abs=0.013)


@pytest.mark.parametrize("pc, unit", [(0x10, 1), (0x13, 256)])
def test_polar_gives_x_and_y(chip, pc, unit):
    for steps in range(0, 512, 13):
        regs = run(chip, pc, steps, 200)
        assert regs[2] / unit == pytest.approx(200 * math.cos(angle(steps)), abs=4)
        assert regs[3] / unit == pytest.approx(200 * math.sin(angle(steps)), abs=4)


def test_distance(chip):
    for _ in range(50):
        x, y = SAMPLES.randint(-300, 300), SAMPLES.randint(-300, 300)
        assert run(chip, 0x15, x, y)[0] == pytest.approx(math.hypot(x, y), abs=1.1)


def test_angle_of_a_vector(chip):
    for steps in range(3, 512, 17):
        x, y = round(200 * math.cos(angle(steps))), round(200 * math.sin(angle(steps)))
        error = (run(chip, 0x1F, x, y)[2] - steps + 256) % 512 - 256
        assert abs(error) <= 6


def test_set_length(chip):
    for _ in range(50):
        x, y = SAMPLES.randint(-200, 200), SAMPLES.randint(20, 200)
        regs = run(chip, 0x0D, x, y, 0x400)
        size = math.hypot(x, y)
        assert regs[3] == pytest.approx(0x400 * x / size, rel=0.03, abs=6)
        assert regs[4] == pytest.approx(0x400 * y / size, rel=0.03, abs=6)


def test_multiply_gives_48_bits(chip):
    regs = run(chip, 0x25, -1234567, 654321)
    assert (regs[1] << 24) + (regs[0] & 0xFFFFFF) == -1234567 * 654321
