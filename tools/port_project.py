import hashlib
import pickle
from bisect import bisect_left, bisect_right
from dataclasses import dataclass, field
from pathlib import Path

import yaml

from tools.emit import all_data_names
from tools.hints import load_project_hints
from tools.layout import project_layout
from tools.live_out import A, EVERYTHING, V, ZN, live_outputs
from tools.name_queue import routine_starts
from tools.play_shifted import frame_movies
from tools.port import Routine, return_kinds
from tools.rom import ROOT, canonical, load_rom, rom_path, snes_to_pc
from tools.structs import load_project_structs
from tools.symbols import load_symbols
from tools.trace import successors, trace_project

ROOT = Path(ROOT)
CACHE = ROOT / "build" / "port" / "project.pickle"
WAITS = {"task_yield": False, "task_yield_if_late": False, "task_wait": True, "task_wait_long": True}
ENDS = "task_end"
SWAPS_STACKS = {"task_yield": A, "task_wait": A, "task_wait_long": A, "task_yield_if_late": A | ZN | V, "scheduler": EVERYTHING, "task_end": EVERYTHING}
DATA_BANK = 0x06
TABLE_SLACK = 2
INDEXED = ("absolute_x", "absolute_y", "long_x", "absolute_x_indirect")
PUSHES = ("PHA", "PHX", "PHY", "PEA", "PEI", "PER", "PHD")
PULLS = ("PLA", "PLX", "PLY", "PLD")
LEAKS = ROOT / "config" / "port.yaml"
FACTS = ROOT / "build" / "facts"


@dataclass
class Project:
    routines: list
    names: dict
    code: set
    bodies: dict
    files: dict
    hits: dict
    jumps: dict = field(default_factory=dict)
    reads_rom: set = field(default_factory=set)
    table_ends: dict = field(default_factory=dict)
    ram_code: list = field(default_factory=list)


def load_leaks(path):
    listed = yaml.safe_load(Path(path).read_text(encoding="utf-8")) or {}
    return {int(at.replace("$", "").replace(":", ""), 16) for at in listed.get("leaks", ())}


def header_names(ram, fields, labels):
    names = {}
    found = [(name.upper(), at & 0x1FFFF) for at, name in ram.items()]
    found += list(fields.items()) + [(name.upper(), at) for at, name in labels.items()]
    for name, value in found:
        if names.setdefault(name, value) != value:
            raise ValueError(f"{name} stands for both ${names[name]:X} and ${value:X}")
    return names


def choose_movies(hits, routines, limit, lengths=None):
    lengths = lengths or {}
    left = set(routines)
    chosen = []
    while len(chosen) < limit:
        best = max(sorted(hits), key=lambda name: (len(hits[name] & left), -lengths.get(name, 0)))
        if chosen and not hits[best] & left:
            break
        chosen.append(best)
        left -= hits[best]
        if not left:
            break
    return chosen


def missed(project, name, covered):
    return [at for at in project.bodies[name] if not covered[snes_to_pc(at)]]


def _body(cm, start, starts):
    seen = set()
    work = [start]
    while work:
        addr = work.pop()
        if addr in seen or addr not in cm.instrs or addr != start and addr in starts:
            continue
        seen.add(addr)
        work.extend(dest for dest, is_call in successors(cm, cm.instrs[addr]) if not is_call)
    return tuple(sorted(seen))


def never_entered(cm):
    entered = {dest for instr in cm.instrs.values() for dest, _ in successors(cm, instr)}
    return set(cm.instrs) - entered


def may_wait(cm, starts, waiting):
    callers = {}
    for start in starts:
        for addr in _body(cm, start, starts):
            for dest, _ in successors(cm, cm.instrs[addr]):
                if dest in starts and dest != start:
                    callers.setdefault(dest, set()).add(start)
    found = set()
    work = list(waiting)
    while work:
        for caller in callers.get(work.pop(), ()):
            if caller not in found and caller not in waiting:
                found.add(caller)
                work.append(caller)
    return found


def _calls_with_own_page(cm, start, starts):
    seen = set()
    found = set()
    work = [(start, True, ())]
    while work:
        state = work.pop()
        addr, own, pushed = state
        if state in seen or addr not in cm.instrs or len(pushed) > 12:
            continue
        seen.add(state)
        if addr != start and addr in starts:
            if own:
                found.add(addr)
            continue
        name = cm.instrs[addr].mnemonic
        before = own
        if name in PUSHES:
            pushed += (name == "PHD" and own,)
        elif name in PULLS:
            own = own if name != "PLD" else bool(pushed) and pushed[-1]
            pushed = pushed[:-1]
        elif name == "TCD":
            own = False
        for dest, is_call in successors(cm, cm.instrs[addr]):
            if not is_call:
                work.append((dest, own, pushed))
            elif before and dest in starts:
                found.add(dest)
    return found - {start}


def _spread(found, unseen, sources, combine):
    changed = True
    while changed:
        changed = False
        for start in unseen:
            known = [found[at] for at in sources.get(start, ()) if found[at]]
            pages = tuple(sorted(combine(*map(set, known)))) if known else ()
            changed |= not set(pages) <= set(found[start])
            found[start] = tuple(sorted({*found[start], *pages}))


def find_pages(cm, starts, known, logged):
    found = {start: {known[start]} if start in known else set(logged.get(start, ())) for start in starts}
    unseen = {start for start in starts if not found[start]}
    calls = {start: _calls_with_own_page(cm, start, starts) for start in starts}
    for start in starts:
        for at in _body(cm, start, starts):
            for dest, _ in successors(cm, cm.instrs[at]):
                if dest in unseen and dest != start:
                    found[dest] |= set(logged.get(at, ()))
    found = {start: tuple(sorted(pages)) for start, pages in found.items()}
    callers = {}
    for start, dests in calls.items():
        for dest in dests:
            callers.setdefault(dest, set()).add(start)
    _spread(found, {start for start in unseen if not found[start]}, callers, set().union)
    _spread(found, {start for start in unseen if not found[start]}, calls, set.intersection)
    owners = {}
    for start in starts:
        for at in _body(cm, start, starts):
            owners.setdefault(at, set()).add(start)
    shared = {start: set().union(*(owners[at] for at in _body(cm, start, starts))) - {start} for start in unseen if not found[start]}
    _spread(found, set(shared), shared, set().union)
    return found


def movie_logs(folder, movies):
    logs = {}
    for stem in (movie.stem for movie in movies):
        found = [folder / f"{stem}.log", *sorted(folder.glob(f"{stem}.*.log"))]
        logs[stem] = next((path for path in found if path.is_file()), None)
        if logs[stem] is None:
            raise FileNotFoundError(f"no log of {stem}; run python -m tools.play movies/{stem}.txt")
    return logs


def _read_log(path):
    with open(path, encoding="ascii") as file:
        lines = file.readlines()
    pages = {int(line[3:9], 16): {int(page, 16) for page in line.split()[5].split(";")} for line in lines if line.startswith("op ")}
    reads = {(int(start, 16), int(length), int(site, 16)) for _, start, length, site in (line.split() for line in lines if line.startswith("read "))}
    return pages, reads


def _hits(folder, movies, starts):
    names = {path: name for name, path in movie_logs(folder, frame_movies(movies)).items()}
    found = {}
    pages = {}
    reads = set()
    for path in sorted(folder.glob("*.log")):
        seen, read = _read_log(path)
        reads |= read
        if path in names:
            found[names[path]] = set(seen) & set(starts)
        for at, page in seen.items():
            pages.setdefault(at, set()).update(page)
    return found, reads, pages


def rom_readers(cm, bodies, sites):
    found = set(sites)
    for body in bodies.values():
        modes = {cm.instrs[at].mode for at in body if at in sites}
        indexed = [at for at in body if cm.instrs[at].mode in ("absolute_x", "absolute_y")]
        found.update(at for at in indexed if cm.instrs[at].mode in modes or isinstance(cm.data_bank.get(at), int) and cm.data_bank[at] != DATA_BANK)
    return found


def _data_base(cm, at):
    instr = cm.instrs[at]
    if instr.mode in INDEXED and instr.operand & 0xFFFF >= 0x8000:
        bank = at >> 16 if instr.mode == "absolute_x_indirect" else cm.data_bank.get(at, DATA_BANK)
        return instr.operand if instr.mode == "long_x" else (DATA_BANK if bank is None else bank) << 16 | instr.operand
    return None


def table_ends(cm, bodies, labels, reads):
    ordered = sorted(labels)
    code = sorted(cm.instrs)
    crossed = {}
    for start, length, site in reads:
        base = _data_base(cm, site) if site in cm.instrs else None
        crossed[base] = max(crossed.get(base, 0), start + length)
    ends = {}
    for body in bodies.values():
        bases = {at: base for at in body if (base := _data_base(cm, at)) is not None}
        for at, base in bases.items():
            root = labels[ordered[max(bisect_right(ordered, base + TABLE_SLACK) - 1, 0)]] + "_"
            place = max(base + TABLE_SLACK, crossed.get(base, 0) - 1)
            end = next((x for x in ordered[bisect_right(ordered, place):] if x not in bases.values() and not labels[x].startswith(root)), None)
            stop = bisect_right(code, max(base, crossed.get(base, 0) - 1))
            found = [x for x in (end, code[stop] if stop < len(code) else None) if x is not None]
            if found:
                ends[at] = max(ends.get(at, 0), min(found))
    return ends


def _files(layout, routines):
    pieces = sorted(layout, key=lambda piece: piece.start)
    keys = [piece.start for piece in pieces]
    found = {}
    for routine in routines:
        at = routine.address
        place = bisect_right(keys, at) - 1
        piece = pieces[place] if place >= 0 else None
        inside = piece is not None and piece.start <= at < piece.end
        found[routine.name] = piece.path if inside else f"bank_{at >> 16:02X}.asm"
    return found


def swaps_stacks(named):
    return {named[name]: bits for name, bits in SWAPS_STACKS.items() if name in named}


def _read_project():
    rom = load_rom(rom_path())
    cm = trace_project(rom, str(ROOT))
    symbols = load_symbols(str(ROOT / "symbols"))
    structs = load_project_structs(str(ROOT))
    starts = routine_starts(cm) | never_entered(cm) | {at for at in symbols.rom if at in cm.instrs}
    named = {symbols.name_for(start): start for start in starts}
    outputs = live_outputs(cm, starts, load_leaks(LEAKS), swaps_stacks(named))
    kinds = return_kinds(cm, starts)
    tasks = dict.fromkeys(may_wait(cm, starts, {named[name] for name in WAITS}), "may_wait")
    tasks |= {named[name]: "waits" for name in WAITS} | {named[ENDS]: "ends"}
    wide = {c.addr for c in cm.mixed_flags if c.first[1] != c.second[1]}
    hits, reads, logged = _hits(FACTS, ROOT / "movies", starts)
    pages = find_pages(cm, starts, {at: page for at in starts if isinstance(page := cm.direct_page.get(at), int)}, logged)
    routines = []
    for start in sorted(starts):
        m, x = cm.flags[start]
        routines.append(Routine(symbols.name_for(start), start, m, x, cm.data_bank.get(start), kinds[start], frozenset(outputs[start]), pages[start], tasks.get(start, "none"), WAITS.get(symbols.name_for(start), False), x and start in wide))
    fields = {field.name: field.offset for struct in structs.values() for field in struct.all_fields()}
    labels = {at: name for at, name in symbols.rom.items() if at not in starts}
    labels |= {at: symbols.name_for(at) for at in never_entered(cm)}
    labels |= all_data_names(rom, cm, symbols, structs, starts - set(cm.not_routines))
    jumps = {at: tuple(targets) for at, targets in cm.indirect_targets.items() if at in cm.instrs}
    bodies = {symbols.name_for(a): _body(cm, a, starts) for a in starts}
    ends = table_ends(cm, bodies, labels, reads)
    return Project(
        routines, header_names(symbols.ram, fields, labels), set(cm.instrs), bodies,
        _files(project_layout(str(ROOT), symbols), routines), hits, jumps, rom_readers(cm, bodies, {site for _, _, site in reads}), ends,
        [(canonical(b.source), b.run, b.size) for b in load_project_hints(str(ROOT)).ram_code],
    )


def _stamp():
    paths = [*(ROOT / "symbols").glob("*.txt"), *(ROOT / "config").iterdir(), *(ROOT / "tools").glob("*.py"), *FACTS.glob("*.log")]
    text = "".join(f"{path}{path.stat().st_mtime_ns}" for path in sorted(paths))
    return hashlib.sha1(text.encode()).hexdigest()


def load_project(cache=CACHE):
    stamp = _stamp()
    if cache.is_file():
        kept, project = pickle.loads(cache.read_bytes())
        if kept == stamp:
            return project
    project = _read_project()
    cache.parent.mkdir(parents=True, exist_ok=True)
    made = cache.with_suffix(f".{hashlib.sha1(stamp.encode()).hexdigest()[:8]}")
    made.write_bytes(pickle.dumps((stamp, project)))
    made.replace(cache)
    return project
