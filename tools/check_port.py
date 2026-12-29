import argparse
import sys
from concurrent.futures import ProcessPoolExecutor, ThreadPoolExecutor, as_completed
from concurrent.futures.process import BrokenProcessPool
from dataclasses import replace
from pathlib import Path

from tools.movie import load_movie
from tools.port import PORT, Library, Stuck, build_port, run_checks, source_files
from tools.port_project import ROOT, choose_movies, load_project, missed
from tools.rom import fmt_addr, load_rom, rom_path

BUILD = ROOT / "build" / "port"
MOVIES = ROOT / "movies"
SLOW = {"cx4_sum_rom", "cx4_test_rom_checksum"}
ENDS_OF_ROUTINES = {"maoh_part_half_speed", "maoh_part_quarter_speed", "maoh_part_three_quarter_speed", "maoh_part_scale_speed_end"}
NEVER_RETURN = {"reset", "irq_idle", "crash_loop", "ram_irq_stub", "ram_crash_stub"}


def chosen(ported, only):
    return set(only or set(ported) - NEVER_RETURN - SLOW - ENDS_OF_ROUTINES)


def merge(parts):
    found = {}
    for results in parts:
        for one in results:
            old = found.get(one.name)
            if old is None:
                found[one.name] = replace(one)
                continue
            for name in ("hits", "same", "different", "endless", "outside", "tried"):
                setattr(old, name, getattr(old, name) + getattr(one, name))
            old.message = old.message or one.message
    return found


def report(project, results, covered, every=False, stuck=None):
    lines = [f"WRONG {name}: {error}" for name, error in sorted((stuck or {}).items())]
    right = idle = reached = total = 0
    wrong = len(lines)
    for name in sorted(set(results) - set(stuck or {})):
        one = results[name]
        body = project.bodies[name]
        left = missed(project, name, covered)
        total += len(body)
        reached += len(body) - len(left)
        if one.different:
            wrong += 1
            lines.append(f"WRONG {name} ({one.different} of {one.same + one.different}): {one.message}")
        elif one.same:
            right += 1
        else:
            idle += 1
            lines.append(f"NOT RUN {name} (returned from {one.endless} runs never, left the code in {one.outside})")
        if left and one.same + one.different and (every or len(results) <= 60):
            lines.append(f"{name}: not reached {' '.join(fmt_addr(at) for at in left[:12])}{' ...' if len(left) > 12 else ''}")
    lines.append(f"{wrong} wrong, {right} right, {idle} not run; {reached} of {total} instructions reached")
    return "\n".join(lines), wrong == 0 and idle == 0


def _play(job):
    path, routines, ported, movie, only, limit, tries, seed, code, jumps, reads_rom, ends, ram_code, note = job
    covered = []
    steps = ((step.buttons, step.pokes) for step in load_movie(MOVIES / f"{movie}.txt").steps)
    results = run_checks(Library(path, routines, ported), load_rom(rom_path()), steps, only, limit, covered=covered, tries=tries, seed=seed, code=code, jumps=jumps, reads_rom=reads_rom, ends=ends, ram_code=ram_code, note=note)
    return results, covered[0]


def play_on(play, only, stuck):
    while True:
        left = set(only) - set(stuck)
        try:
            return play(left)
        except Stuck as error:
            name, message = error.args
            if name not in left:
                raise
            stuck[name] = message


def _play_apart(job, note, stuck):
    def play(only):
        note.unlink(missing_ok=True)
        with ProcessPoolExecutor(1) as pool:
            try:
                return pool.submit(_play, (*job[:4], only, *job[5:], note)).result()
            except BrokenProcessPool:
                if not note.is_file():
                    raise
                raise Stuck(note.read_text(), "does not end in C") from None

    return play_on(play, job[4], stuck)


def main(argv=None):
    parser = argparse.ArgumentParser(prog="check_port")
    parser.add_argument("files", nargs="*", type=Path)
    parser.add_argument("--only", nargs="+")
    parser.add_argument("--movies", nargs="+")
    parser.add_argument("--most", type=int, default=4)
    parser.add_argument("--limit", type=int, default=60)
    parser.add_argument("--tries", type=int, default=60)
    parser.add_argument("--jobs", type=int, default=4)
    parser.add_argument("--unrun", action="store_true")
    options = parser.parse_args(argv)
    project = load_project()
    files = source_files(options.files or PORT / "src")
    folder = BUILD / ("all" if not options.files else "_".join(sorted(path.stem for path in files))[:80])
    library = build_port(folder, files, project.routines, project.names)
    only = chosen(library.ported, options.only)
    addresses = {r.address for r in project.routines if r.name in only}
    movies = options.movies or choose_movies(project.hits, addresses, options.most, {name: len(load_movie(MOVIES / f"{name}.txt").steps) for name in project.hits})
    jobs = [(library.path, library.routines, library.ported, movie, only, options.limit, options.tries, 7 * i + 1, project.code, project.jumps, project.reads_rom, project.table_ends, project.ram_code) for i, movie in enumerate(movies)]
    covered = bytearray(0x200000)
    parts = []
    stuck = {}
    with ThreadPoolExecutor(options.jobs) as pool:
        waiting = {pool.submit(_play_apart, job, folder / f"stuck_{job[3]}.txt", stuck): job[3] for job in jobs}
        for done in as_completed(waiting):
            results, seen = done.result()
            parts.append(results)
            wrong = [f"{one.name} ({one.different} of {one.same + one.different}): {one.message}" for one in results if one.different]
            print("\n".join([f"{waiting[done]}: {len(wrong)} wrong", *wrong]), file=sys.stderr, flush=True)
            covered = bytearray((int.from_bytes(covered, "little") | int.from_bytes(seen, "little")).to_bytes(len(covered), "little"))
    text, good = report(project, merge(parts), covered, options.unrun, stuck)
    print(f"movies: {' '.join(movies)}")
    print(text)
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
