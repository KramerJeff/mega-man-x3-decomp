import argparse
import sys
from pathlib import Path
from typing import NamedTuple

from tools.facts import read_facts

PATH = Path(__file__).resolve().parent.parent / "config" / "logged_code.txt"
MOST_PAGES = 2
LONGEST = 4
MANY = frozenset({"many"})


class Logged(NamedTuple):
    m8: frozenset
    x8: frozenset
    dbs: frozenset
    dps: frozenset


def merge(logged, facts):
    merged = dict(logged)
    for address, op in facts.ops.items():
        new = Logged(*(frozenset(values) for values in (op.m8, op.x8, op.dbs, op.dps)))
        if address in merged:
            new = Logged(*(a | b for a, b in zip(merged[address], new)))
        if len(new.dps) > MOST_PAGES or MANY <= new.dps:
            new = new._replace(dps=MANY)
        merged[address] = new
    return merged


def _runs(logged):
    run = []
    for address in sorted(logged):
        if run and not (
            logged[address] == logged[run[-1]] and address - run[-1] <= LONGEST and address >> 16 == run[-1] >> 16
        ):
            yield run
            run = []
        run.append(address)
    if run:
        yield run


def save_logged(path, logged):
    with open(path, "w", encoding="ascii", newline="\n") as file:
        for run in _runs(logged):
            seen = logged[run[0]]
            flags = [";".join(str(v) for v in sorted(values)) for values in (seen.m8, seen.x8)]
            dbs = ";".join(f"{v:02X}" for v in sorted(seen.dbs))
            dps = "many" if seen.dps == MANY else ";".join(f"{v:04X}" for v in sorted(seen.dps))
            sizes = "".join(str(b - a) for a, b in zip(run, run[1:])) or "-"
            file.write(f"{run[0]:06X} {flags[0]} {flags[1]} {dbs} {dps} {sizes}\n")


def _values(text):
    return MANY if text == "many" else frozenset(int(value, 16) for value in text.split(";"))


def load_logged(path):
    logged = {}
    with open(path, encoding="ascii") as file:
        for line in file:
            start, *seen, sizes = line.split()
            address = int(start, 16)
            state = Logged(*map(_values, seen))
            logged[address] = state
            for size in sizes.replace("-", ""):
                address += int(size)
                logged[address] = state
    return logged


def main(argv=None):
    parser = argparse.ArgumentParser(prog="logged")
    parser.add_argument("logs", nargs="+")
    options = parser.parse_args(argv)
    logged = load_logged(PATH) if PATH.exists() else {}
    before = len(logged)
    for path in options.logs:
        logged = merge(logged, read_facts(path))
    save_logged(PATH, logged)
    print(f"{len(logged)} instructions, {len(logged) - before} new")
    return 0


if __name__ == "__main__":
    sys.exit(main())
