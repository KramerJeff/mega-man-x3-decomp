from tools.rom import canonical

JUMPS = ("JSR", "JSL", "JMP", "JML")


def _place(addr):
    addr = canonical(addr)
    return 0x7E0000 | addr if addr >> 16 < 0x40 and addr & 0xFFFF < 0x2000 else addr


class RamBlocks:
    def __init__(self, blocks=()):
        self.blocks = sorted(blocks, key=lambda b: canonical(b.source))

    def block_at(self, addr):
        addr = canonical(addr)
        return next((b for b in self.blocks if canonical(b.source) <= addr < canonical(b.source) + b.size), None)

    def to_rom(self, addr):
        place = _place(addr)
        for block in self.blocks:
            start = _place(block.run)
            if start <= place < start + block.size:
                return canonical(block.source) + place - start
        return canonical(addr)

    def to_run(self, addr):
        block = self.block_at(addr)
        return canonical(addr) if block is None else block.run + canonical(addr) - canonical(block.source)

    def resolve(self, instr):
        if not self.blocks or instr.mnemonic not in JUMPS or instr.mode not in ("absolute", "long"):
            return instr
        dest = instr.operand
        if instr.mode == "absolute":
            dest |= self.to_run(instr.addr) & 0xFF0000
        target = self.to_rom(dest)
        if target != canonical(dest) or self.block_at(instr.addr):
            instr.target = target
        return instr
