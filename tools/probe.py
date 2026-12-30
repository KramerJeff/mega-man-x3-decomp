from tools.console import Console
from tools.rom import snes_to_pc
from tools.rom import fmt_addr

START = 0x008000
RESET_VECTOR = 0x00FFFC
LANDING = 0x1FE0
FLAGS = 0x1FFE
A_AT_END = 0x1FFC
DONE = 0x1FFF
STACK = 0x02FF
FRAMES = 3
SEEN = 0xA5


def _word(value):
    return bytes([value & 0xFF, value >> 8 & 0xFF])


def _stub(address, a, x, y, dp, db, m8, x8, far):
    code = bytearray(b"\x78\x18\xFB\xC2\x30\xA2" + _word(STACK) + b"\x9A")
    code += b"\xF4" + _word(dp) + b"\x2B" + b"\xE2\x20\xA9" + bytes([db]) + b"\x48\xAB"
    if far:
        code += b"\xA9\x00\x48"
    code += b"\xF4" + _word(LANDING - 1) + b"\xC2\x30\xA9" + _word(a) + b"\xA2" + _word(x) + b"\xA0" + _word(y)
    code += b"\xE2" + bytes([(0x20 if m8 else 0) | (0x10 if x8 else 0)])
    return bytes(code + b"\x5C" + _word(address) + bytes([address >> 16]))


def _landing():
    return b"\x08\xC2\x20\x8F" + _word(A_AT_END) + b"\x7E\xE2\x20\x68\x8F" + _word(FLAGS) + b"\x7E\xA9" + bytes([SEEN]) + b"\x8F" + _word(DONE) + b"\x7E\x80\xFE"


def run_routine(rom, address, ram, a=0, x=0, y=0, dp=0, db=0, m8=True, x8=True, far=False):
    stub = _stub(address, a, x, y, dp, db, m8, x8, far)
    patched = bytearray(rom)
    start = snes_to_pc(START)
    patched[start : start + len(stub)] = stub
    vector = snes_to_pc(RESET_VECTOR)
    patched[vector : vector + 2] = _word(START)
    console = Console(bytes(patched))
    try:
        for at, value in enumerate(_landing(), LANDING):
            console.ram[at] = value
        console.ram[DONE] = 0
        for at, value in ram.items():
            console.ram[at] = value
        for _ in range(FRAMES):
            console.frame(0, False)
            if console.ram[DONE] == SEEN:
                return bytes(console.ram)
        raise TimeoutError(f"{fmt_addr(address)} did not return")
    finally:
        console.close()
