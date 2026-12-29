from tools.facts import Facts, Op
from tools.logged import MANY, Logged, load_logged, merge, save_logged


def op(m8=1, x8=1, db=6, dps=(0,)):
    return Op({m8}, {x8}, {db}, set(dps), 0, 0, 0, 0)


def facts(ops):
    return Facts(ops=ops)


def test_a_run_of_instructions_is_one_line(tmp_path):
    logged = merge({}, facts({0x8000: op(), 0x8002: op(), 0x8005: op()}))
    save_logged(tmp_path / "logged.txt", logged)
    assert (tmp_path / "logged.txt").read_text() == "008000 1 1 06 0000 23\n"


def test_a_run_ends_when_the_registers_change_or_code_is_missing(tmp_path):
    logged = merge({}, facts({0x8000: op(), 0x8002: op(m8=0), 0x8009: op(m8=0)}))
    save_logged(tmp_path / "logged.txt", logged)
    assert (tmp_path / "logged.txt").read_text() == (
        "008000 1 1 06 0000 -\n008002 0 1 06 0000 -\n008009 0 1 06 0000 -\n"
    )


def test_round_trip(tmp_path):
    ops = {0x8000: op(), 0x8002: op(m8=0, dps=(0, 0xAE8)), 0x7E2000: op(dps=(1, 2, 3))}
    logged = merge({}, facts(ops))
    save_logged(tmp_path / "logged.txt", logged)
    assert load_logged(tmp_path / "logged.txt") == logged
    assert logged[0x7E2000].dps == MANY


def test_merge_joins_what_each_log_saw():
    logged = merge(merge({}, facts({0x8000: op()})), facts({0x8000: op(m8=0, db=0x7E, dps=(1,))}))
    assert logged[0x8000] == Logged(frozenset({0, 1}), frozenset({1}), frozenset({6, 0x7E}), frozenset({0, 1}))


def test_many_direct_pages_stay_many():
    many = merge({}, facts({0x8000: op(dps=(1, 2, 3))}))
    assert merge(many, facts({0x8000: op()}))[0x8000].dps == MANY
