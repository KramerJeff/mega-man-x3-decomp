import os
import subprocess

from tools.rom import ROOT


def run_asar(main_asm, out, fix_checksum=False):
    asar = os.path.join(ROOT, "tools", "bin", "asar.exe")
    result = subprocess.run(
        [asar, f"--fix-checksum={'on' if fix_checksum else 'off'}", str(main_asm), str(out)],
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        raise RuntimeError(f"asar failed:\n{result.stdout}\n{result.stderr}")
