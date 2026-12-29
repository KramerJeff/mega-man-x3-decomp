from tools.carry_names import Shape, alike, both_ways, pair_near, pair_routines, shape_of, votes, without_bare_dispatchers
from tools.trace import CodeMap
from tools.decode import decode


def code_map(rom, starts, m8=True, x8=True):
    cm = CodeMap.empty()
    cm.seeds = set(starts)
    for start in starts:
        addr = start
        while addr not in cm.instrs:
            instr = decode(rom, addr & 0x7FFF, addr, m8, x8)
            cm.instrs[addr] = instr
            addr += instr.size
            if instr.mnemonic in ("RTS", "JMP"):
                break
    return cm


def place(*parts):
    rom = bytearray(0x8000)
    for at, text in parts:
        data = bytes.fromhex(text)
        rom[at : at + len(data)] = data
    return bytes(rom)


LONG = "A512 F003 8D0010 C907 D002 A900 20{} E610 60"
SMALL = "A901 60"


def games():
    old = place((0x000, LONG.format("0081")), (0x100, SMALL), (0x200, SMALL))
    new = place((0x010, LONG.format("0083").replace("0010", "0011")), (0x300, SMALL), (0x400, SMALL))
    return (code_map(old, [0x8000, 0x8100, 0x8200]), old), (code_map(new, [0x8010, 0x8300, 0x8400]), new)


def test_the_shape_hides_addresses_and_places_branches_by_step():
    (cm, rom), _ = games()
    shape = shape_of(cm, rom, 0x8000, cm.seeds)
    assert isinstance(shape, Shape)
    assert shape.steps[0] == (0xA5, 0x12)
    assert shape.steps[1] == (0xF0, 3)
    assert shape.steps[2] == (0x8D, None)
    assert shape.at[0] == 0x8000
    assert shape.fixed >= 14


def test_a_branch_to_another_routine_is_hidden():
    rom = place((0, "80 0E"), (0x10, SMALL))
    cm = code_map(rom, [0x8010])
    cm.instrs[0x8000] = decode(rom, 0, 0x8000, True, True)
    assert shape_of(cm, rom, 0x8000, {0x8000, 0x8010}).steps == ((0x80, None),)


def test_small_routines_pair_through_their_caller():
    old, new = games()
    pairs = pair_routines(old, new)
    assert pairs == {0x8000: 0x8010, 0x8100: 0x8300, 0x8200: 0x8400}


def test_a_small_routine_nobody_calls_and_nothing_brackets_is_left_out():
    old = place((0x000, SMALL), (0x100, SMALL))
    new = place((0x000, SMALL), (0x100, SMALL), (0x200, SMALL))
    first = (code_map(old, [0x8000, 0x8100]), old)
    second = (code_map(new, [0x8000, 0x8100, 0x8200]), new)
    assert pair_routines(first, second) == {}


def test_paired_code_votes_for_the_addresses_it_uses():
    old, new = games()
    found = votes(old, new, {0x8000: 0x8010})
    assert found[0x7E1000] == {0x7E1100: 1}


def test_a_name_goes_over_only_when_both_sides_agree():
    assert both_ways({1: {5: 3, 6: 1}, 2: {5: 1}, 3: {7: 2}, 4: {8: 1, 9: 1}}) == {1: 5, 3: 7}


def test_the_same_instructions_with_other_numbers_are_near():
    old = place((0x000, LONG.format("0081")), (0x100, SMALL))
    new = place((0x000, LONG.format("0084").replace("C907", "C908")), (0x400, SMALL))
    first, second = (code_map(old, [0x8000, 0x8100]), old), (code_map(new, [0x8000, 0x8400]), new)
    assert pair_routines(first, second) == {}
    exact, near = pair_near(first, second)
    assert near == {0x8000: 0x8000}
    assert exact == {0x8100: 0x8400}


def test_the_most_alike_routine_is_offered():
    grown = LONG.replace("A512", "A512 EAEAEA")
    old = place((0x000, LONG.format("0081")), (0x100, SMALL))
    new = place((0x000, grown.format("0084")), (0x400, SMALL))
    first, second = (code_map(old, [0x8000, 0x8100]), old), (code_map(new, [0x8000, 0x8400]), new)
    found = alike(first, second, {})
    assert found[0x8000][0] == 0x8000
    assert 0.3 < found[0x8000][1] < 1


def dispatchers(states):
    rom = place((0, "A601 7C0381"), (0x103, "0082 1082"), *states)
    cm = code_map(rom, [0x8000, 0x8200, 0x8210])
    cm.indirect_targets = {0x8002: [0x8200, 0x8210]}
    return cm, rom


def test_a_dispatcher_needs_its_states_to_match():
    old = dispatchers([(0x200, SMALL), (0x210, "A902 60")])
    same = dispatchers([(0x200, SMALL), (0x210, "A903 60")])
    other = dispatchers([(0x200, "A904 60"), (0x210, "A905 60")])
    assert without_bare_dispatchers(old, same, {0x8000: 0x8000, 0x8200: 0x8200}) == {0x8000: 0x8000, 0x8200: 0x8200}
    assert without_bare_dispatchers(old, other, {0x8000: 0x8000}) == {}
