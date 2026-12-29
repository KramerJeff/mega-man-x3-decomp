import argparse
import re
import shutil
import sys
import tempfile
from pathlib import Path

from tools.asar import run_asar
from tools.layout import bank_view
from tools.rom import ROOT

MIN_FREE = 16
MIN_GAP = 256
POINTS = Path(ROOT) / "config" / "shift_points.txt"
BYTE = re.compile(r"\$([0-9A-F]{2})")
BANK_FILE = re.compile(r"bank_([0-9A-F]{2})\.asm$")
DATA_LINE = re.compile(r"(db|dw|dl|incbin|fill|fillbyte|%cx_\w+)\b")
HEADER = "rom_header:"
ASSET = re.compile(r'incbin "\.\./assets/(\w+\.bin)"$')


class ShiftError(Exception):
    pass


def _run_ending_at(lines, last):
    value = None
    run = 0
    for line in reversed(lines[: last + 1]):
        if not line.startswith("db "):
            break
        for byte in reversed(BYTE.findall(line)):
            value = value or byte
            if byte != value or value not in ("FF", "00"):
                return run
            run += 1
    return run


def _free_line(lines, after):
    if HEADER not in lines:
        for last in range(len(lines) - 1, after, -1):
            if _run_ending_at(lines, last) >= MIN_FREE:
                return last
            if not (lines[last].endswith(":") or set(BYTE.findall(lines[last])) in ({"FF"}, {"00"})):
                return None
        return None
    for last in range(lines.index(HEADER) - 1, after, -1):
        if lines[last].startswith("db ") and _run_ending_at(lines, last) >= MIN_FREE:
            return last
    return None


def _filler_line(lines):
    for at, line in enumerate(lines):
        if line.endswith(":") and lines[at - 1].startswith("db $FF") and _run_ending_at(lines, at - 1) >= MIN_GAP:
            return at - 1
    return None


def _drop_last(lines, at):
    left = BYTE.findall(lines[at])[:-1]
    kept = ["db " + ",".join(f"${b}" for b in left)] if left else []
    return lines[:at] + kept + lines[at + 1:]


def _insert(lines, label):
    bank = lines[0][5:7]
    at = 1
    if label is not None:
        at = next((i for i, line in enumerate(lines) if line.removeprefix("#") == f"{label}:"), None)
        if at is None:
            raise ShiftError(f"bank ${bank} has no label {label}")
    follows = next((line for line in lines[at:] if not line.endswith(":")), "db")
    extra = "db $00" if label is None or DATA_LINE.match(follows) else "nop"
    return lines[:at] + [extra] + lines[at:], at


def shift_lines(lines, label=None):
    longer, at = _insert(lines, label)
    free = _free_line(longer, at + 1)
    if free is None:
        raise ShiftError(f"bank ${lines[0][5:7]} has no free space at its end")
    return _drop_last(longer, free)


def _give_last(lines, assets):
    at = len(lines) - 1
    while lines[at] == "base off":
        at -= 1
    kind, _, values = lines[at].partition(" ")
    before, after = lines[:at], lines[at + 1:]
    if kind in ("db", "dw"):
        *left, last = values.split(",")
        kept = [f"{kind} {','.join(left)}"] if left else []
        if kind == "dw":
            return before + kept + [f"db ({last})&$FF"] + after, f"({last})>>8"
        return before + kept + after, last
    found = ASSET.match(lines[at])
    if not found:
        what = "label" if lines[at].endswith(":") else "line"
        raise ShiftError(f"bank ${lines[0][5:7]} ends with the {what} {lines[at]}, which cannot give up a byte")
    data = (Path(assets) / found.group(1)).read_bytes()
    kept = [f'incbin "../assets/{found.group(1)}":0-{len(data) - 1:X}'] if len(data) > 1 else []
    return before + kept + after, f"${data[-1]:02X}"


def shift_chain(banks, label, assets):
    longer, _ = _insert(banks[0], label)
    moved = []
    for following in banks[1:]:
        kept, last = _give_last(longer, assets)
        moved.append(kept)
        longer = following[:1] + [f"db {last}"] + following[1:]
    free = _free_line(longer, 2)
    if free is None:
        free = _filler_line(longer)
    if free is None:
        raise ShiftError(f"bank ${longer[0][5:7]} has no free space to end the chain")
    return moved + [_drop_last(longer, free)]


def _bank_files(asm):
    return {int(found.group(1), 16): path for path in sorted(Path(asm).iterdir()) if (found := BANK_FILE.match(path.name))}


def _lines(path):
    return bank_view(path.parent, int(BANK_FILE.match(path.name).group(1), 16))


def _points(path):
    for line in Path(path).read_text(encoding="ascii").splitlines():
        bank, label, *last = line.split()
        yield int(bank, 16), None if label == "-" else label, int(last[0], 16) if last else None


def load_points(path):
    return {bank: label for bank, label, _ in _points(path)}


def load_chains(path):
    return {bank: last for bank, _, last in _points(path) if last is not None}


def default_inserts(asm, points, chains=None):
    chains = chains or {}
    inside = {bank for first, last in chains.items() for bank in range(first + 1, last + 1)}
    found = {}
    for bank, path in _bank_files(asm).items():
        if bank in inside:
            continue
        try:
            if bank not in chains:
                shift_lines(_lines(path), points.get(bank))
        except ShiftError:
            continue
        found[bank] = points.get(bank)
    return found


def _moved(files, inserts, chains, assets):
    moved = {}
    for bank, label in inserts.items():
        group = range(bank, chains.get(bank, bank) + 1)
        for one in group:
            if one not in files:
                raise ShiftError(f"there is no bank ${one:02X}")
            if one in moved:
                raise ShiftError(f"bank ${one:02X} is moved twice")
        lines = [_lines(files[one]) for one in group]
        shifted = shift_chain(lines, label, assets) if bank in chains else [shift_lines(lines[0], label)]
        moved.update(zip(group, shifted))
    return moved


def shift_build(asm, inserts, chains=None):
    asm = Path(asm)
    files = _bank_files(asm)
    with tempfile.TemporaryDirectory(prefix="mmx3_shift_") as folder:
        work = Path(folder) / "asm"
        shutil.copytree(asm, work)
        if (asm.parent / "assets").exists():
            shutil.copytree(asm.parent / "assets", Path(folder) / "assets")
        for bank, lines in _moved(files, inserts, chains or {}, asm.parent / "assets").items():
            (work / files[bank].name).write_text("\n".join(lines) + "\n", encoding="utf-8", newline="\n")
        out = Path(folder) / "shifted.sfc"
        run_asar(work / "main.asm", out, fix_checksum=True)
        return out.read_bytes()


def parse_insert(text):
    bank, _, label = text.partition(":")
    return int(bank, 16), label or None


def main(argv=None):
    parser = argparse.ArgumentParser(prog="shift_build")
    parser.add_argument("banks", nargs="*", type=parse_insert, help="BANK or BANK:LABEL")
    parser.add_argument("--all", action="store_true")
    parser.add_argument("--out", default=str(Path(ROOT) / "build" / "shifted.sfc"))
    options = parser.parse_args(argv)
    asm = Path(ROOT) / "asm"
    chains = load_chains(POINTS)
    inserts = default_inserts(asm, load_points(POINTS), chains) if options.all else {}
    inserts.update(options.banks)
    if not inserts:
        parser.error("name a bank or use --all")
    try:
        built = shift_build(asm, inserts, chains)
    except (ShiftError, RuntimeError) as error:
        print(f"FAILED {error}")
        return 1
    Path(options.out).write_bytes(built)
    print(f"WROTE {options.out}: banks {' '.join(f'{b:02X}' for b in sorted(inserts))}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
