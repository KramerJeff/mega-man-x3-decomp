import glob
import os
import re
import sys

from tools.name_queue import routine_starts
from tools.port import PORT, find_ported, source_files


def read_all(pattern):
    texts = []
    for path in glob.glob(pattern, recursive=True):
        with open(path, encoding="utf-8", errors="replace") as f:
            texts.append(f.read())
    return "\n".join(texts)


def words(text):
    return set(re.findall(r"[A-Za-z0-9_]+", text))


def progress(rom, cm, symbols, docs_dir):
    starts = routine_starts(cm)
    named_routines = [n for n in (symbols.name_for(a) for a in starts) if n is not None]
    doc_words = words(read_all(os.path.join(docs_dir, "**", "*.md")))
    return {
        "rom_bytes": len(rom),
        "code_bytes": sum(i.size for i in cm.placed_instrs().values()),
        "labels": len(cm.labels),
        "ram_names": len(symbols.ram),
        "routines": len(starts),
        "named_routines": len(named_routines),
        "documented_routines": sum(1 for n in named_routines if n in doc_words),
    }


def ported(routines, files):
    found = set(find_ported(files))
    return {"port_routines": len(routines), "routines_in_c": sum(1 for routine in routines if routine.name in found)}


def table(result):
    total = result["rom_bytes"]
    rows = [
        ("ROM bytes", result["rom_bytes"], None),
        ("Share of ROM that is code (bytes)", result["code_bytes"], total),
        ("Labels", result["labels"], None),
        ("RAM names", result["ram_names"], None),
        ("Routines", result["routines"], None),
        ("Named routines", result["named_routines"], result["routines"]),
        ("Documented routines", result["documented_routines"], result["routines"]),
        ("Entry points in C", result["routines_in_c"], result["port_routines"]),
    ]
    lines = ["| Metric | Value | Percent |", "| --- | --- | --- |"]
    for name, value, base in rows:
        percent = f"{100 * value / base:.1f}%" if base else ""
        lines.append(f"| {name} | {value} | {percent} |")
    return "\n".join(lines)


def main():
    from tools.port_project import load_project
    from tools.rom import ROOT, load_rom, rom_path
    from tools.symbols import load_symbols
    from tools.trace import trace_project

    root = ROOT
    rom = load_rom(rom_path())
    cm = trace_project(rom, root)
    symbols = load_symbols(os.path.join(root, "symbols"))
    in_c = ported(load_project().routines, [*source_files(PORT / "src"), PORT / "play" / "tasks.c"])
    print(table({**progress(rom, cm, symbols, os.path.join(root, "docs")), **in_c}))
    return 0


if __name__ == "__main__":
    sys.exit(main())
