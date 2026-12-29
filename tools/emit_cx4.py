from tools.cx4_decode import format_op
from tools.rom import fmt_addr, snes_to_pc

PAD = 0xFFFF


def label_names(trace, symbols):
    return {a: symbols.name_for(a) or f"cx4_{a:06X}" for a in map(trace.address, trace.labels)}


def _operand(trace, at, names):
    if at in trace.targets:
        return f"cx_offset({names[trace.address(trace.targets[at])]})"
    if at in trace.page_sites:
        return f"cx_page({names[trace.address(trace.page_sites[at])]})"
    return None


def program_lines(rom, trace, names):
    lines = {}
    raw = 0
    at = 0
    while at < trace.words:
        address = trace.address(at)
        if at in trace.ops:
            lines[address] = (2, format_op(trace.ops[at], _operand(trace, at, names)))
            at += 1
            continue
        pc = snes_to_pc(address)
        word = int.from_bytes(rom[pc:pc + 2], "little")
        if word != PAD:
            lines[address] = (2, f"dw ${word:04X}")
            raw += 1
            at += 1
            continue
        end = at
        while end < trace.words and end not in trace.ops and rom[snes_to_pc(trace.address(end)):][:2] == b"\xff\xff":
            end += 1
        size = 2 * (end - at)
        lines[address] = (size, f"fillbyte $FF\nfill {size}")
        at = end
    return lines, raw


def check_clear(trace, *used):
    end = trace.address(trace.words)
    for addresses in used:
        for address in addresses:
            if trace.start < address < end or address == trace.start and address in used[0]:
                raise ValueError(f"{fmt_addr(address)} is inside the Cx4 program but is used as something else")
