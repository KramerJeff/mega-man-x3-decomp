import ctypes

from tools.host import load_host
from tools.rom import fmt_addr

BUTTONS = ("b", "y", "select", "start", "up", "down", "left", "right", "a", "x", "l", "r")
PICTURE_BYTES = 512 * 480 * 4
PLAYED, LAGGED, DROPPED = range(3)


def button_mask(names):
    mask = 0
    for name in filter(None, names.split("+")):
        if name not in BUTTONS:
            raise ValueError(f"unknown button {name!r}")
        mask |= 1 << BUTTONS.index(name)
    return mask


class Console:
    def __init__(self, rom, facts=False):
        self.lib = load_host()
        self.handle = self.lib.console_new(rom, len(rom))
        if not self.handle:
            raise ValueError(f"cannot run a ROM of {len(rom)} bytes")
        if facts and not self.lib.console_log(self.handle):
            raise MemoryError("no room for the fact log")
        self.ram = (ctypes.c_uint8 * 0x20000).from_address(self.lib.console_ram(self.handle))
        self.vram = (ctypes.c_uint16 * 0x8000).from_address(self.lib.console_vram(self.handle))
        self.cgram = (ctypes.c_uint16 * 0x100).from_address(self.lib.console_cgram(self.handle))
        self.oam = (ctypes.c_uint16 * 0x100).from_address(self.lib.console_oam(self.handle))

    def close(self):
        if self.handle:
            self.lib.console_free(self.handle)
            self.handle = None

    def frame(self, buttons=0, draw=True):
        self.lib.console_frame(self.handle, buttons, draw)

    def _check(self, is_done):
        if not is_done:
            raise RuntimeError(f"the game is stuck at {fmt_addr(self.lib.console_pc(self.handle))}")

    def start_steps(self):
        self._check(self.lib.console_start_steps(self.handle))

    def step(self, buttons=0, kind=PLAYED, cut=0):
        self._check(self.lib.console_step(self.handle, buttons, kind, cut))

    def picture(self):
        pixels = ctypes.create_string_buffer(PICTURE_BYTES)
        self.lib.console_picture(self.handle, pixels)
        return pixels.raw

    def save(self):
        data = ctypes.create_string_buffer(self.lib.console_save(self.handle, None))
        self.lib.console_save(self.handle, data)
        return data.raw

    def load(self, state):
        if not self.lib.console_load(self.handle, state, len(state)):
            raise ValueError("this state does not fit the console")

    def write_facts(self, path):
        if not self.lib.console_write_facts(self.handle, str(path).encode()):
            raise OSError(f"cannot write {path}")
