import pytest

from tools.host import compile_command, needs_build, sources


def test_newer_source_needs_a_build(tmp_path):
    source, out = tmp_path / "a.c", tmp_path / "a.dll"
    source.write_text("")
    assert needs_build(out, [source])
    out.write_text("")
    import os

    os.utime(out, (2_000_000_000, 2_000_000_000))
    assert not needs_build(out, [source])
    os.utime(source, (2_000_000_100, 2_000_000_100))
    assert needs_build(out, [source])


def test_command_has_every_source(tmp_path):
    command = compile_command("clang", tmp_path / "x.dll", [tmp_path / "a.c", tmp_path / "b.c"], [tmp_path / "inc"])
    assert command[0] == "clang"
    assert "-shared" in command
    assert str(tmp_path / "a.c") in command and str(tmp_path / "b.c") in command
    assert f"-I{tmp_path / 'inc'}" in command


def test_sources_include_our_chip():
    assert "cx4.c" in [path.name for path in sources()]
