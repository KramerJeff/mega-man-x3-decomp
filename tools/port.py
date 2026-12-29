import ctypes
import hashlib
import os
import re
import threading
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from pathlib import Path

from tools.hardware import HARDWARE
from tools.host import HOST_DIR, LAKESNES, LAKESNES_FILES, ROOT, find_clang, run
from tools.rom import snes_to_pc
from tools.trace import successors

PORT = ROOT / "port"
DEFINITION = re.compile(r"^ROUTINE(?:_RETURNS)?\((\w+)(?:,\s*([A-Z0-9_ |]+))?\)\s*\{?\s*(?!;)", re.M)
MESSAGE_BYTES = 900
HANG_SECONDS = 15
JUMP_SITE = 2
READS_ROM = 4
ROM_BYTES = 0x200000
FAR_RETURNS = {"RTL"}
NEAR_RETURNS = {"RTS"}


@dataclass(frozen=True)
class Routine:
    name: str
    address: int
    m: bool
    x: bool
    db: int | None
    returns: str
    outputs: frozenset = frozenset()
    pages: tuple = ()
    task: str = "none"
    takes_a: bool = False
    wide_index: bool = False


@dataclass
class Result:
    name: str
    hits: int = 0
    same: int = 0
    different: int = 0
    endless: int = 0
    outside: int = 0
    tried: int = 0
    message: str = ""


def source_files(sources):
    if isinstance(sources, (str, Path)):
        return sorted(Path(sources).rglob("*.c"))
    return sorted(Path(path) for path in sources)


def find_ported(sources):
    found = {}
    for path in source_files(sources):
        for match in DEFINITION.finditer(path.read_text(encoding="utf-8")):
            name, outputs = match.groups()
            if name in found:
                raise ValueError(f"{name} is written twice; the second is in {path.name}")
            found[name] = (outputs or "0").strip()
    return found


def return_kind(cm, start):
    seen = set()
    work = [start]
    while work:
        addr = work.pop(0)
        if addr in seen or addr not in cm.instrs:
            continue
        seen.add(addr)
        instr = cm.instrs[addr]
        if instr.mnemonic in FAR_RETURNS:
            return "rtl"
        if instr.mnemonic in NEAR_RETURNS:
            return "rts"
        work.extend(dest for dest, is_call in successors(cm, instr) if not is_call)
    return "none"


def return_kinds(cm, starts):
    return {start: return_kind(cm, start) for start in starts}


def write_if_new(path, text):
    if not path.is_file() or path.read_text(encoding="utf-8") != text:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8", newline="\n")


def generate(folder, routines, names, ported):
    known = {r.name for r in routines}
    unknown = sorted(set(ported) - known)
    if unknown:
        raise ValueError(f"not a routine of the ROM: {', '.join(unknown[:10])}")
    write_if_new(folder / "names.h", "".join(f"#define {n} 0x{v:X}u\n" for n, v in sorted((names | {name: at for at, name in HARDWARE.items()}).items())))
    write_if_new(folder / "routines.h", "".join(f"void {r.name}(Game *g);\n" for r in routines))
    stubs = ['#include "game.h"\n']
    rows = ['#include "game.h"', '#include "registry.h"\n', "const RoutineEntry registry[] = {"]
    for number, r in enumerate(routines):
        if r.name not in ported:
            stubs.append(f"void {r.name}(Game *g) {{ g->machine->call(g, {number}u); }}")
        db = -1 if r.db is None else r.db
        outputs = " | ".join(sorted(r.outputs | {ported.get(r.name, "0")} - {"0"})) or "0"
        pages = f"(const uint16_t[]){{{', '.join(f'{page}u' for page in r.pages)}}}, {len(r.pages)}u" if r.pages else "0, 0u"
        run_it = r.name if r.name in ported else "0"
        rows.append(f"{{0x{r.address:06X}u, {int(r.m)}u, {int(r.x)}u, {db}, {int(r.returns == 'rtl')}u, {outputs}, {pages}, TASK_{r.task.upper()}, {int(r.takes_a)}u, {int(r.wide_index)}u, {run_it}}},")
    rows += ["};", f"const uint32_t registry_count = {len(routines)}u;"]
    write_if_new(folder / "stubs.c", "\n".join(stubs) + "\n")
    write_if_new(folder / "registry.c", "\n".join(rows) + "\n")


def _stale(out, inputs):
    return not out.is_file() or any(path.stat().st_mtime > out.stat().st_mtime for path in inputs)


def compile_all(clang, flags, jobs):
    def compile_one(job):
        path, out, warnings, needs = job
        if _stale(out, [path, Path(__file__), *needs]):
            run([clang, *flags, *warnings, "-c", "-o", str(out), str(path)])

    with ThreadPoolExecutor(os.cpu_count()) as pool:
        list(pool.map(compile_one, jobs))


def link(clang, library, outs, exports):
    listed = "\n".join(f'"{out.as_posix()}"' for out in sorted(outs))
    list_file = library.with_name("objects.rsp")
    before = list_file.read_text() if list_file.is_file() else ""
    if listed != before or _stale(library, outs):
        list_file.write_text(listed)
        run([clang, "-shared", "-o", str(library), f"@{list_file}", f"-Wl,/DEF:{exports}", "-Wl,/NOIMPLIB"])


def build_port(folder, sources, routines, names):
    folder = Path(folder)
    made = folder / "gen"
    objects = folder / "obj"
    objects.mkdir(parents=True, exist_ok=True)
    routines = list(routines)
    ported = find_ported(sources)
    generate(made, routines, names, ported)
    clang = find_clang()
    headers = [*(PORT / "include").glob("*.h"), *(PORT / "host").glob("*.h"), *HOST_DIR.glob("*.h"), *made.glob("*.h"), *(PORT / "src").rglob("*.h")]
    flags = ["-std=c11", "-O1", "-D_CRT_SECURE_NO_WARNINGS", f"-I{PORT / 'include'}", f"-I{PORT / 'host'}", f"-I{HOST_DIR}", f"-I{made}", f"-I{PORT / 'src'}", "-isystem", str(LAKESNES)]
    strict = ["-Wall", "-Wextra", "-Werror"]
    apart = ["-Dcx4_run=chip_run"]
    jobs = [(path, objects / f"port_{hashlib.sha1(str(path.resolve()).encode()).hexdigest()[:12]}.o", strict, headers) for path in source_files(sources)]
    jobs += [(path, objects / f"host_{path.stem}.o", [*strict, *apart], headers) for path in (PORT / "host").glob("*.c")]
    jobs += [(path, objects / f"made_{path.stem}.o", strict, headers) for path in made.glob("*.c")]
    jobs += [(path, objects / f"core_{path.stem}.o", ["-w", *apart], []) for path in HOST_DIR.glob("*.c") if path.stem != "api"]
    jobs += [(LAKESNES / f"{name}.c", objects / f"snes_{name}.o", ["-w"], []) for name in LAKESNES_FILES]

    compile_all(clang, flags, jobs)
    library = folder / "port.dll"
    link(clang, library, [job[1] for job in jobs], PORT / "host" / "port.def")
    return Library(library, routines, ported)


@dataclass(frozen=True)
class Library:
    path: Path
    routines: list
    ported: dict


def _load(path):
    lib = ctypes.CDLL(str(path))
    lib.shadow_new.restype = ctypes.c_void_p
    lib.shadow_new.argtypes = [ctypes.c_char_p, ctypes.c_uint32, ctypes.c_uint32]
    lib.shadow_free.argtypes = [ctypes.c_void_p]
    lib.shadow_skip.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    for name in ("shadow_ram", "shadow_covered"):
        getattr(lib, name).restype = ctypes.c_void_p
        getattr(lib, name).argtypes = [ctypes.c_void_p]
    lib.shadow_try.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_char_p, ctypes.POINTER(ctypes.c_uint64), ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32)]
    lib.shadow_ram_code.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
    lib.shadow_current.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint32)]
    lib.shadow_current.restype = ctypes.c_uint32
    lib.shadow_frame.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.shadow_tally.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.POINTER(ctypes.c_uint32), ctypes.c_char_p]
    return lib


class Stuck(RuntimeError):
    def __str__(self):
        return " ".join(str(part) for part in self.args)


class _Watchdog:
    def __init__(self, current, note=None):
        self.current = current
        self.note = note
        self.done = threading.Event()
        self.thread = threading.Thread(target=self.watch, daemon=True)

    def watch(self):
        before = None
        while not self.done.wait(HANG_SECONDS):
            now = self.current()
            if now is not None and now == before:
                os.write(2, f"{now[0]} does not end in C; stopped\n".encode())
                if self.note:
                    Path(self.note).write_text(now[0])
                os._exit(3)
            before = now

    def __enter__(self):
        self.thread.start()

    def __exit__(self, *error):
        self.done.set()


def run_checks(library, rom, steps, only=None, limit=60, kept=None, covered=None, tries=0, seed=1, code=(), jumps=None, reads_rom=(), ends=None, ram_code=(), note=None):
    lib = _load(library.path)
    shadow = lib.shadow_new(rom, len(rom), limit)
    numbers = {i: r.name for i, r in enumerate(library.routines) if r.name in library.ported}
    if only is not None:
        for number, name in numbers.items():
            if name not in only:
                lib.shadow_skip(shadow, number)
    for block in ram_code:
        lib.shadow_ram_code(shadow, *block)
    if tries:
        known = bytearray(ROM_BYTES)
        for addr in code:
            known[snes_to_pc(addr)] = 1
        pairs = sorted({at << 32 | dest for at, targets in (jumps or {}).items() for dest in targets})
        for at in jumps or {}:
            known[snes_to_pc(at)] |= JUMP_SITE
        for at in reads_rom:
            known[snes_to_pc(at)] |= READS_ROM
        table_ends = (ctypes.c_uint32 * ROM_BYTES)()
        for at, end in (ends or {}).items():
            table_ends[snes_to_pc(at)] = snes_to_pc(end)
        lib.shadow_try(shadow, tries, seed, bytes(known), (ctypes.c_uint64 * len(pairs))(*pairs), len(pairs), table_ends)
    ram = (ctypes.c_uint8 * 0x20000).from_address(lib.shadow_ram(shadow))

    def current():
        run = ctypes.c_uint32()
        name = numbers.get(lib.shadow_current(shadow, run))
        return None if name is None else (name, run.value)

    with _Watchdog(current, note):
        for buttons, pokes in steps:
            for address, value in pokes:
                ram[address] = value
            try:
                lib.shadow_frame(shadow, buttons)
            except OSError as error:
                raise Stuck((current() or ("the checker",))[0], f"crashed in C: {error}") from error
    results = []
    counts = (ctypes.c_uint32 * 6)()
    message = ctypes.create_string_buffer(MESSAGE_BYTES)
    for number, name in numbers.items():
        if only is None or name in only:
            lib.shadow_tally(shadow, number, counts, message)
            results.append(Result(name, *counts, message.value.decode()))
    if kept is not None:
        kept.append(bytes(ram))
    if covered is not None:
        covered.append(ctypes.string_at(lib.shadow_covered(shadow), ROM_BYTES))
    lib.shadow_free(shadow)
    return results
