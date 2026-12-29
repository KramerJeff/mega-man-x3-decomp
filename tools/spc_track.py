PLAIN_LIMIT = 0x20
SEQUENCE_BYTES = 17
JUMP = 0x16
END = 0x17
ARGUMENTS = (0, 0, 0, 0, 1, 2, 1, 1, 1, 1, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 2, 0, 1, 1, 2, 2, 1, 1, 1, 1)
ADDRESS_AT = {**{op: 2 for op in range(0x0E, 0x16)}, JUMP: 1}


def _check_overlap(sizes, base, lists):
    end = base
    for at in sorted(sizes):
        if at < end or any(b in lists for b in range(at, at + sizes[at])):
            raise ValueError(f"track address ${at:04X} is in the middle of an opcode")
        end = at + sizes[at]


def walk_tracks(data, base, starts, lists=(), strays=()):
    limit = base + len(data)
    sizes = {}
    refs = {}
    lists = set(lists)
    inside = set(lists)
    work = [(at, False) for at in starts]
    while work:
        at, is_jump = work.pop(0)
        if not base <= at < limit:
            raise ValueError(f"track address ${at:04X} is outside ${base:04X}-${limit:04X}")
        while at not in sizes:
            op = data[at - base] if at < limit else END
            size = 1 + (ARGUMENTS[op] if op < PLAIN_LIMIT else 0)
            if at + size > limit:
                raise ValueError(f"track runs past ${limit:04X}")
            out_of_step = is_jump and at in inside
            if out_of_step and op in ADDRESS_AT:
                raise ValueError(f"track address read out of step at ${at:04X}")
            if not out_of_step:
                sizes[at] = size
                inside.update(range(at + 1, at + size))
            if op in ADDRESS_AT:
                word_at = at + ADDRESS_AT[op]
                target = int.from_bytes(data[word_at - base:word_at - base + 2], "big")
                refs[word_at] = target
                if target not in strays:
                    work.append((target, True))
            if op in (JUMP, END):
                break
            at += size
    _check_overlap(sizes, base, lists)
    return sizes, refs
