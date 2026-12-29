import hashlib
import os
import sys
from dataclasses import dataclass, field

if __name__ == "__main__":
    sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

from tools import rom as rom_module
from tools.asar import run_asar
from tools.emit import emit
from tools.extract_assets import extract, load_assets
from tools.hints import load_project_hints
from tools.layout import project_layout
from tools.name_queue import routine_starts
from tools.rom import ROOT, fmt_addr, load_rom, pc_to_snes, rom_path
from tools.structs import load_project_structs
from tools.symbols import load_symbols
from tools.trace import trace_project
from tools.validate_hints import validate

COUNTS = (
    ("skipped overlapping instructions", "skipped"),
    ("unplaced symbols", "unplaced"),
    ("raw data refs", "raw_data_refs"),
    ("raw indirect", "raw_indirect"),
    ("raw jumps", "raw_jumps"),
    ("raw Cx4 words", "cx4_raw_words"),
    ("raw sound words", "raw_sound_words"),
    ("raw table words", "raw_table_words"),
    ("data table words", "data_table_words"),
    ("long data table words", "long_data_table_words"),
    ("offset words", "offset_words"),
    ("ram operands named", "ram_operands"),
    ("hardware operands named", "hardware_operands"),
    ("struct operands named", "struct_operands"),
    ("index struct operands named", "index_struct_operands"),
    ("data pointer immediates", "data_pointer_immediates"),
    ("tables skipped", "tables_skipped"),
)


@dataclass
class BuildResult:
    rom: bytes
    codemap: object
    emitted: object
    message: str | None
    sha1: str
    problems: list = field(default_factory=list)


def compare(built, original):
    if len(built) != len(original):
        return f"DIFF size built={len(built)} original={len(original)}"
    diffs = [i for i in range(len(built)) if built[i] != original[i]]
    if not diffs:
        return None
    return f"DIFF first={fmt_addr(pc_to_snes(diffs[0]))} count={len(diffs)}"


def _hint_problems(rom, codemap, symbols, root):
    found = [f"{p.kind} {fmt_addr(p.at)}: {p.detail}" for p in validate(rom, load_project_hints(root), codemap, symbols)]
    return found + [f"unused hint: {kind} {address}" for kind, address in codemap.unused_hints]


def build(no_emit=False, rom=None, root=None):
    root = root or ROOT
    if rom is None:
        rom = load_rom(rom_path())
    rom_module.verify_rom(rom)
    asm_dir = os.path.join(root, "asm")
    assets = load_assets(os.path.join(root, "config", "assets.yaml"))
    extract(rom, assets, os.path.join(root, "assets"))
    codemap = emitted = None
    problems = []
    if not no_emit:
        codemap = trace_project(rom, root)
        symbols = load_symbols(os.path.join(root, "symbols"))
        problems = _hint_problems(rom, codemap, symbols, root)
        emitted = emit(rom, codemap, symbols, asm_dir, assets, structs=load_project_structs(root), layout=project_layout(root, symbols), routines=routine_starts(codemap) - set(codemap.not_routines))
    out = os.path.join(root, "build", "mmx3.sfc")
    os.makedirs(os.path.dirname(out), exist_ok=True)
    if os.path.exists(out):
        os.remove(out)
    run_asar(os.path.join(asm_dir, "main.asm"), out)
    built = load_rom(out)
    return BuildResult(rom, codemap, emitted, compare(built, rom), hashlib.sha1(built).hexdigest(), problems)


def check(no_emit=False, result=None):
    if result is None:
        result = build(no_emit)
    if result.emitted is not None:
        print(f"stops: {len(result.codemap.stops)}")
        print(f"conflicts: {len(result.codemap.conflicts)}")
        for label, name in COUNTS:
            print(f"{label}: {getattr(result.emitted, name)}")
    for problem in result.problems:
        print(problem)
    if result.message is not None:
        print(result.message)
        return 1
    if result.problems:
        print(f"FAILED {len(result.problems)} hint problems")
        return 1
    print(f"MATCH {result.sha1}")
    return 0


if __name__ == "__main__":
    sys.exit(check(no_emit="--no-emit" in sys.argv[1:]))
