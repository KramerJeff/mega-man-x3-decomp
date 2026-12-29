import argparse
import sys
from dataclasses import dataclass
from itertools import groupby
from pathlib import Path

BUTTONS = ["b", "y", "select", "start", "up", "down", "left", "right", "a", "x", "l", "r"]
SEED = 0x09D6
FRAMES_PER_CHECK = 1000


@dataclass
class Frame:
    flag: int
    line: int
    pad: int | None = None
    seed: int | None = None
    level: str = ""
    checks: int = 0
    cut: int = 0

    @property
    def run(self):
        names = "+".join(name for bit, name in enumerate(BUTTONS) if (self.pad or 0) & 0x8000 >> bit)
        if self.seed is None:
            return f"{'lag' if self.flag else 'drop'} {names or 'none'}"
        return f"press {names}" if names else "wait"


def read_frames(lines):
    frames = []
    step = None
    split_pad = 0
    for number, line in enumerate(lines, 1):
        kind, *values = line.split() or [""]
        if kind in ("END", "F", ""):
            continue
        if kind == "R":
            frames, step = [], None
            continue
        if kind == "N" and len(values) == 1:
            frames.append(Frame(int(values[0]), number))
        elif kind == "I" and len(values) == 1:
            frames.append(Frame(int(values[0]), number, split_pad))
        elif kind == "P" and len(values) == 1:
            split_pad = int(values[0], 16)
            if frames and frames[-1].pad is None:
                frames[-1].pad = split_pad
        elif kind == "S" and len(values) == 5 and frames and frames[-1].seed is None:
            step = frames[-1]
            step.seed, step.level = int(values[0], 16), values[1]
        elif kind == "C":
            if step:
                step.checks += 1
        elif kind == "Y" and step:
            step.cut = step.checks
        else:
            raise ValueError(f"line {number} is wrong: {line}")
    return frames[:-1]


def notes(frames):
    level = None
    since = 0
    for frame in frames:
        found = []
        since += 1
        if frame.seed is not None and (frame.level != level or since > FRAMES_PER_CHECK):
            level = frame.level
            since = 0
            found = [f"expect {SEED:04X} {frame.seed & 0xFF:02X}", f"expect {SEED + 1:04X} {frame.seed >> 8:02X}"]
        if frame.cut:
            found.append(f"cut {frame.cut}")
        yield found


def convert(lines):
    frames = read_frames(lines)
    movie = ["steps"]
    part = 0
    keyed = []
    for frame, found in zip(frames, notes(frames)):
        part += bool(found)
        keyed.append((part, frame.run, found))
    for (_, run), group in groupby(keyed, key=lambda item: item[:2]):
        group = list(group)
        movie += [*group[0][2], f"{run} {len(group)}"]
    return movie


def main(argv=None):
    parser = argparse.ArgumentParser()
    parser.add_argument("log")
    parser.add_argument("movie")
    parser.add_argument("--ending", type=int, default=0)
    options = parser.parse_args(argv)
    with open(options.log, encoding="ascii") as log:
        movie = convert(log)
    if options.ending:
        movie.append(f"wait {options.ending}")
    Path(options.movie).write_text("\n".join(movie) + "\n", newline="\n")
    print(f"{len(movie)} lines written to {options.movie}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
