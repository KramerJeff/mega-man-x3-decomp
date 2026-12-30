import pytest

from tools.probe import A_AT_END, FLAGS, run_routine
from tools.rom import ROOT
from tools.symbols import load_symbols

ENEMIES, EFFECTS, VEHICLE, PLAYER, SHOTS, ENEMY_SHOTS = 0x0D18, 0x1818, 0x0CC8, 0x09D8, 0x10D8, 0x1318
DRAW_COUNTS = 0x00E8
BOSS_VARS = 0x1CD50
ZERO, CARRY = 2, 1
ANIM_TIME, X_SPEED, Y_SPEED, FACING = 0x13, 0x1A, 0x1C, 0x69
WIDE_INDEX = 0x10


@pytest.fixture(scope="module")
def run(rom):
    places = {name: at for at, name in load_symbols(str(ROOT) + "/symbols").rom.items()}

    def call(name, ram, page=ENEMIES, **options):
        return run_routine(rom, places[name], ram, dp=page, db=options.pop("db", 6), **options)

    return call


def word(ram, at):
    return ram[at] | ram[at + 1] << 8


def words(values):
    return {at + i: value >> 8 * i & 0xFF for at, value in values.items() for i in (0, 1)}


def live(ram, first, size, count):
    return [slot for slot in range(first, first + size * count, size) if ram[slot]]


def full(first, size, count):
    return {slot: 1 for slot in range(first, first + size * count, size)}


def test_a_falling_bridge_that_starts_to_fall_goes_to_full_speed_at_once(run):
    slow, fast = words({ENEMIES + 0x1C: 0xFFF0}), words({ENEMIES + 0x1C: 0xFB00})
    assert word(run("falling_bridge_limit_fall_speed", slow), ENEMIES + 0x1C) == 0xFC00
    assert word(run("falling_bridge_limit_fall_speed", fast), ENEMIES + 0x1C) == 0xFB00


def test_junk_of_press_disposer_falls_without_a_limit(run):
    falling, rising = words({ENEMY_SHOTS + 0x1C: 0xF000}), words({ENEMY_SHOTS + 0x1C: 0x0400})
    assert word(run("press_disposer_junk_limit_speed", falling, ENEMY_SHOTS), ENEMY_SHOTS + 0x1C) == 0xF000
    assert word(run("press_disposer_junk_limit_speed", rising, ENEMY_SHOTS), ENEMY_SHOTS + 0x1C) == 0xFD00


@pytest.mark.parametrize("byte, pieces", [(0, 0), (1, 0), (0x80, 4)])
def test_a_breakable_wall_asks_another_slot_for_its_debris(run, byte, pieces):
    ram = run("breakable_wall_spawn_debris", {ENEMIES + 0x38: 0x80, ENEMIES + 0x80: byte, ENEMIES + 0x0A: 0x20})
    assert len(live(ram, EFFECTS, 0x20, 40)) == pieces


@pytest.mark.parametrize("kind, jets", [(0, 0), (1, 0), (2, 1), (3, 0)])
def test_only_the_hawk_gets_a_dash_jet(run, kind, jets):
    ram = run("spawn_ride_armour_hawk_jet", {VEHICLE + 0x4B: kind}, VEHICLE)
    assert len(live(ram, EFFECTS, 0x20, 40)) == jets


def test_four_missiles_of_kaiser_sigma_leave_the_wait_at_zero(run):
    ram = run("kaiser_sigma_missiles_fire_all", {ENEMIES + 0x3A: 3, ENEMIES + 0x39: 0})
    assert (ram[ENEMIES + 0x03], ram[ENEMIES + 0x39]) == (6, 0)


def test_toxic_seahorse_never_hops_twice_more(run):
    hops = set()
    for seed in range(0, 0x10000, 0x5F3):
        start = {ENEMIES + 0x0F: 0x80, ENEMIES + 0x3A: 1, ENEMIES + 0x27: 0x20, ENEMIES + 0x02: 0}
        ram = run("toxic_seahorse_hop_land", start | words({0x09D6: seed}))
        if ram[ENEMIES + 0x02] == 0:
            hops.add(ram[ENEMIES + 0x3A])
    assert hops == {1}


def test_a_frog_torpedo_aims_for_44_frames(run):
    ram = run("frog_torpedo_start", {}, SHOTS)
    assert (word(ram, SHOTS + 0x38), ram[SHOTS + 0x38]) == (300, 44)


@pytest.mark.parametrize("name", ["latched_bomb_find_target", "bomb_sight_find_target", "frog_torpedo_find_target"])
def test_the_first_target_is_taken_and_not_the_nearest(run, name):
    start = words({SHOTS + 5: 0x100, SHOTS + 8: 0x100, 0x1E5D: 0x80, 0x1E60: 0x80})
    for slot, x in ((ENEMIES, 0x170), (ENEMIES + 0x40, 0x110)):
        start |= {slot: 1, slot + 0x0E: 1, slot + 1: 2, slot + 0x27: 9} | words({slot + 5: x, slot + 8: 0x100})
    ram = run(name, start | {SHOTS + 0x0A: 1}, SHOTS)
    assert word(ram, A_AT_END) == ENEMIES


@pytest.mark.parametrize("slot, clings", [(ENEMIES, True), (ENEMIES + 0x40, False)])
def test_the_charged_drill_only_sees_the_first_enemy(run, slot, clings):
    box = word(run("charged_tornado_fang_check_solid_enemy", {}, SHOTS, y=ENEMIES), SHOTS + 0x20)
    start = words({SHOTS + 5: 0x100, SHOTS + 8: 0x100, slot + 5: 0x100, slot + 8: 0x100, slot + 0x20: box})
    ram = run("charged_tornado_fang_check_solid_enemy", start | {slot: 1, slot + 0x2C: 0x80}, SHOTS, y=ENEMIES)
    assert bool(ram[FLAGS] & CARRY) == clings


def test_debris_of_gravity_beetle_keeps_an_old_height(run):
    start = words({EFFECTS + 0x0C: 0x1234, 0x000C: 0x5678})
    ram = run("gravity_beetle_init_effect", start, x=EFFECTS)
    assert (word(ram, EFFECTS + 0x0C), word(ram, 0x000C)) == (0x1234, 0)


@pytest.mark.parametrize("facing", [0, 0x40])
def test_sigma_is_never_pushed_back(run, facing):
    start = words({ENEMIES + 5: 0x180, ENEMIES + 8: 0x180}) | {ENEMIES + 0x11: facing}
    assert word(run("sigma_recoil", start, m8=True), ENEMIES + 5) == 0x180


def test_a_full_list_leaves_the_index_registers_wide(run):
    ram = run("find_enemy_slot", full(ENEMIES, 0x40, 15), far=True)
    assert not ram[FLAGS] & (WIDE_INDEX | ZERO)


@pytest.mark.parametrize("name", ["doppler_shot_resume", "byte_shot_resume"])
def test_a_shot_let_go_by_gravity_well_stays_in_its_state(run, name):
    ram = run(name, {ENEMY_SHOTS + 1: 8, ENEMY_SHOTS + 2: 4, ENEMY_SHOTS: 1}, ENEMY_SHOTS, far=True)
    assert (ram[ENEMY_SHOTS + 1], ram[ENEMY_SHOTS + 2]) == (8, 2)


@pytest.mark.parametrize("body, y", [(0x100, 0x234), (0xFFF0, 0x235)])
def test_the_right_hand_of_volt_kurageil_starts_lower_after_a_carry(run, body, y):
    ram = run("volt_kurageil_start_right_hand", words({BOSS_VARS + 68: body}) | {ENEMIES + 0x0B: 5})
    assert word(ram, ENEMIES + 8) == y


@pytest.mark.parametrize("state, is_told", [(0, True), (2, False)])
def test_the_flyer_only_hears_of_its_lost_load_in_a_state_that_is_over(run, state, is_told):
    flyer = ENEMIES + 0x40
    box = word(run("charged_tornado_fang_check_solid_enemy", {}, SHOTS, y=ENEMIES), SHOTS + 0x20)
    start = {ENEMIES: 1, ENEMIES + 1: state, flyer: 1, ENEMIES + 0x27: 1, ENEMIES + 0x0E: 1, SHOTS: 1, SHOTS + 0x0E: 1}
    start |= words({ENEMIES + 0x1A: flyer, ENEMIES + 0x20: box, SHOTS + 0x20: box})
    ram = run("cargo_flyer_cargo_released", start, far=True)
    assert ram[ENEMIES + 1] == 4
    assert (word(ram, flyer + 0x35) != 0) == is_told


@pytest.mark.parametrize("name, first, size, count", [("spawn_boss_intro_effect", EFFECTS, 0x20, 40), ("spawn_boss_intro_pieces", ENEMIES, 0x40, 15)])
def test_the_boss_card_writes_past_a_full_list(run, name, first, size, count):
    end = first + size * count
    ram = run(name, full(first, size, count) | {0x0001: 1}, page=VEHICLE, far=True)
    assert ram[end] == 1


def test_a_thrown_spark_is_animated_twice_a_frame(run):
    left = {}
    for kind in (0, 8):
        start = {ENEMY_SHOTS: 1, ENEMY_SHOTS + 0x0B: kind, ENEMY_SHOTS + ANIM_TIME: 9}
        left[kind] = run("catfish_shot_run", start, ENEMY_SHOTS, far=True)[ENEMY_SHOTS + ANIM_TIME]
    assert left == {0: 8, 8: 7}


def test_a_scene_wait_in_the_air_reads_speeds_past_the_table(run):
    ram = run("set_state_speed", {PLAYER + 2: 0x46, PLAYER + FACING: 0x40}, PLAYER)
    assert (word(ram, PLAYER + X_SPEED), word(ram, PLAYER + Y_SPEED)) == (0x0501, 0x0078)


@pytest.mark.parametrize("drawn, y", [(0, 0xA0), (32, 0xA1)])
def test_the_lobbed_shot_of_goliath_stops_a_pixel_low_when_the_draw_list_is_full(run, drawn, y):
    start = {ENEMY_SHOTS: 1, ENEMY_SHOTS + ANIM_TIME: 9, DRAW_COUNTS + 1: drawn}
    start |= words({ENEMY_SHOTS + 5: 0x100, ENEMY_SHOTS + 8: 0x1F0, 0x1E5D: 0x80, 0x1E60: 0x100})
    assert run("goliath_lobbed_shot_fly", start, ENEMY_SHOTS, far=True)[ENEMY_SHOTS + 8] == y
