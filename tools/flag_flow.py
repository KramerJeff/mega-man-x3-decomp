from tools.rom import canonical

KEPT = (None, None)
CALLS = ("JSR", "JSL")
STACK_SWITCHES = ("TCS", "TXS")
STACK_CAP = 8


def apply(effect, m8, x8):
    return m8 if effect[0] is None else effect[0], x8 if effect[1] is None else effect[1]


def _set_bits(instr, m8, x8, value):
    return value if instr.operand & 0x20 else m8, value if instr.operand & 0x10 else x8


class FlagFlow:
    def __init__(self, cm, pinned, plp_flags, ram_jumps, jump_targets, ends_path):
        self.cm = cm
        self.pinned = pinned
        self.pins_used = set()
        self.plp_flags = plp_flags
        self.ram_jumps = ram_jumps
        self.jump_targets = jump_targets
        self.ends_path = ends_path
        self.effects = {}
        self.waiting = {}
        self.settled = {}

    def after(self, instr):
        end = instr.addr + instr.size
        return canonical(end + self.cm.inline_data.get(end, 0))

    def _targets(self, instr):
        jumps = instr.mnemonic in ("JMP", "JML")
        branches = instr.mode in ("relative", "relative_long")
        found = self.jump_targets(self.cm, instr) if jumps else [canonical(instr.operand)] if branches else []
        return found if instr.mnemonic in self.ends_path else [*found, self.after(instr)]

    def exits(self, entry):
        if entry in self.settled:
            return self.settled[entry], True
        found = set()
        whole = True
        work = [(entry, None, None, ())]
        seen = set()
        while work:
            state = work.pop()
            if state in seen:
                continue
            seen.add(state)
            addr, m8, x8, stack = state
            instr = self.cm.instrs.get(addr)
            if instr is None:
                whole = False
                continue
            m8, x8 = self.pinned.get(addr, (m8, x8))
            mn = instr.mnemonic
            if mn in ("RTS", "RTL"):
                found.add((m8, x8))
                continue
            if mn in CALLS:
                if addr in self.effects:
                    work.extend((self.after(instr), *apply(e, m8, x8), stack) for e in self.effects[addr])
                else:
                    whole = False
                continue
            if mn in ("REP", "SEP"):
                m8, x8 = _set_bits(instr, m8, x8, mn == "SEP")
            elif mn == "PHP":
                stack = (*stack, (m8, x8))[-STACK_CAP:]
            elif mn in STACK_SWITCHES:
                stack = ()
            elif mn == "PLP":
                if addr in self.plp_flags:
                    m8, x8 = self.plp_flags[addr]
                elif stack:
                    m8, x8 = stack[-1]
                    stack = stack[:-1]
                else:
                    whole = False
                    continue
            targets = self._targets(instr)
            if not targets and mn in ("JMP", "JML") and addr not in self.ram_jumps:
                whole = False
            work.extend((t, m8, x8, stack) for t in targets)
        if whole:
            self.settled[entry] = found
        return found, whole

    def ready_calls(self):
        partial = []
        ready = []
        known = {callee: self.exits(callee) for callee in {c for wait in self.waiting.values() for c in wait.callees}}
        for call in sorted(self.waiting):
            answers = [known[callee] for callee in self.waiting[call].callees]
            found = set().union(*(a[0] for a in answers))
            if all(a[1] for a in answers):
                ready.append((call, found or {KEPT}))
            elif found:
                partial.append((call, found))
        return ready or partial or [(min(self.waiting), {KEPT})]

    def changes_decoding(self, addr, m_differs, x_differs):
        work = [(addr, m_differs, x_differs, ())]
        seen = set()
        while work:
            state = work.pop()
            addr, m, x, stack = state
            instr = self.cm.instrs.get(addr)
            if state in seen or instr is None or not (m or x or any(map(any, stack))):
                continue
            seen.add(state)
            if addr in self.pinned and (m or x):
                self.pins_used.add(addr)
                m = x = False
            if (m and instr.mode == "immediate_m") or (x and instr.mode == "immediate_x"):
                return True
            mn = instr.mnemonic
            if mn in ("RTS", "RTL", "RTI"):
                continue
            if mn in CALLS:
                work.extend((callee, m, x, ()) for callee in self.jump_targets(self.cm, instr))
                for effect in self.effects.get(addr, ()):
                    work.append((self.after(instr), m and effect[0] is None, x and effect[1] is None, stack))
                continue
            if mn in ("REP", "SEP"):
                m, x = _set_bits(instr, m, x, False)
            elif mn == "PHP":
                stack = (*stack, (m, x))[-STACK_CAP:]
            elif mn in STACK_SWITCHES:
                stack = ()
            elif mn == "PLP":
                m, x = stack[-1] if stack and addr not in self.plp_flags else (False, False)
                stack = stack[:-1]
            work.extend((t, m, x, stack) for t in self._targets(instr))
        return False
