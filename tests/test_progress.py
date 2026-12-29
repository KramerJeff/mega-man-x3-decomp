from tools.progress import ported, progress, table
from tools.symbols import Symbols
from tools.trace import CodeMap
from types import SimpleNamespace


def make_cm():
    cm = CodeMap()
    cm.instrs = {a: SimpleNamespace(addr=a, size=n, mnemonic="NOP", mode="implied", operand=None) for a, n in ((0x8000, 3), (0x8003, 1), (0x8004, 2))}
    cm.labels = {0x8000, 0x8004, 0x9000}
    return cm


def test_progress_counts(tmp_path):
    docs = tmp_path / "docs" / "systems"
    docs.mkdir(parents=True)
    (docs / "a.md").write_text("The boot_entry routine. Not boot_entry_two.\n")
    sym = Symbols(rom={0x8000: "boot_entry", 0x8004: "boot_two"}, ram={0x7E0010: "wram_a", 0x7E0020: "wram_b"})
    result = progress(bytearray(1000), make_cm(), sym, str(tmp_path / "docs"))
    assert result == {
        "rom_bytes": 1000,
        "code_bytes": 6,
        "labels": 3,
        "ram_names": 2,
        "routines": 0,
        "named_routines": 0,
        "documented_routines": 0,
    }


def test_table_labels_code_share_and_has_no_label_percentages():
    result = dict.fromkeys(("rom_bytes", "code_bytes", "labels", "ram_names", "routines", "named_routines", "documented_routines", "port_routines", "routines_in_c"), 100)
    text = table(result)
    assert "| Share of ROM that is code (bytes) | 100 | 100.0% |" in text
    assert "Named labels" not in text
    assert "Documented labels" not in text


def test_progress_counts_routines(tmp_path):
    docs = tmp_path / "docs" / "systems"
    docs.mkdir(parents=True)
    (docs / "a.md").write_text("The routine_a does things.\n")
    cm = CodeMap()
    cm.instrs = {a: SimpleNamespace(addr=a, size=1, mnemonic="RTS", mode="implied", operand=None) for a in (0x8000, 0x8001, 0x8002)}
    cm.labels = {0x8000, 0x8001, 0x8002}
    cm.seeds = {0x8000, 0x8001, 0x8002}
    sym = Symbols(rom={0x8000: "routine_a"})
    result = progress(bytearray(10), cm, sym, str(tmp_path / "docs"))
    assert (result["routines"], result["named_routines"], result["documented_routines"]) == (3, 1, 1)


def test_ported_counts_routines_that_have_c(tmp_path):
    (tmp_path / "game.c").write_text("ROUTINE(first) { (void)g; }\nROUTINE(stranger) { (void)g; }\n")
    routines = [SimpleNamespace(name="first"), SimpleNamespace(name="second")]
    assert ported(routines, [tmp_path / "game.c"]) == {"port_routines": 2, "routines_in_c": 1}


def test_table_shows_the_share_in_c():
    result = dict.fromkeys(("rom_bytes", "code_bytes", "labels", "ram_names", "routines", "named_routines", "documented_routines", "port_routines"), 4)
    assert "| Entry points in C | 3 | 75.0% |" in table({**result, "routines_in_c": 3})
