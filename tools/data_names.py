from bisect import bisect_right


STORES = {"LDA": "STA", "LDX": "STX", "LDY": "STY"}
BETWEEN = {"ASL", "SEP", "REP"}


def stored_in(instr, instrs, operands):
    store = STORES.get(instr.mnemonic)
    following = instrs.get(instr.addr + instr.size)
    while store and following is not None and following.mnemonic in BETWEEN:
        following = instrs.get(following.addr + following.size)
    if store is None or following is None or following.mnemonic != store:
        return None
    field = operands.get(following.addr, "").split("+")[0]
    if not field.isidentifier() or "_" not in field:
        return None
    return field.split("_", 1)[1].lower()


def _free(base, taken):
    name = base
    number = 1
    while name in taken:
        number += 1
        name = f"{base}_{number}"
    taken.add(name)
    return name


def _children(labels, sites):
    ordered = sorted(labels)
    found = {}
    for at, target in sorted(set(sites)):
        place = bisect_right(ordered, at) - 1
        if place >= 0 and ordered[place] >> 16 == at >> 16:
            found.setdefault(ordered[place], []).append(target)
    return found


def plan_data_names(labels, known, readers, jumpers, sites, taken=(), words=None, parts=()):
    words = words or {}
    taken = set(taken) | set(known.values())
    names = {}
    for addr in sorted(labels):
        if addr in known:
            continue
        for users, word in ((jumpers, "jumps"), (readers, "data")):
            owner = next((name for name in users.get(addr, ()) if name), None)
            if owner:
                names[addr] = _free(f"{owner}_{words.get(addr, word)}", taken)
                break
    children = _children(labels, sites)

    def pass_down(work):
        while work:
            following = []
            for parent in work:
                base = known.get(parent) or names[parent]
                for number, child in enumerate(children.get(parent, ())):
                    if child in labels and child not in known and child not in names:
                        names[child] = _free(f"{base}_{number:02X}", taken)
                        following.append(child)
            work = following

    pass_down([a for a in sorted(labels) if a in known or a in names])
    head = None
    number = 0
    for addr in sorted(labels):
        if head is not None and head[0] >> 16 != addr >> 16:
            head = None
        if addr in known or addr in names:
            head = (addr, known.get(addr) or names[addr])
            number = 0
        elif addr in parts and head is not None:
            number += 1
            names[addr] = _free(f"{head[1]}_part_{number}", taken)
    pass_down(sorted(names))
    return names
