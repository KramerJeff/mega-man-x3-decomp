from collections import defaultdict
from dataclasses import dataclass, field
from typing import NamedTuple

from tools.cx4_decode import decode
from tools.rom import fmt_addr, snes_to_pc

PAGE = 0x100
FAR = 0x200
PC_REGISTER = 0x20
PAGE_REGISTER = 0x28


class PageRegister(NamedTuple):
    low: int
    high: int
    site: int

    @property
    def page(self):
        return None if self.low is None or self.high is None else self.high << 8 | self.low


UNKNOWN = PageRegister(None, 0, None)


@dataclass
class Cx4Trace:
    start: int
    words: int
    ops: dict = field(default_factory=dict)
    entries: set = field(default_factory=set)
    targets: dict = field(default_factory=dict)
    page_sites: dict = field(default_factory=dict)
    stops: list = field(default_factory=list)

    @property
    def reached(self):
        return set(self.ops)

    @property
    def labels(self):
        return self.entries | set(self.targets.values()) | set(self.page_sites.values())

    def address(self, word):
        return self.start + 2 * word


def _set_page(op, at, state):
    name = op.macro.name
    if name == "page":
        return PageRegister(op.values[0], state.high, at)
    if name == "page_high":
        return PageRegister(state.low, op.values[0] & 0x7F, state.site)
    if name == "load_page_imm":
        return PageRegister(op.values[0], 0, at)
    if name == "load_page" or name == "store" and op.values[0] == PAGE_REGISTER:
        return PageRegister(None, None, None)
    if name == "clear":
        return PageRegister(0, 0, None)
    return state


def _is_flow(name, kind):
    return name == kind or name.startswith(kind + "_")


def trace_cx4(rom, program):
    first = snes_to_pc(program.at)
    trace = Cx4Trace(program.at, program.words, entries={(e - program.at) // 2 for e in program.entries})
    seen = set()
    found = defaultdict(set)
    page_uses = defaultdict(set)
    exits = defaultdict(set)
    waiting = defaultdict(set)
    stops = set()
    work = [(e, UNKNOWN, None) for e in sorted(trace.entries)]

    def go(at, target, state, routine):
        if 0 <= target < program.words:
            work.append((target, state, routine))
        else:
            stops.add(at)

    def step_over(at, state, routine, count=1):
        after = at + count
        if at // PAGE == after // PAGE:
            go(at, after, state, routine)
        elif state.page is None:
            stops.add(at)
        else:
            target = state.page * PAGE + after % PAGE
            if state.site is not None:
                page_uses[state.site].add(target)
            go(at, target, state, routine)

    while work:
        at, state, routine = item = work.pop()
        if item in seen:
            continue
        seen.add(item)
        if at not in trace.ops:
            offset = first + 2 * at
            word = int.from_bytes(rom[offset:offset + 2], "little")
            op = decode(word)
            if op is None:
                raise ValueError(f"{fmt_addr(trace.address(at))}: ${word:04X} is not a Cx4 instruction")
            trace.ops[at] = op
        op = trace.ops[at]
        name = op.macro.name
        if name == "stop":
            continue
        if name == "return":
            exits[routine].add(state)
            for caller, caller_routine in waiting[routine]:
                step_over(caller, state, caller_routine)
            continue
        if name == "store" and op.values[0] == PC_REGISTER:
            stops.add(at)
            continue
        jumps, calls = _is_flow(name, "jump"), _is_flow(name, "call")
        if not jumps and not calls:
            after = _set_page(op, at, state)
            step_over(at, after, routine)
            if name.startswith("skip_"):
                step_over(at, after, routine, 2)
            continue
        far = bool(op.macro.base & FAR)
        page = state.page if far else at // PAGE
        if page is None or page * PAGE + op.values[0] >= program.words:
            stops.add(at)
            continue
        target = page * PAGE + op.values[0]
        found[at].add(target)
        if far and state.site is not None:
            page_uses[state.site].add(target)
        if calls:
            callee = (target, state)
            waiting[callee].add((at, routine))
            work.append((target, state, callee))
            for left in exits[callee]:
                step_over(at, left, routine)
        else:
            go(at, target, state, routine)
        if name not in ("jump", "jump_far", "call", "call_far"):
            step_over(at, state, routine)
    for at, targets in found.items():
        trace.targets[at] = min(targets)
        if len(targets) > 1:
            stops.add(at)
    trace.page_sites = {site: min(targets) for site, targets in page_uses.items()}
    trace.stops = sorted(stops)
    return trace
