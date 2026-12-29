import pytest

from tests.helpers import make_rom
from tools.check_build import build, check, compare


def test_compare_match():
    assert compare(b"abc", b"abc") is None


def test_compare_diff_reports_first_and_count():
    original = bytearray(0x10000)
    built = bytearray(original)
    built[0x10] = 1
    built[0x8005] = 1
    assert compare(bytes(built), bytes(original)) == "DIFF first=$00:8010 count=2"


def test_compare_size_mismatch():
    assert compare(b"abcd", b"abc") == "DIFF size built=4 original=3"


ROM = make_rom({0x8000: b"\xEA\x60", 0xFFFC: b"\x00\x80", 0x018010: bytes(range(1, 17))})


@pytest.fixture
def project(tmp_path, monkeypatch):
    monkeypatch.setattr("tools.rom.verify_rom", lambda data: None)
    (tmp_path / "config").mkdir()
    (tmp_path / "symbols").mkdir()
    (tmp_path / "config" / "hints.yaml").write_text("{}\n")
    return tmp_path


def test_build_refuses_another_rom(tmp_path):
    from tools.rom import RomMismatch

    with pytest.raises(RomMismatch):
        build(rom=ROM, root=str(tmp_path))


def test_build_extracts_missing_assets(project):
    (project / "config" / "assets.yaml").write_text('- {name: blob, start: "$01:8010", length: 16, kind: data}\n')
    assert build(rom=ROM, root=str(project)).message is None
    assert (project / "assets" / "blob.bin").read_bytes() == bytes(range(1, 17))
    assert 'incbin "../assets/blob.bin"' in (project / "asm" / "bank_01.asm").read_text()


def test_no_emit_reassembles_existing_asm(project):
    assert build(rom=ROM, root=str(project)).message is None
    again = build(no_emit=True, rom=ROM, root=str(project))
    assert again.message is None and again.emitted is None


def test_edited_asm_is_a_diff(project, capsys):
    build(rom=ROM, root=str(project))
    path = project / "asm" / "bank_00.asm"
    path.write_text(path.read_text().replace("nop", "clc", 1))
    result = build(no_emit=True, rom=ROM, root=str(project))
    assert check(result=result) == 1
    assert capsys.readouterr().out == "DIFF first=$00:8000 count=1\n"


def test_build_splits_files_by_the_layout_config(project):
    (project / "symbols" / "rom.txt").write_text("reset = $00:8000\nreset_end = $00:8001\n")
    (project / "config" / "layout.yaml").write_text("files:\n  - {path: boot/reset.asm, start: reset, end: reset_end}\n")
    assert build(rom=ROM, root=str(project)).message is None
    assert (project / "asm" / "boot" / "reset.asm").read_text() == "reset:\nnop\n"
    assert 'incsrc "boot/reset.asm"' in (project / "asm" / "bank_00.asm").read_text()


def test_a_bad_hint_fails_the_check(project, capsys):
    (project / "config" / "hints.yaml").write_text('data_banks:\n  "$00:9000": "$80"\n')
    result = build(rom=ROM, root=str(project))
    assert result.message is None
    assert check(result=result) == 1
    out = capsys.readouterr().out
    assert "at_not_traced $00:9000" in out
    assert "MATCH" not in out


def test_an_unused_hint_fails_the_check(project, capsys):
    (project / "config" / "hints.yaml").write_text('returns:\n  "$00:9000": [true, true]\n')
    assert check(result=build(rom=ROM, root=str(project))) == 1
    out = capsys.readouterr().out
    assert "unused hint: returns $00:9000" in out
    assert "MATCH" not in out


def test_real_rom_matches(real_check, capsys):
    assert check(result=real_check.build) == 0
    out = capsys.readouterr().out
    assert out.endswith("MATCH b226f7ec59283b05c1e276e2f433893f45027cac\n")
    for name in ("raw data refs", "raw indirect", "raw jumps", "raw table words", "stops", "conflicts", "tables skipped"):
        assert f"\n{name}: " in "\n" + out
