from dataclasses import dataclass, field


@dataclass
class LocalLabels:
    full: dict = field(default_factory=dict)
    short: dict = field(default_factory=dict)
    owner: dict = field(default_factory=dict)


def plan_local_labels(wanted, routines, names, refs, named=()):
    plan = LocalLabels()
    taken = set(names.values())
    owner = None
    counts = {}
    for addr in sorted(wanted):
        if addr in routines or addr in named:
            owner = addr
            counts = {}
            continue
        if owner is None or owner >> 16 != addr >> 16:
            continue
        kind = "loop" if any(source >= addr for source in refs.get(addr, ())) else "skip"
        counts[kind] = counts.get(kind, 0) + 1
        text = f"{kind}_{counts[kind]}"
        full = f"{names[owner]}_{text}"
        if full in taken:
            raise ValueError(f"local label {full} has the same name as a symbol")
        plan.full[addr] = full
        plan.short[addr] = f".{text}"
        plan.owner[addr] = owner
    return plan
