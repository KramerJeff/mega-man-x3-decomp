from collections import defaultdict

from tools.trace import call_targets, successors

A8, B, X, Y, C, Z, N, V = (1 << i for i in range(8))
A = A8 | B
ZN = Z | N
SCRATCH_END = 0x20
EVERYTHING = 0xFF
PAGE, BANK = 1 << 8, 1 << 9
LOADS = {"LDA": "a", "LDX": "x", "LDY": "y"}
READS_A = {"STA", "ADC", "SBC", "CMP", "AND", "ORA", "EOR", "BIT", "TSB", "TRB"}
SHIFTS = {"ASL": 0, "LSR": 0, "ROL": C, "ROR": C}
BRANCHES = {"BCC": C, "BCS": C, "BEQ": Z, "BNE": Z, "BMI": N, "BPL": N, "BVC": V, "BVS": V}
SIMPLE = {
    "CLC": (0, C), "SEC": (0, C), "CLV": (0, V), "XBA": (0, ZN), "TCD": (A, ZN), "TDC": (0, A | ZN),
    "TSC": (0, A | ZN), "TCS": (A, 0), "TXS": (X, 0), "TSX": (0, X | ZN), "TXY": (X, Y | ZN), "TYX": (Y, X | ZN),
    "INX": (X, X | ZN), "DEX": (X, X | ZN), "INY": (Y, Y | ZN), "DEY": (Y, Y | ZN), "CPX": (X, C | ZN), "CPY": (Y, C | ZN),
    "STX": (X, 0), "STY": (Y, 0), "MVN": (A | X | Y, A | X | Y), "MVP": (A | X | Y, A | X | Y),
    "PLX": (0, X | ZN), "PLY": (0, Y | ZN), "PLB": (0, ZN), "PLD": (0, ZN),
}


def _index(mode):
    if mode in ("direct_x", "direct_x_indirect", "absolute_x", "long_x", "absolute_x_indirect"):
        return X
    if mode in ("direct_y", "direct_indirect_y", "direct_indirect_long_y", "absolute_y", "stack_relative_indirect_y"):
        return Y
    return 0


def effect(instr, m8, x8, whole=False):
    mn = instr.mnemonic
    a = A8 if m8 else A
    reads = _index(instr.mode)
    if mn in SIMPLE:
        more, writes = SIMPLE[mn]
        return reads | more, writes
    if mn in LOADS:
        return reads, {"LDA": a, "LDX": X, "LDY": Y}[mn] | ZN
    if mn == "AND" and instr.mode == "immediate_m":
        return (A8 if instr.operand & 0xFF else 0) | (B if instr.operand & 0xFF00 and not m8 else 0), a | ZN
    if mn in ("AND", "ORA", "EOR"):
        return reads | a, a | ZN
    if mn in ("ADC", "SBC"):
        return reads | a | C, a | ZN | C | V
    if mn == "CMP":
        return reads | a, ZN | C
    if mn == "BIT":
        return reads | a, Z if instr.mode.startswith("immediate") else ZN | V
    if mn in ("TSB", "TRB"):
        return reads | a, Z
    if mn == "STA":
        in_scratch = not whole and instr.mode == "absolute" and instr.operand < SCRATCH_END
        return reads | (A8 if in_scratch else a), 0
    if mn in SHIFTS:
        on_a = instr.mode == "accumulator"
        return reads | SHIFTS[mn] | (a if on_a else 0), (a if on_a else 0) | ZN | C
    if mn in ("INC", "DEC"):
        on_a = instr.mode == "accumulator"
        return reads | (a if on_a else 0), (a if on_a else 0) | ZN
    if mn in ("TAX", "TAY"):
        return A8 if x8 else A, (X if mn == "TAX" else Y) | ZN
    if mn in ("TXA", "TYA"):
        return X if mn == "TXA" else Y, a | ZN
    if mn == "PLA":
        return 0, a | ZN
    if mn in BRANCHES:
        return BRANCHES[mn], 0
    if mn in ("REP", "SEP"):
        bits = instr.operand or 0
        return reads, (C if bits & 1 else 0) | (Z if bits & 2 else 0) | (V if bits & 0x40 else 0) | (N if bits & 0x80 else 0)
    return reads, 0


def _bodies(cm, starts):
    edges = {a: [d for d, is_call in successors(cm, i) if not is_call and d in cm.instrs] for a, i in cm.instrs.items()}
    bodies = {}
    for start in starts:
        seen = set()
        work = [start]
        while work:
            addr = work.pop()
            if addr not in seen and addr in cm.instrs and (addr == start or addr not in starts):
                seen.add(addr)
                work.extend(edges[addr])
        bodies[start] = seen
    return edges, bodies


def _settle(places, step):
    work = set(places)
    while work:
        work.update(step(work.pop()))


def live_outputs(cm, starts, leaks=(), fixed=None):
    out = live_registers(cm, starts, leaks, fixed)[1]
    return {start: _names(out[start]) for start in starts}


HALVES = {"PHK": 1, "PEA": 2, "PEI": 2, "PER": 2}
MOVES = {"TCD": PAGE, "MVN": BANK, "MVP": BANK}


def _pushed(instr, m8, x8, changed):
    mn, at = instr.mnemonic, instr.addr
    if mn == "PHA":
        parts = (A8,) if m8 else (B, A8)
    elif mn in ("PHX", "PHY"):
        parts = (X if mn == "PHX" else Y,) * (1 if x8 else 2)
    elif mn == "PHP":
        parts = (C | ZN | V,)
    elif mn in ("PHB", "PHD"):
        parts = (BANK,) if mn == "PHB" else (PAGE, PAGE)
    else:
        return ((0, EVERYTHING, frozenset()),) * HALVES.get(mn, 0)
    return tuple((part, part & changed, frozenset([(at, part)])) for part in parts)


def _pulled(instr, m8, x8):
    mn = instr.mnemonic
    if mn == "PLA":
        return (A8,) if m8 else (A8, B)
    if mn in ("PLX", "PLY"):
        return (X if mn == "PLX" else Y,) * (1 if x8 else 2)
    if mn == "PLP":
        return (C | ZN | V,)
    return {"PLB": (BANK,), "PLD": (PAGE, PAGE)}.get(mn, ())


def _after(instr, flags, state, callees, done):
    changed, stack = state
    pulls = _pulled(instr, *flags)
    pairs = []
    if pulls:
        got = 0
        for part in pulls:
            if stack is None or not stack:
                stack = None
                got |= part
                continue
            origin, was, sites = stack[-1]
            stack = stack[:-1]
            pairs += [(site, saved, part) for site, saved in sites]
            if origin == part and part:
                got |= was
            else:
                got |= part
        whole = _held_bits(pulls)
        extra = ZN if instr.mnemonic != "PLP" else 0
        return (changed & ~whole | got | extra, stack), pairs
    pushes = _pushed(instr, *flags, changed)
    if pushes:
        return (changed, None if stack is None else stack + pushes), pairs
    if instr.mnemonic in ("JSR", "JSL"):
        for callee in callees:
            changed |= done.get(callee, 0)
        return (changed if callees else EVERYTHING, stack), pairs
    if instr.mnemonic in ("TCS", "TXS"):
        return (changed, None), pairs
    return (changed | effect(instr, *flags)[1] | (A if instr.mnemonic == "XBA" else 0) | MOVES.get(instr.mnemonic, 0), stack), pairs


def _held_bits(parts):
    held = 0
    for part in parts:
        held |= part
    return held


def _joined(one, other):
    if one is None:
        return other
    changed = one[0] | other[0]
    if one[1] is None or other[1] is None or len(one[1]) != len(other[1]):
        return changed, None
    return changed, tuple((a[0] if a[0] == b[0] else 0, a[1] | b[1] if a[0] == b[0] else EVERYTHING, a[2] | b[2]) for a, b in zip(one[1], other[1]))


def follow_stack(cm, starts, fixed=None):
    fixed = fixed or {}
    callees = {a: [c for c in call_targets(cm, i) if c in cm.instrs] for a, i in cm.instrs.items() if i.mnemonic in ("JSR", "JSL")}
    routines = set(starts) | {c for found in callees.values() for c in found}
    edges, bodies = _bodies(cm, routines)
    done = dict.fromkeys(routines, 0) | fixed
    users = defaultdict(set)
    for start, body in bodies.items():
        for addr in body:
            for callee in (*callees.get(addr, ()), *(d for d in edges[addr] if d in routines and d not in body)):
                users[callee].add(start)
    pairs = defaultdict(set)
    unknown = set()

    def run(start):
        states = {start: (0, ())}
        work = [start]
        ends = 0
        while work:
            addr = work.pop()
            instr = cm.instrs[addr]
            if instr.mnemonic == "PLP" and not states[addr][1]:
                unknown.add(addr)
            state, found = _after(instr, cm.flags[addr], states[addr], callees.get(addr, ()), done)
            for site, saved, part in found:
                pairs[site].add((addr, saved, part))
            if instr.mnemonic in ("RTS", "RTL"):
                ends |= state[0]
            for dest in edges[addr]:
                if dest not in bodies[start]:
                    ends |= state[0] | done.get(dest, EVERYTHING)
                    continue
                joined = _joined(states.get(dest), state)
                if joined != states.get(dest):
                    states[dest] = joined
                    work.append(dest)
        return ends

    def step(start):
        if start in fixed or start not in cm.instrs:
            return set()
        value = run(start) | done[start]
        if value == done[start]:
            return set()
        done[start] = value
        return users[start]

    _settle(routines, step)
    restores = {pull for found in pairs.values() for pull, _, _ in found if cm.instrs[pull].mnemonic == "PLP"} - unknown
    return done, pairs, restores


def written_registers(cm, starts, fixed=None):
    done, _, _ = follow_stack(cm, starts, fixed)
    return {start: done[start] for start in starts if start in cm.instrs}


def _saved(pairs, edges, addr, later):
    read = 0
    for pull, saved, part in pairs.get(addr, ()):
        wanted = _held_bits(later[dest] for dest in edges[pull])
        if wanted & part or part & (PAGE | BANK) and saved != part:
            read |= wanted & saved if saved == part else saved
    return read


def live_registers(cm, starts, leaks=(), fixed=None, whole=False):
    callees = {a: [c for c in call_targets(cm, i) if c in cm.instrs] for a, i in cm.instrs.items() if i.mnemonic in ("JSR", "JSL")}
    routines = set(starts) | {c for found in callees.values() for c in found}
    edges, bodies = _bodies(cm, routines)
    effects = {a: effect(i, *cm.flags[a], whole) for a, i in cm.instrs.items()}
    callers = defaultdict(set)
    before = defaultdict(set)
    owners = defaultdict(set)
    for start, body in bodies.items():
        for addr in body:
            owners[addr].add(start)
    for addr, found in callees.items():
        for callee in found:
            callers[callee].add(addr)
    for addr, found in edges.items():
        for dest in found:
            before[dest].add(addr)
    onward = {a: [d for d in found if d in routines and d not in owners[a]] for a, found in edges.items()}
    ends = defaultdict(set)
    for addr, instr in cm.instrs.items():
        if instr.mnemonic in ("RTS", "RTL") or onward[addr]:
            for start in owners[addr]:
                ends[start].add(addr)

    changed_by, pairs, restores = follow_stack(cm, starts, fixed)
    effects |= {addr: (0, C | ZN | V) for addr in restores}
    pushes = defaultdict(set)
    for site, found in pairs.items():
        for pull, _, _ in found:
            for dest in edges[pull]:
                pushes[dest].add(site)
    kills = _kills(cm, edges, effects, callees, callers, before, changed_by)
    kills |= {start: kills[start] & changed for start, changed in changed_by.items() if start in kills}
    needs = _needs(cm, edges, effects, callees, callers, before, kills, leaks, pairs, pushes)
    live = dict.fromkeys(cm.instrs, 0)
    out = dict.fromkeys(routines, 0)

    def hand_back(routine, later):
        if not later & ~out[routine]:
            return set()
        out[routine] |= later
        return ends[routine]

    def step(addr):
        changed = set()
        returned = _held(owners[addr], out)
        later = returned if cm.instrs[addr].mnemonic in ("RTS", "RTL") else 0
        for dest in edges[addr]:
            if dest in onward[addr]:
                later |= needs[dest] | (returned & ~kills[dest])
                changed |= hand_back(dest, returned)
            else:
                later |= live[dest]
        if addr in callees:
            for callee in callees[addr]:
                changed |= hand_back(callee, later)
            value = _through(callees[addr], {} if addr in leaks else needs, kills, later) | effects[addr][0]
        else:
            reads, writes = effects[addr]
            value = reads | _swapped(cm.instrs[addr], later & ~writes) | _saved(pairs, edges, addr, live)
        value |= live[addr]
        if value != live[addr]:
            live[addr] = value
            changed |= before[addr] | pushes.get(addr, set())
        return changed

    _settle(cm.instrs, step)
    given = {}
    for addr, found in callees.items():
        later = 0
        for dest in edges[addr]:
            later |= needs[dest] | _held(owners[addr], out) & ~kills[dest] if dest in onward[addr] else live[dest]
        touched = _held_bits(changed_by.get(callee, EVERYTHING) for callee in found) if found else EVERYTHING
        given[addr] = _through(found, {} if addr in leaks else needs, kills, later & touched)
    return given, {start: out[start] for start in starts}, needs, kills


def _held(starts, out):
    held = 0
    for start in starts:
        held |= out[start]
    return held


def _swapped(instr, bits):
    if instr.mnemonic != "XBA":
        return bits
    return bits & ~A | (A8 if bits & B else 0) | (B if bits & A8 else 0)


def _through(callees, needs, kills, later):
    if not callees:
        return later
    value = 0
    for callee in callees:
        value |= needs.get(callee, 0) | (later & ~kills[callee])
    return value


def _needs(cm, edges, effects, callees, callers, before, kills, leaks, pairs, pushes):
    needs = dict.fromkeys(cm.instrs, 0)

    def step(addr):
        later = 0
        for dest in edges[addr]:
            later |= needs[dest]
        reads, writes = effects[addr]
        value = reads | (_through(callees[addr], {} if addr in leaks else needs, kills, later) if addr in callees else _swapped(cm.instrs[addr], later & ~writes) | _saved(pairs, edges, addr, needs))
        if value == needs[addr]:
            return set()
        needs[addr] = value
        return before[addr] | callers.get(addr, set()) | pushes.get(addr, set())

    _settle(cm.instrs, step)
    return needs


def _kills(cm, edges, effects, callees, callers, before, changed_by):
    must = dict.fromkeys(cm.instrs, EVERYTHING)

    def step(addr):
        mnemonic = cm.instrs[addr].mnemonic
        if mnemonic in ("RTS", "RTL", "PLP"):
            value = 0
        else:
            found = edges[addr]
            value = EVERYTHING
            for dest in found:
                value &= must[dest]
            value = _swapped(cm.instrs[addr], value) | effects[addr][1]
            if callees.get(addr):
                done = EVERYTHING
                for callee in callees[addr]:
                    done &= must[callee] & changed_by.get(callee, EVERYTHING)
                value |= done
        if value == must[addr]:
            return set()
        must[addr] = value
        return before[addr] | callers.get(addr, set())

    _settle(cm.instrs, step)
    return must


def _names(bits):
    names = set()
    if bits & B:
        names.add("OUT_A" if bits & A8 else "OUT_A_HIGH")
    elif bits & A8:
        names.add("OUT_A8")
    for bit, name in ((X, "OUT_X"), (Y, "OUT_Y"), (C, "OUT_CARRY"), (Z, "OUT_ZERO"), (N, "OUT_NEGATIVE"), (V, "OUT_OVERFLOW")):
        if bits & bit:
            names.add(name)
    return names
