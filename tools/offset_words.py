from dataclasses import dataclass

from tools.rom import snes_to_pc


@dataclass
class OffsetWords:
    words: dict
    end: int
    safe: set


class Walker:
    def __init__(self, rom, base):
        self.rom = rom
        self.base = base
        self.words = {}
        self.records = {}

    def byte(self, at):
        return self.rom[snes_to_pc(at)]

    def word(self, at):
        return self.byte(at) | self.byte(at + 1) << 8

    def add_word(self, at, origin):
        value = self.word(at)
        target = (origin & 0xFF0000) | (origin + value & 0xFFFF)
        self.words[at] = (target, origin)
        return target

    def offsets(self, at, count=None):
        targets = []
        while at < min((t for t in targets if t > self.base), default=0xFFFFFF) if count is None else len(targets) < count:
            targets.append(self.add_word(at, self.base))
            at += 2
        return targets

    def add_records(self, targets, last_byte):
        for target in targets:
            self.records[target] = last_byte(target)

    def finish(self):
        ends = max([*self.records.values(), *(at + 1 for at in self.words)])
        lists = {at + byte for at in self.words for byte in (0, 1)}
        spans = sorted(self.records.items())
        safe = {
            target for target in self.records
            if target not in lists and not any(start < target <= last for start, last in spans)
        }
        return OffsetWords(self.words, ends, safe)


FORMS = {}


def walk(rom, base, form):
    if form not in FORMS:
        raise ValueError(f"offset table form {form!r} is not one of {', '.join(sorted(FORMS)) or 'any known form'}")
    walker = Walker(rom, base)
    FORMS[form](walker)
    return walker.finish()
