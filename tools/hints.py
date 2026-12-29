import os
from dataclasses import dataclass, field, fields

import yaml

from tools.flag_flow import KEPT
from tools.offset_words import FORMS
from tools.rom import canonical, fmt_addr, is_rom_address, parse_snes_addr, pc_or_none
from tools.logged_pointers import LoggedPointers, load_pointers
from tools.pointer_tables import FORMS as POINTER_FORMS, TABLES as POINTER_LISTS
from tools.sound import KINDS, Driver, SoundMap
from tools.structs import SNAKE_CASE, load_project_structs


@dataclass
class Entry:
    addr: int
    m8: bool
    x8: bool


@dataclass
class JumpTable:
    at: int
    table: int
    count: int
    bank: int
    auto: bool = False


@dataclass
class CodePointer:
    at: int
    bank: int
    m8: bool
    x8: bool


@dataclass
class CodePointerHalves:
    hi: int
    lo: int
    bank: int
    m8: bool
    x8: bool


@dataclass
class DataPointer:
    at: int
    bank: int


@dataclass
class DataPointerPair:
    lo: int
    bank_at: int
    bank: int | None = None


@dataclass
class DataPointerHalves:
    hi: int
    lo: int
    bank: int


@dataclass
class DataTable:
    table: int
    count: int
    bank: int


@dataclass
class LongDataTable:
    table: int
    count: int
    record: bool = False


@dataclass
class RecordPointers:
    start: int
    stride: int
    offset: int
    bank: int
    count: int = None
    end: int = None
    end_byte: int = None
    long: bool = False


@dataclass
class CodeTable:
    table: int
    count: int
    bank: int
    m8: bool
    x8: bool
    stride: int = None
    long: bool = False

    def __post_init__(self):
        if self.stride is None:
            self.stride = 3 if self.long else 2


@dataclass
class OffsetTable:
    base: int
    end: int
    note: str
    form: str | None = None


@dataclass
class PointerTable:
    at: list
    form: str
    to: str | None = None
    bank: int | None = None
    count: int | None = None


@dataclass
class PointerBytes:
    lo: int
    hi: int
    bank: int


@dataclass
class DirectPage:
    at: int
    value: int | None
    struct: str | None


@dataclass
class ObjectTable:
    table: int
    struct: str


@dataclass
class IndexRegister:
    at: int
    reg: str
    struct: str


@dataclass
class IndexedBase:
    at: int
    symbol: str


@dataclass
class RamCode:
    source: int
    run: int
    size: int


@dataclass
class Cx4Program:
    at: int
    words: int
    entries: list


@dataclass
class Hints:
    jump_tables: list = field(default_factory=list)
    returns: dict = field(default_factory=dict)
    entries: list = field(default_factory=list)
    reject: list = field(default_factory=list)
    code_pointers: list = field(default_factory=list)
    code_tables: list = field(default_factory=list)
    inline_args: dict = field(default_factory=dict)
    data_banks: dict = field(default_factory=dict)
    code_pointer_halves: list = field(default_factory=list)
    data_tables: list = field(default_factory=list)
    record_pointers: list = field(default_factory=list)
    data_pointers: list = field(default_factory=list)
    data_pointer_pairs: list = field(default_factory=list)
    data_pointer_halves: list = field(default_factory=list)
    offset_tables: list = field(default_factory=list)
    long_data_tables: list = field(default_factory=list)
    direct_pages: list = field(default_factory=list)
    index_registers: list = field(default_factory=list)
    indexed_bases: list = field(default_factory=list)
    not_routines: list = field(default_factory=list)
    ram_code: list = field(default_factory=list)
    plp_flags: dict = field(default_factory=dict)
    ram_jumps: list = field(default_factory=list)
    flags: dict = field(default_factory=dict)
    stale_calls: list = field(default_factory=list)
    unused_code: list = field(default_factory=list)
    pointer_tables: list = field(default_factory=list)
    pointer_bytes: list = field(default_factory=list)
    logged_pointers: LoggedPointers = field(default_factory=LoggedPointers)
    cx4_programs: list = field(default_factory=list)
    sound: list = field(default_factory=list)
    object_tables: list = field(default_factory=list)


def parse_addr(value):
    if isinstance(value, int):
        return value
    if isinstance(value, str) and ":" in value:
        text = value.strip()
        return parse_snes_addr(text) | ((int(text[1:3], 16) & 0x80) << 16)
    text = str(value).strip()
    if text.startswith("$"):
        return int(text[1:], 16)
    return int(text, 0)


SECTIONS = {f.name for f in fields(Hints)} - {"logged_pointers"}

ITEM_KEYS = {
    "jump_tables": ("at", "table", "count", "bank"),
    "entries": ("addr", "m8", "x8"),
    "unused_code": ("addr", "m8", "x8"),
    "code_pointers": ("at", "bank", "m8", "x8"),
    "code_pointer_halves": ("hi", "lo", "bank", "m8", "x8"),
    "data_tables": ("table", "count", "bank"),
    "record_pointers": ("start", "stride", "offset"),
    "data_pointers": ("at", "bank"),
    "data_pointer_pairs": ("lo", "bank_at", "bank"),
    "data_pointer_halves": ("hi", "lo", "bank"),
    "code_tables": ("table", "count", "bank", "m8", "x8"),
    "offset_tables": ("base", "end", "note"),
    "pointer_tables": ("at", "form"),
    "pointer_bytes": ("lo", "hi", "bank"),
    "long_data_tables": ("table", "count"),
    "direct_pages": ("at",),
    "index_registers": ("at", "reg", "struct"),
    "indexed_bases": ("at", "symbol"),
    "ram_code": ("source", "run", "size"),
    "cx4_programs": ("at", "words", "entries"),
    "sound": ("table",),
    "object_tables": ("table", "struct"),
}
OPTIONAL_KEYS = {
    "sound": ("driver", *KINDS, "strays"),
    "offset_tables": ("form",),
    "pointer_tables": ("to", "bank", "count"),
    "code_tables": ("stride", "long"),
    "record_pointers": ("bank", "count", "end", "end_byte", "long"),
    "direct_pages": ("value", "struct"),
}


def _addr(where, key, value):
    if isinstance(value, bool):
        raise ValueError(f"{where}: bad address {value!r} for {key}")
    try:
        return parse_addr(value)
    except (ValueError, TypeError):
        raise ValueError(f"{where}: bad address {value!r} for {key}") from None


def _flag(where, key, value):
    if not isinstance(value, bool):
        raise ValueError(f"{where}: {key} must be a boolean")
    return value


def _items(raw, section):
    items = raw.get(section) or []
    if not isinstance(items, list):
        raise ValueError(f"{section}: expected a list")
    required = ITEM_KEYS[section]
    allowed = set(required) | set(OPTIONAL_KEYS.get(section, ()))
    for index, item in enumerate(items):
        where = f"{section}[{index}]"
        if not isinstance(item, dict):
            raise ValueError(f"{where}: expected a mapping")
        for key in required:
            if key not in item:
                raise ValueError(f"{where}: missing {key}")
        for key in item:
            if key not in allowed:
                raise ValueError(f"{where}: unknown key {key}")
        yield where, item


def _positive(where, item, key):
    value = item[key]
    if not isinstance(value, int) or isinstance(value, bool) or value < 1:
        raise ValueError(f"{where}: {key} must be a positive integer")
    return value


def _bounded(where, key, value, limit):
    if isinstance(value, bool):
        raise ValueError(f"{where}: bad value {value!r} for {key}")
    try:
        number = parse_addr(value)
    except (ValueError, TypeError):
        raise ValueError(f"{where}: bad value {value!r} for {key}") from None
    if number < 0 or number > limit:
        raise ValueError(f"{where}: {key} {value!r} is out of range")
    return number


def _record_pointers(where, r):
    given = [key for key in ("count", "end", "end_byte") if key in r]
    if len(given) != 1:
        raise ValueError(f"{where}: needs exactly one of count, end, end_byte")
    stride = _positive(where, r, "stride")
    offset = r["offset"]
    if not isinstance(offset, int) or isinstance(offset, bool) or offset < 0:
        raise ValueError(f"{where}: offset must be a non-negative integer")
    long = _flag(where, "long", r["long"]) if "long" in r else False
    if long and "bank" in r:
        raise ValueError(f"{where}: long record_pointers take no bank")
    if not long and "bank" not in r:
        raise ValueError(f"{where}: missing bank")
    width = 3 if long else 2
    if offset + width > stride:
        raise ValueError(f"{where}: offset {offset} leaves no room for a word inside stride {stride}")
    return RecordPointers(
        _addr(where, "start", r["start"]),
        stride,
        offset,
        None if long else _addr(where, "bank", r["bank"]),
        _positive(where, r, "count") if "count" in r else None,
        _bounded(where, "end", r["end"], 0xFFFF) if "end" in r else None,
        _bounded(where, "end_byte", r["end_byte"], 0xFF) if "end_byte" in r else None,
        long,
    )


POINTER_MNEMONICS = {"LDA", "LDX", "LDY", "ADC", "CMP", "CPX", "CPY", "PEA"}
HALF_LOADS = {("LDA", "immediate_m"), ("LDX", "immediate_x"), ("LDY", "immediate_x")}


def _offset_table(where, o):
    base = _addr(where, "base", o["base"])
    end = _addr(where, "end", o["end"])
    note = o["note"]
    if not isinstance(note, str) or not SNAKE_CASE.match(note):
        raise ValueError(f"{where}: note {note!r} must be snake_case")
    if canonical(base) >> 16 != canonical(end) >> 16:
        raise ValueError(f"{where}: base and end must be in the same bank")
    if canonical(base) >= canonical(end):
        raise ValueError(f"{where}: base {fmt_addr(canonical(base))} must be before end {fmt_addr(canonical(end))}")
    form = o.get("form")
    if form is not None and form not in FORMS:
        raise ValueError(f"{where}: form {form!r} is not one of {', '.join(sorted(FORMS))}")
    return OffsetTable(base, end, note, form)


def _listed(value):
    return value if isinstance(value, list) else [value]


def _pointer_table(where, item):
    form, to = item["form"], item.get("to")
    if form not in POINTER_FORMS:
        raise ValueError(f"{where}: form {form!r} is not one of {', '.join(sorted(POINTER_FORMS))}")
    if to is not None and (form not in POINTER_LISTS or to not in POINTER_FORMS):
        raise ValueError(f"{where}: {form} cannot lead to {to!r}")
    return PointerTable(
        [_addr(where, "at", at) for at in _listed(item["at"])], form, to,
        _bounded(where, "bank", item["bank"], 0x7F) if "bank" in item else None,
        _positive(where, item, "count") if "count" in item else None,
    )


def _struct_name(where, item):
    if not isinstance(item["struct"], str) or not SNAKE_CASE.match(item["struct"]):
        raise ValueError(f"{where}: struct {item['struct']!r} must be a snake_case struct name")
    return item["struct"]


def _direct_page(where, d):
    given = [key for key in ("value", "struct") if key in d]
    if len(given) != 1:
        raise ValueError(f"{where}: needs exactly one of value, struct")
    at = _addr(where, "at", d["at"])
    if "value" in d:
        return DirectPage(at, _bounded(where, "value", d["value"], 0xFFFF), None)
    return DirectPage(at, None, _struct_name(where, d))


def _index_register(where, item):
    at = _addr(where, "at", item["at"])
    if item["reg"] not in ("x", "y"):
        raise ValueError(f"{where}: reg {item['reg']!r} must be x or y")
    return IndexRegister(at, item["reg"], _struct_name(where, item))


def _indexed_base(where, item):
    at = _addr(where, "at", item["at"])
    if not isinstance(item["symbol"], str) or not SNAKE_CASE.match(item["symbol"]):
        raise ValueError(f"{where}: symbol {item['symbol']!r} must be a snake_case symbol name")
    return IndexedBase(at, item["symbol"])


def _ram_code(where, item):
    block = RamCode(_addr(where, "source", item["source"]), _addr(where, "run", item["run"]), _bounded(where, "size", item["size"], 0x8000))
    source, run = canonical(block.source), canonical(block.run)
    if block.size < 1:
        raise ValueError(f"{where}: size must be at least 1")
    if not is_rom_address(source):
        raise ValueError(f"{where}: source {fmt_addr(source)} is not in the ROM")
    if run >> 16 not in (0x7E, 0x7F) and (run >> 16 >= 0x40 or run & 0xFFFF >= 0x2000):
        raise ValueError(f"{where}: run {fmt_addr(run)} is not in RAM")
    if (source & 0xFFFF) + block.size > 0x10000 or (run & 0xFFFF) + block.size > 0x10000:
        raise ValueError(f"{where}: runs past the end of the bank")
    return block


def _cx4_program(where, item):
    start = canonical(_addr(where, "at", item["at"]))
    words = _bounded(where, "words", item["words"], 0x4000)
    if words < 1 or not is_rom_address(start) or (start & 0xFFFF) + 2 * words > 0x10000:
        raise ValueError(f"{where}: the program must fit in one ROM bank")
    if not isinstance(item["entries"], list) or not item["entries"]:
        raise ValueError(f"{where}: entries must be a list of addresses")
    entries = [canonical(_addr(where, "entries", e)) for e in item["entries"]]
    for entry in entries:
        if not start <= entry < start + 2 * words or (entry - start) % 2:
            raise ValueError(f"{where}: entry {fmt_addr(entry)} is not a word of the program")
    _check_unique("cx4_programs", entries)
    return Cx4Program(start, words, entries)


def _sound(where, item):
    def listed(key, value):
        if not isinstance(value, list):
            raise ValueError(f"{where}: {key} must be a list of addresses")
        return tuple(_bounded(where, key, _addr(where, key, a), 0xFFFF) for a in value)

    driver = None
    if "driver" in item:
        raw = item["driver"]
        if not isinstance(raw, dict) or not {"at", "entries"} <= set(raw) <= {"at", "entries", "code_tables", "data"}:
            raise ValueError(f"{where}: driver needs at and entries, and may have code_tables and data")
        tables = tuple((_addr(where, "code_tables", t["at"]), _positive(where, t, "count")) for t in raw.get("code_tables", []))
        driver = Driver(_addr(where, "at", raw["at"]), listed("entries", raw["entries"]), tables, listed("data", raw.get("data", [])))
    kinds = {kind: listed(kind, item[kind]) for kind in (*KINDS, "strays") if kind in item}
    _check_unique("sound", [a for found in kinds.values() for a in found])
    return SoundMap(canonical(_addr(where, "table", item["table"])), driver, **kinds)


def check_ram_code_overlaps(blocks):
    ordered = sorted(blocks, key=lambda b: canonical(b.source))
    for first, second in zip(ordered, ordered[1:]):
        if canonical(second.source) < canonical(first.source) + first.size:
            raise ValueError(f"ram_code {fmt_addr(canonical(first.source))} and {fmt_addr(canonical(second.source))} overlap")


def check_index_register_structs(hints, structs):
    for i in hints.index_registers:
        if i.struct not in structs:
            raise ValueError(f"index_registers {fmt_addr(canonical(i.at))}: unknown struct {i.struct}")


def check_direct_page_structs(hints, structs):
    for d in hints.direct_pages:
        if d.struct is not None and d.struct not in structs:
            raise ValueError(f"direct_pages {fmt_addr(canonical(d.at))}: unknown struct {d.struct}")


def check_offset_overlaps(tables):
    ordered = sorted(tables, key=lambda t: canonical(t.base))
    for first, second in zip(ordered, ordered[1:]):
        if canonical(second.base) <= canonical(first.end):
            raise ValueError(f"offset_tables {first.note} and {second.note} overlap")


def _in_bank(rom, at, width):
    pc = pc_or_none(rom, at)
    return pc is not None and (at & 0xFFFF) + width <= 0x10000 and pc + width <= len(rom)


def record_pointer_sites(rom, rp):
    start = canonical(rp.start)
    width = 2 if rp.end is not None else 1 if rp.end_byte is not None else 0
    if not _in_bank(rom, start, 0):
        raise ValueError(f"record_pointers {fmt_addr(start)}: start outside the ROM")
    sites = []
    while rp.count is None or len(sites) < rp.count:
        at = start + rp.stride * len(sites)
        if rp.count is None:
            if not _in_bank(rom, at, width):
                raise ValueError(f"record_pointers {fmt_addr(start)}: no terminator before the end of the bank")
            pc = pc_or_none(rom, at)
            if int.from_bytes(rom[pc:pc + width], "little") == (rp.end if rp.end is not None else rp.end_byte):
                break
        if not _in_bank(rom, at + rp.offset, 3 if rp.long else 2):
            if rp.count is None:
                raise ValueError(f"record_pointers {fmt_addr(start)}: no terminator before the end of the bank")
            raise ValueError(f"record_pointers {fmt_addr(start)}: record {len(sites)} runs past the bank")
        sites.append(at + rp.offset)
    return sites


def record_pointer_span(rom, rp):
    start = canonical(rp.start)
    return start, start + rp.stride * len(record_pointer_sites(rom, rp))


def expand_record_pointers(rom, rp):
    if rp.long:
        return []
    return [DataTable(site, 1, rp.bank) for site in record_pointer_sites(rom, rp)]


def expand_long_record_pointers(rom, rp):
    if not rp.long:
        return []
    return [LongDataTable(site, 1, record=True) for site in record_pointer_sites(rom, rp)]


def _return_flags(key, value):
    if value == "keep":
        return KEPT
    return _flag_pair(f"returns {fmt_addr(key)}", value)


def _flag_pair(where, value):
    if isinstance(value, dict) and set(value) == {"m8", "x8"}:
        return _flag(where, "m8", value["m8"]), _flag(where, "x8", value["x8"])
    if isinstance(value, (list, tuple)) and len(value) == 2:
        return _flag(where, "m8", value[0]), _flag(where, "x8", value[1])
    raise ValueError(f"{where}: expected [m8, x8] or {{m8:, x8:}}")


def _entries(raw, section):
    return [
        Entry(_addr(where, "addr", e["addr"]), _flag(where, "m8", e["m8"]), _flag(where, "x8", e["x8"]))
        for where, e in _items(raw, section)
    ]


def _flag_map(raw, section):
    found = {}
    for key, value in _mapping(raw, section).items():
        site = canonical(_addr(section, "address", key))
        found[site] = _flag_pair(f"{section} {fmt_addr(site)}", value)
    return found


def _mapping(raw, section):
    value = raw.get(section) or {}
    if not isinstance(value, dict):
        raise ValueError(f"{section}: expected a mapping")
    return value


MAPPING_SECTIONS = ("returns", "inline_args", "data_banks", "plp_flags", "flags")


def _check_mapping_keys(text):
    root = yaml.compose(text)
    if not isinstance(root, yaml.MappingNode):
        return
    names = set()
    for key_node, _ in root.value:
        if key_node.value in names:
            raise ValueError(f"section {key_node.value} is listed twice")
        names.add(key_node.value)
    for key_node, value_node in root.value:
        section = key_node.value
        if section not in MAPPING_SECTIONS or not isinstance(value_node, yaml.MappingNode):
            continue
        seen = set()
        for inner, _ in value_node.value:
            try:
                addr = canonical(parse_addr(inner.value))
            except (ValueError, TypeError):
                continue
            if addr in seen:
                raise ValueError(f"{section} {fmt_addr(addr)} is listed twice")
            seen.add(addr)


def _check_unique(section, addresses):
    seen = set()
    for addr in addresses:
        addr = canonical(addr)
        if addr in seen:
            raise ValueError(f"{section} {fmt_addr(addr)} is listed twice")
        seen.add(addr)


def _addresses(raw, section):
    listed = raw.get(section) or []
    if not isinstance(listed, list):
        raise ValueError(f"{section}: expected a list")
    return [canonical(_addr(f"{section}[{i}]", "address", a)) for i, a in enumerate(listed)]


def load_hints(path):
    with open(path, "r", encoding="utf-8") as f:
        text = f.read()
    _check_mapping_keys(text)
    raw = yaml.safe_load(text) or {}
    if not isinstance(raw, dict):
        raise ValueError("hints file must be a mapping of sections")
    for key in raw:
        if key not in SECTIONS:
            raise ValueError(f"unknown hint section {key}")
    tables = [
        JumpTable(
            _addr(where, "at", t["at"]),
            _addr(where, "table", t["table"]),
            _positive(where, t, "count"),
            _addr(where, "bank", t["bank"]),
        )
        for where, t in _items(raw, "jump_tables")
    ]
    returns = {}
    for k, v in _mapping(raw, "returns").items():
        callee = canonical(_addr("returns", "address", k))
        returns[callee] = _return_flags(callee, v)
    entries = _entries(raw, "entries")
    unused_code = _entries(raw, "unused_code")
    reject = _addresses(raw, "reject")
    not_routines = _addresses(raw, "not_routines")
    ram_jumps = _addresses(raw, "ram_jumps")
    stale_calls = _addresses(raw, "stale_calls")
    plp_flags = _flag_map(raw, "plp_flags")
    flags = _flag_map(raw, "flags")
    pointers = [
        CodePointer(
            _addr(where, "at", p["at"]),
            _addr(where, "bank", p["bank"]),
            _flag(where, "m8", p["m8"]),
            _flag(where, "x8", p["x8"]),
        )
        for where, p in _items(raw, "code_pointers")
    ]
    code_tables = []
    for where, t in _items(raw, "code_tables"):
        stride = _positive(where, t, "stride") if "stride" in t else None
        code_tables.append(
            CodeTable(
                _addr(where, "table", t["table"]),
                _positive(where, t, "count"),
                _addr(where, "bank", t["bank"]),
                _flag(where, "m8", t["m8"]),
                _flag(where, "x8", t["x8"]),
                stride,
                _flag(where, "long", t["long"]) if "long" in t else False,
            )
        )
    halves = [
        CodePointerHalves(
            _addr(where, "hi", h["hi"]),
            _addr(where, "lo", h["lo"]),
            _addr(where, "bank", h["bank"]),
            _flag(where, "m8", h["m8"]),
            _flag(where, "x8", h["x8"]),
        )
        for where, h in _items(raw, "code_pointer_halves")
    ]
    data_tables = [
        DataTable(
            _addr(where, "table", t["table"]),
            _positive(where, t, "count"),
            _addr(where, "bank", t["bank"]),
        )
        for where, t in _items(raw, "data_tables")
    ]
    long_data_tables = [
        LongDataTable(_addr(where, "table", t["table"]), _positive(where, t, "count"))
        for where, t in _items(raw, "long_data_tables")
    ]
    record_pointers = [_record_pointers(where, r) for where, r in _items(raw, "record_pointers")]
    data_pointers = [
        DataPointer(_addr(where, "at", at), _addr(where, "bank", p["bank"]))
        for where, p in _items(raw, "data_pointers")
        for at in _listed(p["at"])
    ]
    data_pointer_pairs = [
        DataPointerPair(_addr(where, "lo", p["lo"]), _addr(where, "bank_at", p["bank_at"]), _addr(where, "bank", p["bank"]))
        for where, p in _items(raw, "data_pointer_pairs")
    ]
    data_pointer_halves = [
        DataPointerHalves(_addr(where, "hi", h["hi"]), _addr(where, "lo", h["lo"]), _addr(where, "bank", h["bank"]))
        for where, h in _items(raw, "data_pointer_halves")
    ]
    offset_tables = [_offset_table(where, o) for where, o in _items(raw, "offset_tables")]
    check_offset_overlaps(offset_tables)
    pointer_bytes = [
        PointerBytes(_addr(where, "lo", b["lo"]), _addr(where, "hi", b["hi"]), _bounded(where, "bank", b["bank"], 0x7F))
        for where, b in _items(raw, "pointer_bytes")
    ]
    pointer_tables = [_pointer_table(where, item) for where, item in _items(raw, "pointer_tables")]
    direct_pages = [_direct_page(where, d) for where, d in _items(raw, "direct_pages")]
    index_registers = [_index_register(where, i) for where, i in _items(raw, "index_registers")]
    seen_index = set()
    for i in index_registers:
        key = (canonical(i.at), i.reg)
        if key in seen_index:
            raise ValueError(f"index_registers {fmt_addr(key[0])} {i.reg} is listed twice")
        seen_index.add(key)
    indexed_bases = [_indexed_base(where, b) for where, b in _items(raw, "indexed_bases")]
    ram_code = [_ram_code(where, item) for where, item in _items(raw, "ram_code")]
    check_ram_code_overlaps(ram_code)
    cx4_programs = [_cx4_program(where, item) for where, item in _items(raw, "cx4_programs")]
    if len(cx4_programs) > 1:
        raise ValueError("cx4_programs: only one program is supported")
    object_tables = [
        ObjectTable(canonical(_addr(where, "table", t["table"])), _struct_name(where, t)) for where, t in _items(raw, "object_tables")
    ]
    sound = [_sound(where, item) for where, item in _items(raw, "sound")]
    if len(sound) > 1:
        raise ValueError("sound: only one upload table is supported")
    inline_args = {}
    for key, count in _mapping(raw, "inline_args").items():
        callee = canonical(_addr("inline_args", "address", key))
        if not isinstance(count, int) or isinstance(count, bool) or count < 1:
            raise ValueError(f"inline_args {fmt_addr(callee)} needs a positive byte count")
        inline_args[callee] = count
    data_banks = {}
    for key, value in _mapping(raw, "data_banks").items():
        site = canonical(_addr("data_banks", "address", key))
        bank = _addr("data_banks", "bank", value)
        if bank < 0 or bank > 0xFF:
            raise ValueError(f"data_banks {fmt_addr(site)}: bank {value!r} is not a byte")
        data_banks[site] = bank
    _check_unique("jump_tables", (t.at for t in tables))
    _check_unique("entries", [e.addr for e in entries + unused_code])
    _check_unique("object_tables", (t.table for t in object_tables))
    _check_unique("direct_pages", (d.at for d in direct_pages))
    _check_unique("indexed_bases", (b.at for b in indexed_bases))
    _check_unique("reject", reject)
    _check_unique("not_routines", not_routines)
    _check_unique("ram_jumps", ram_jumps)
    _check_unique("stale_calls", stale_calls)
    _check_unique("code_pointers", (p.at for p in pointers))
    _check_unique("code_tables", (t.table for t in code_tables))
    _check_unique(
        "code_pointer_halves",
        [a for h in halves for a in (h.hi, h.lo)] + [p.at for p in pointers],
    )
    _check_unique("data_tables", (t.table for t in data_tables))
    _check_unique("long_data_tables", (t.table for t in long_data_tables))
    _check_unique("record_pointers", (r.start for r in record_pointers))
    _check_unique(
        "data_pointers",
        [p.at for p in data_pointers]
        + [a for p in data_pointer_pairs for a in (p.lo, p.bank_at)]
        + [p.at for p in pointers]
        + [a for h in halves for a in (h.hi, h.lo)],
    )
    _check_unique(
        "data_pointer_halves",
        [a for h in data_pointer_halves for a in (h.hi, h.lo)]
        + [p.at for p in data_pointers]
        + [a for p in data_pointer_pairs for a in (p.lo, p.bank_at)]
        + [p.at for p in pointers]
        + [a for h in halves for a in (h.hi, h.lo)],
    )
    return Hints(
        jump_tables=tables,
        returns=returns,
        entries=entries,
        reject=reject,
        code_pointers=pointers,
        code_tables=code_tables,
        inline_args=inline_args,
        data_banks=data_banks,
        code_pointer_halves=halves,
        data_tables=data_tables,
        record_pointers=record_pointers,
        data_pointers=data_pointers,
        data_pointer_pairs=data_pointer_pairs,
        data_pointer_halves=data_pointer_halves,
        offset_tables=offset_tables,
        pointer_tables=pointer_tables,
        pointer_bytes=pointer_bytes,
        long_data_tables=long_data_tables,
        direct_pages=direct_pages,
        index_registers=index_registers,
        indexed_bases=indexed_bases,
        not_routines=not_routines,
        ram_code=ram_code,
        plp_flags=plp_flags,
        ram_jumps=ram_jumps,
        flags=flags,
        stale_calls=stale_calls,
        unused_code=unused_code,
        cx4_programs=cx4_programs,
        sound=sound,
        object_tables=object_tables,
    )


SITE_FIELDS = {
    "jump_tables": ("at",),
    "entries": ("addr",),
    "unused_code": ("addr",),
    "code_pointers": ("at",),
    "code_tables": ("table",),
    "data_tables": ("table",),
    "long_data_tables": ("table",),
    "record_pointers": ("start",),
    "code_pointer_halves": ("hi", "lo"),
    "data_pointers": ("at",),
    "data_pointer_pairs": ("lo", "bank_at"),
    "data_pointer_halves": ("hi", "lo"),
    "pointer_bytes": ("hi", "lo"),
    "direct_pages": ("at",),
    "object_tables": ("table",),
    "indexed_bases": ("at",),
    "ram_code": ("source",),
    "cx4_programs": ("at",),
}


def _keyed(hints):
    keyed = {}
    for section, site_fields in SITE_FIELDS.items():
        for hint in getattr(hints, section):
            for name in site_fields:
                keyed[(section, canonical(getattr(hint, name)))] = hint
    for section in MAPPING_SECTIONS:
        for addr, value in getattr(hints, section).items():
            keyed[(section, canonical(addr))] = value
    for section in ("reject", "not_routines", "ram_jumps", "stale_calls"):
        for addr in getattr(hints, section):
            keyed[(section, canonical(addr))] = addr
    for i in hints.index_registers:
        keyed[("index_registers", canonical(i.at), i.reg)] = i
    return keyed


def merge_hints(first, second, first_name="hints.yaml", second_name="hints_generated.yaml"):
    clash = sorted(set(_keyed(first)) & set(_keyed(second)))
    if clash:
        section, addr = clash[0][:2]
        if len(clash[0]) > 2:
            raise ValueError(f"{section} {fmt_addr(addr)} {clash[0][2]} is in both {first_name} and {second_name}")
        raise ValueError(f"{section} {fmt_addr(addr)} is in both {first_name} and {second_name}")
    check_offset_overlaps(first.offset_tables + second.offset_tables)
    check_ram_code_overlaps(first.ram_code + second.ram_code)
    merged = {}
    for f in fields(Hints):
        if f.name == "logged_pointers":
            continue
        ours, theirs = getattr(first, f.name), getattr(second, f.name)
        merged[f.name] = {**ours, **theirs} if isinstance(ours, dict) else ours + theirs
    return Hints(**merged)


def load_project_hints(root):
    main = load_hints(os.path.join(root, "config", "hints.yaml"))
    generated = os.path.join(root, "config", "hints_generated.yaml")
    hints = merge_hints(main, load_hints(generated)) if os.path.exists(generated) else main
    logged = os.path.join(root, "config", "logged_pointers.txt")
    if os.path.exists(logged):
        hints.logged_pointers = load_pointers(logged)
    structs = load_project_structs(root)
    check_direct_page_structs(hints, structs)
    check_index_register_structs(hints, structs)
    return hints
