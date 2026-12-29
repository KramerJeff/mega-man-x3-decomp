import sys
from dataclasses import dataclass

from tools.rom import fmt_addr, load_rom, rom_path, snes_to_pc

GRAPHICS_LIST = 0x06F732
GRAPHICS_COUNT = 221
GRAPHICS_KIND = "packed_graphics"


@dataclass
class Layout:
    width: int
    height: int
    screens: int
    cells: bytes
    end: int


def _next(at):
    return at + 1 if at & 0xFFFF != 0xFFFF else (at & 0xFF0000) + 0x018000


def unpack_layout(rom, at):
    pc = snes_to_pc(at)
    width, height, screens = rom[pc : pc + 3]
    pc += 3
    cells = bytearray()
    while rom[pc] != 0xFF:
        run, value = rom[pc], rom[pc + 1]
        step = 0 if run & 0x80 else 1
        cells.extend((value + step * n) & 0xFF for n in range(run & 0x7F))
        pc += 2
    return Layout(width, height, screens, bytes(cells), at + pc + 1 - snes_to_pc(at))


def unpack_graphics(rom, at, size):
    out = bytearray()

    def take():
        nonlocal at
        value = rom[snes_to_pc(at)]
        at = _next(at)
        return value

    while len(out) < size:
        flags = take()
        for bit in range(7, -1, -1):
            if not flags >> bit & 1:
                out.append(take())
            else:
                first, low = take(), take()
                distance = (first & 3) << 8 | low
                if not 0 < distance <= len(out):
                    raise ValueError(f"copy from before the start at ${at:06X}")
                for _ in range(first >> 2):
                    out.append(out[-distance])
            if len(out) >= size:
                break
    if len(out) > size:
        raise ValueError(f"stream overruns its size at ${at:06X}")
    return bytes(out), at


def graphics_assets(rom, table=GRAPHICS_LIST, count=GRAPHICS_COUNT):
    found = {}
    for number in range(count):
        pc = snes_to_pc(table) + 5 * number
        start = int.from_bytes(rom[pc : pc + 3], "little")
        _, end = unpack_graphics(rom, start, int.from_bytes(rom[pc + 3 : pc + 5], "little"))
        found.setdefault(start, (f"{GRAPHICS_KIND}_{number:03d}", end))
    assets = []
    for start, (name, end) in sorted(found.items()):
        border = (start & 0xFF0000) + 0x10000
        if end <= border or end == border + 0x8000:
            assets.append((name, start, min(end, border) - start))
        else:
            assets += [(f"{name}_a", start, border - start), (f"{name}_b", border + 0x8000, end - border - 0x8000)]
    return assets


def asset_lines(assets):
    return "".join(
        f'- {{name: {name}, start: "{fmt_addr(start)}", length: {length}, kind: {GRAPHICS_KIND}}}\n'
        for name, start, length in assets
    )


def main():
    sys.stdout.write(asset_lines(graphics_assets(load_rom(rom_path()))))
    return 0


if __name__ == "__main__":
    sys.exit(main())
