import pytest

from tools.asar import run_asar


def test_run_asar_builds_a_rom(tmp_path):
    source = tmp_path / "main.asm"
    source.write_text("lorom\norg $008000\nnop\nrts\n")
    out = tmp_path / "out.sfc"
    run_asar(source, out)
    assert out.read_bytes()[:2] == b"\xEA\x60"


def test_run_asar_reports_the_assembler_message(tmp_path):
    source = tmp_path / "main.asm"
    source.write_text("lorom\norg $008000\nnot_an_opcode\n")
    with pytest.raises(RuntimeError, match="not_an_opcode"):
        run_asar(source, tmp_path / "out.sfc")


def test_checksum_is_left_alone_unless_asked(tmp_path):
    source = tmp_path / "main.asm"
    source.write_text("lorom\norg $008000\nnop\norg $00FFFF\ndb $00\n")
    run_asar(source, tmp_path / "plain.sfc")
    run_asar(source, tmp_path / "fixed.sfc", fix_checksum=True)
    assert (tmp_path / "plain.sfc").read_bytes()[0x7FDC:0x7FE0] == bytes(4)
    assert (tmp_path / "fixed.sfc").read_bytes()[0x7FDC:0x7FE0] != bytes(4)
