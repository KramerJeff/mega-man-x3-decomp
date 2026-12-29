import ctypes
import os
import shutil
import subprocess
import tempfile
from functools import lru_cache
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
HOST_DIR = ROOT / "host"
LIBRARY = ROOT / "build" / "host" / "mmx3.dll"
LAKESNES = ROOT / "build" / "lakesnes_src" / "snes"
LAKESNES_FILES = ("apu", "cpu", "dma", "dsp", "input", "ppu", "snes_other", "spc", "statehandler")
CLANG = Path(r"C:\Program Files\LLVM\bin\clang.exe")


def sources():
    return sorted(HOST_DIR.glob("*.c"))


def inputs():
    return [*HOST_DIR.glob("*.[ch]"), HOST_DIR / "mmx3.def"]


def needs_build(out, files):
    return not out.is_file() or any(path.stat().st_mtime > out.stat().st_mtime for path in files)


def compile_library(clang, folder):
    if not LAKESNES.is_dir():
        raise RuntimeError(f"LakeSnes not found at {LAKESNES}; see README.md")
    objects = []
    for name in LAKESNES_FILES:
        out = folder / f"{name}.o"
        run([clang, "-std=c11", "-O2", "-w", "-c", "-o", str(out), str(LAKESNES / f"{name}.c")])
        objects.append(out)
    return objects


def run(command):
    result = subprocess.run(command, capture_output=True, text=True)
    if result.returncode != 0 or result.stderr.strip():
        raise RuntimeError(result.stdout + result.stderr)


def find_clang():
    found = shutil.which("clang") or (str(CLANG) if CLANG.is_file() else None)
    if not found:
        raise RuntimeError(f"clang not found on PATH or at {CLANG}")
    return found


def compile_command(clang, out, files, include_dirs, exports=None, system_dirs=()):
    command = [clang, "-std=c11", "-O2", "-Wall", "-Wextra", "-D_CRT_SECURE_NO_WARNINGS", "-shared", "-o", str(out)]
    command += [f"-I{path}" for path in include_dirs]
    for path in system_dirs:
        command += ["-isystem", str(path)]
    command += [str(path) for path in files]
    return command + ([f"-Wl,/DEF:{exports}", "-Wl,/NOIMPLIB"] if exports else [])


def build(out=LIBRARY):
    out.parent.mkdir(parents=True, exist_ok=True)
    clang = find_clang()
    with tempfile.TemporaryDirectory(dir=out.parent) as folder:
        made = Path(folder) / out.name
        files = [*sources(), *compile_library(clang, Path(folder))]
        run(compile_command(clang, made, files, [HOST_DIR], HOST_DIR / "mmx3.def", [LAKESNES]))
        os.replace(made, out)
    return out


@lru_cache(maxsize=1)
def load_host():
    lib = ctypes.CDLL(str(build() if needs_build(LIBRARY, inputs()) else LIBRARY))
    lib.cx4_new.restype = ctypes.c_void_p
    lib.cx4_new.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.cx4_free.argtypes = [ctypes.c_void_p]
    lib.cx4_read.restype = ctypes.c_uint8
    lib.cx4_read.argtypes = [ctypes.c_void_p, ctypes.c_uint16]
    lib.cx4_write.argtypes = [ctypes.c_void_p, ctypes.c_uint16, ctypes.c_uint8]
    lib.cx4_run.argtypes = [ctypes.c_void_p, ctypes.c_uint32]
    lib.console_new.restype = ctypes.c_void_p
    lib.console_new.argtypes = [ctypes.c_char_p, ctypes.c_uint32]
    lib.console_free.argtypes = [ctypes.c_void_p]
    lib.console_frame.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_bool]
    for name in ("console_ram", "console_vram", "console_cgram", "console_oam"):
        getattr(lib, name).restype = ctypes.c_void_p
        getattr(lib, name).argtypes = [ctypes.c_void_p]
    lib.console_picture.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    lib.console_save.restype = ctypes.c_uint32
    lib.console_save.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    lib.console_load.restype = ctypes.c_bool
    lib.console_load.argtypes = [ctypes.c_void_p, ctypes.c_char_p, ctypes.c_uint32]
    lib.console_log.restype = ctypes.c_bool
    lib.console_log.argtypes = [ctypes.c_void_p]
    lib.console_write_facts.restype = ctypes.c_bool
    lib.console_write_facts.argtypes = [ctypes.c_void_p, ctypes.c_char_p]
    lib.console_start_steps.restype = ctypes.c_bool
    lib.console_start_steps.argtypes = [ctypes.c_void_p]
    lib.console_step.restype = ctypes.c_bool
    lib.console_step.argtypes = [ctypes.c_void_p, ctypes.c_uint32, ctypes.c_uint32, ctypes.c_uint32]
    lib.console_pc.restype = ctypes.c_uint32
    lib.console_pc.argtypes = [ctypes.c_void_p]
    return lib
