from dataclasses import dataclass, field

WIDTH_MASK = {1: 1, 8: 0xFF, 16: 0xFFFF, 24: 0xFFFFFF, 32: 0xFFFFFFFF}
WRAPS = {"add", "sub", "and", "or", "xor", "shl"}
COMPARES = {"eq": "==", "ne": "!=", "ult": "<", "uge": ">=", "ugt": ">", "ule": "<="}
OPPOSITE = {"eq": "ne", "ne": "eq", "ult": "uge", "uge": "ult", "ugt": "ule", "ule": "ugt", "minus": "plus", "plus": "minus", "both": "either", "either": "both"}
SIGN = {"add": "+", "sub": "-", "and": "&", "or": "|", "xor": "^", "shl": "<<", "shr": ">>"}


@dataclass(frozen=True)
class Value:
    op: str
    width: int
    args: tuple = ()
    data: object = None

    def __post_init__(self):
        object.__setattr__(self, "_hash", hash((self.op, self.width, self.args, self.data)))

    def __hash__(self):
        return self._hash

    def __eq__(self, other):
        return self is other or isinstance(other, Value) and self._hash == other._hash and (self.op, self.width, self.data, self.args) == (other.op, other.width, other.data, other.args)


def const(number, width):
    return Value("const", width, (), number & WIDTH_MASK[width])


def is_const(value, number=None):
    return value.op == "const" and (number is None or value.data == number & WIDTH_MASK[value.width])


FALSE = const(0, 1)
TRUE = const(1, 1)


def low(value):
    if value.width == 8:
        return value
    if value.op == "const":
        return const(value.data, 8)
    if value.op == "pair":
        return value.args[1]
    if value.op == "wide":
        return value.args[0]
    if value.op == "and" and is_const(value.args[1]):
        return combine("and", low(value.args[0]), const(value.args[1].data, 8))
    if value.op == "load":
        return Value("load", 8, value.args, value.data)
    return Value("low", 8, (value,))


def high(value):
    if value.op == "const":
        return const(value.data >> 8, 8)
    if value.op == "pair":
        return value.args[0]
    if value.op == "wide":
        return const(0, 8)
    return Value("high", 8, (value,))


def wide(value):
    if value.width == 16:
        return value
    return const(value.data, 16) if value.op == "const" else Value("wide", 16, (value,))


def pair(upper, lower):
    if upper.op == "const" and lower.op == "const":
        return const(upper.data << 8 | lower.data, 16)
    if is_const(upper, 0):
        return wide(lower)
    if upper.op == "high" and low(upper.args[0]) == lower:
        return upper.args[0]
    return Value("pair", 16, (upper, lower))


def combine(op, a, b):
    width = a.width
    if a.op == "const" and b.op == "const":
        left, right = a.data, b.data
        result = {"add": left + right, "sub": left - right, "and": left & right, "or": left | right, "xor": left ^ right, "shl": left << right, "shr": left >> right}[op]
        return const(result, width)
    if a.op == "const" and op in ("add", "and", "or", "xor"):
        a, b = b, a
    if is_const(b, 0) and op != "and":
        return a
    if op == "and":
        if is_const(b, 0):
            return b
        if is_const(b, WIDTH_MASK[width]):
            return a
        if width == 16 and is_const(b) and b.data <= 0xFF:
            return wide(combine("and", low(a), const(b.data, 8)))
        if a.op == "and" and b.op == "const" and a.args[1].op == "const":
            return combine("and", a.args[0], const(a.args[1].data & b.data, width))
    if op == "or" and is_const(b) and a.op == "or" and is_const(a.args[1]):
        return combine("or", a.args[0], const(a.args[1].data | b.data, width))
    if op in ("add", "sub") and b.op == "const" and a.op in ("add", "sub") and a.args[1].op == "const":
        total = (a.args[1].data if a.op == "add" else -a.args[1].data) + (b.data if op == "add" else -b.data)
        return combine("add", a.args[0], const(total, width))
    if op == "add" and b.op == "const" and b.data == 1 and a.op == "xor" and is_const(a.args[1], -1):
        return combine("sub", const(0, width), a.args[0])
    if op in ("shl", "shr") and a.op == op and a.args[1].op == "const" and b.op == "const":
        total = a.args[1].data + b.data
        return const(0, width) if total >= width else combine(op, a.args[0], const(total, width))
    if op in ("shl", "shr") and b.op == "const" and b.data >= width:
        return const(0, width)
    return Value(op, width, (a, b))


def compare(op, a, b):
    if a.op == "const" and b.op == "const":
        return TRUE if {"eq": a.data == b.data, "ne": a.data != b.data, "ult": a.data < b.data, "uge": a.data >= b.data, "ugt": a.data > b.data, "ule": a.data <= b.data}[op] else FALSE
    if op in ("eq", "ne") and a.op == "wide" and is_const(b) and b.data <= 0xFF:
        return compare(op, a.args[0], const(b.data, 8))
    if op == "uge" and is_const(b, 0):
        return TRUE
    if op == "ult" and is_const(b, 0):
        return FALSE
    return Value(op, 1, (a, b))


def invert(value):
    if value.op == "const":
        return const(value.data ^ 1, 1)
    if value.op in ("both", "either"):
        return Value(OPPOSITE[value.op], 1, tuple(invert(a) for a in value.args))
    if value.op in OPPOSITE:
        return Value(OPPOSITE[value.op], 1, value.args)
    return value.args[0] if value.op == "not" else Value("not", 1, (value,))


def is_zero(value):
    return compare("eq", value, const(0, value.width))


def is_minus(value):
    top = 1 << value.width - 1
    if value.op == "const":
        return TRUE if value.data & top else FALSE
    if value.op == "wide":
        return FALSE
    if value.op == "high":
        return is_minus(value.args[0])
    if value.op == "pair":
        return is_minus(value.args[0])
    if value.op == "and" and is_const(value.args[1]):
        return is_minus(value.args[0]) if value.args[1].data & top else FALSE
    if value.op == "or" and is_const(value.args[1]) and value.args[1].data & top:
        return TRUE
    if value.op == "shl" and is_const(value.args[1]):
        return has_bit(value.args[0], value.width - 1 - value.args[1].data)
    return Value("minus", 1, (value,))


def has_bit(value, number):
    return invert(is_zero(combine("and", value, const(1 << number, value.width))))


def as_number(flag, width):
    return const(flag.data, width) if flag.op == "const" else Value("number", width, (flag,))


def carry_of_sum(a, b, carry):
    if is_const(carry, 0) and (is_const(a, 0) or is_const(b, 0)):
        return FALSE
    if is_const(carry, 0) and b.op == "const":
        return compare("uge", a, const((1 << a.width) - b.data, a.width))
    return Value("overflows", 1, (a, b, carry))


def carry_of_difference(a, b, carry):
    if is_const(carry, 1):
        return compare("uge", a, b)
    if is_const(carry, 0):
        return compare("ugt", a, b)
    return Value("no_borrow", 1, (a, b, carry))


def number_text(value):
    number = value.data
    if value.width == 1:
        return "true" if number else "false"
    return f"{number}u" if number < 10 else f"0x{number:0{value.width // 4}X}u"


@dataclass
class Printer:
    leaf: object
    special: dict = field(default_factory=dict)

    def text(self, value, exact=True, inner=False):
        found = self.leaf(value, exact)
        if found is not None:
            return found
        op = value.op
        if op == "const":
            return number_text(value)
        kind = f"uint{value.width}_t" if value.width in (8, 16) else "uint32_t"
        if op in WRAPS or op == "shr":
            a, b = value.args
            keep = op == "shr"
            if op == "sub" and is_const(a, 0):
                text = f"0u - {self.text(b, False, True)}"
            elif op == "add" and is_const(b) and b.data >= 1 << value.width - 1 and b.data > WIDTH_MASK[value.width] - 0x400:
                text = f"{self.text(a, keep, True)} - {number_text(const(-b.data, value.width))}"
            else:
                right = f"{b.data}" if op in ("shl", "shr") and b.op == "const" else self.text(b, keep, True)
                text = f"{self.text(a, keep, True)} {SIGN[op]} {right}"
            if exact and op not in ("and", "or", "xor", "shr"):
                return f"({kind})({text})"
            return f"({text})" if inner else text
        if op == "low":
            return f"(uint8_t){self.text(value.args[0], False, True)}" if exact else self.text(value.args[0], False, inner)
        if op == "high":
            return f"high_byte({self.text(value.args[0], True)})"
        if op == "wide":
            return self.text(value.args[0], True, inner)
        if op == "pair":
            text = f"({self.text(value.args[0], True, True)} << 8) | {self.text(value.args[1], True, True)}"
            return f"(uint16_t)({text})" if exact else f"({text})" if inner else text
        if op in COMPARES:
            a, b = value.args
            text = f"{self.text(a, True, True)} {COMPARES[op]} {self.text(b, True, True)}"
            return f"({text})" if inner else text
        if op in ("minus", "plus"):
            a = value.args[0]
            top = number_text(const(1 << a.width - 1, a.width))
            plain = self.text(a, False)
            if a.op == "sub" and " " in plain and not plain.endswith(")"):
                text = f"(int{a.width}_t)({plain}) {'<' if op == 'minus' else '>='} 0"
            else:
                text = f"({self.text(a, True, True)} & {top}) {'!=' if op == 'minus' else '=='} 0u"
            return f"({text})" if inner else text
        if op == "not":
            return f"!{self.text(value.args[0], True, True)}"
        if op in ("both", "either"):
            text = f" {'&&' if op == 'both' else '||'} ".join(self.text(a, True, a.op in ("both", "either") and a.op != op) for a in value.args)
            return f"({text})" if inner else text
        if op == "number":
            text = f"{self.text(value.args[0], True, True)} ? 1u : 0u"
            return f"({text})"
        if op == "overflows":
            a, b, carry = value.args
            more = "" if is_const(carry, 0) else f" + {self.text(as_number(carry, value.args[0].width), True, True)}"
            top = "0xFFu" if a.width == 8 else "0xFFFFu"
            text = f"(uint32_t){self.text(a, True, True)} + {self.text(b, True, True)}{more} > {top}"
            return f"({text})" if inner else text
        if op == "no_borrow":
            a, b, carry = value.args
            text = f"(uint32_t){self.text(a, True, True)} + {self.text(as_number(carry, a.width), True, True)} > {self.text(b, True, True)}"
            return f"({text})" if inner else text
        raise KeyError(op)
