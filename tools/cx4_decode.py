from typing import NamedTuple

SHIFTS = (0, 1, 8, 16)

REGISTERS = {
    0x01: "product_high",
    0x02: "product_low",
    0x03: "data",
    0x08: "table_value",
    0x0C: "ram_value",
    0x13: "address",
    0x1C: "ram_pointer",
    0x20: "pc",
    0x28: "page_register",
    0x2E: "rom_read",
    0x2F: "ram_bus",
    0x50: "zero",
    0x51: "ffffff",
    0x52: "00ff00",
    0x53: "ff0000",
    0x54: "00ffff",
    0x55: "ffff00",
    0x56: "800000",
    0x57: "7fffff",
    0x58: "008000",
    0x59: "007fff",
    0x5A: "ff7fff",
    0x5B: "ffff7f",
    0x5C: "010000",
    0x5D: "feffff",
    0x5E: "000100",
    0x5F: "00feff",
    **{0x60 + i: f"r{i}" for i in range(16)},
}


class Macro(NamedTuple):
    name: str
    base: int
    args: str


class Op(NamedTuple):
    macro: Macro
    values: tuple


CONDITIONS = ("", "_eq", "_cs", "_mi", "_vs")
SKIPS = (("vc", "vs"), ("cc", "cs"), ("ne", "eq"), ("pl", "mi"))
MATH = {0x12: "cmp_from", 0x14: "cmp", 0x20: "add", 0x22: "sub_from", 0x24: "sub", 0x28: "xnor", 0x2A: "xor", 0x2C: "and", 0x2E: "or"}
SHIFT_OPS = {0x30: "shr", 0x32: "asr", 0x34: "ror", 0x36: "shl"}


def _macros():
    fixed = {
        "nop": 0x0000, "wait": 0x1C00, "return": 0x3C00, "next_address": 0x4000, "sign8": 0x5900, "sign16": 0x5A00,
        "table": 0x7000, "clear": 0xF800, "stop": 0xFC00,
    }
    found = [Macro(name, base, "") for name, base in fixed.items()]
    for i, condition in enumerate(CONDITIONS):
        for name, group in (("jump", 2), ("call", 0x0A)):
            base = (group + i) << 10
            found += [Macro(name + condition, base, "b"), Macro(f"{name}{condition}_far", base | 0x200, "b")]
    for i, names in enumerate(SKIPS):
        found += [Macro(f"skip_{name}", 0x2400 | i << 8 | value, "") for value, name in enumerate(names)]
    for group, name in MATH.items():
        found += [Macro(name, group << 10, "sr"), Macro(name + "_imm", group << 10 | 0x400, "sb")]
    for group, name in SHIFT_OPS.items():
        found += [Macro(name, group << 10, "r"), Macro(name + "_imm", group << 10 | 0x400, "b")]
    for i, name in enumerate(("load", "load_data", "load_address", "load_page")):
        found += [Macro(name, 0x6000 | i << 8, "r"), Macro(name + "_imm", 0x6400 | i << 8, "b")]
    found += [Macro("ram_read", 0x6800, "n"), Macro("ram_read_at", 0x6C00, "nb")]
    found += [Macro("ram_write", 0xE800, "n"), Macro("ram_write_at", 0xEC00, "nb")]
    found += [Macro("table_at", 0x7400, "t"), Macro("page", 0x7C00, "b"), Macro("page_high", 0x7D00, "b")]
    found += [Macro("mul", 0x9800, "r"), Macro("mul_imm", 0x9C00, "b")]
    found += [Macro("store", 0xE000, "r"), Macro("store_data", 0xE100, "r"), Macro("swap", 0xF000, "g")]
    return found


MACROS = _macros()
FIELDS = {
    "b": ("value", 0, range(0x100)),
    "r": ("register", 0, tuple(REGISTERS)),
    "g": ("register", 0, range(0x60, 0x70)),
    "s": ("shift", 8, range(4)),
    "n": ("byte", 8, range(3)),
    "t": ("index", 0, range(0x400)),
}


def _build():
    words = {}
    for macro in MACROS:
        combos = [()]
        for arg in macro.args:
            combos = [c + (v,) for c in combos for v in FIELDS[arg][2]]
        for values in combos:
            word = encode(Op(macro, values))
            if word in words:
                raise ValueError(f"{word:04X} is both {words[word].macro.name} and {macro.name}")
            words[word] = Op(macro, values)
    return words


def encode(op):
    word = op.macro.base
    for arg, value in zip(op.macro.args, op.values):
        word |= value << FIELDS[arg][1]
    return word


WORDS = _build()


def decode(word):
    return WORDS.get(word)


def _text(arg, value):
    if arg in "rg":
        return f"!cx_{REGISTERS[value]}"
    if arg == "s":
        return str(SHIFTS[value])
    if arg == "n":
        return str(value)
    return f"${value:0{3 if arg == 't' else 2}X}"


def format_op(op, value=None):
    texts = [value if value is not None and arg == "b" else _text(arg, v) for arg, v in zip(op.macro.args, op.values)]
    return f"%cx_{op.macro.name}({', '.join(texts)})"


def macro_lines():
    lines = [f"!cx_{name} = ${number:02X}" for number, name in REGISTERS.items()]
    lines += [
        "function cx_word(label) = (label-cx4_program)/2",
        "function cx_offset(label) = cx_word(label)&$FF",
        "function cx_page(label) = cx_word(label)>>8",
        "function cx_shift(bits) = select(equal(bits,16),3,select(equal(bits,8),2,bits))",
    ]
    for macro in MACROS:
        names = [FIELDS[arg][0] for arg in macro.args]
        text = f"${macro.base:04X}"
        for arg, name in zip(macro.args, names):
            value = f"cx_shift(<{name}>)" if arg == "s" else f"(<{name}>)"
            text += f"|({value}<<{FIELDS[arg][1]})" if FIELDS[arg][1] else f"|{value}"
        lines += [f"macro cx_{macro.name}({', '.join(names)})", f"dw {text}", "endmacro"]
    return lines
