import os
import pickle
import time
import traceback
from types import SimpleNamespace

import pytest

from tools.host import LIBRARY, build, inputs, needs_build

SHARED_TIMEOUT = 900


def shared_dir(config):
    workerinput = getattr(config, "workerinput", None)
    basetemp = config.option.basetemp
    if workerinput is None or not basetemp:
        return None
    parent = os.path.dirname(os.path.abspath(str(basetemp)))
    return os.path.join(parent, f"mmx3_shared_{workerinput['testrunuid']}")


def _claim(path):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    try:
        os.close(os.open(path + ".claim", os.O_CREAT | os.O_EXCL | os.O_WRONLY))
    except FileExistsError:
        return False
    return True


def _publish(path, func):
    try:
        data = pickle.dumps(("ok", func()), protocol=pickle.HIGHEST_PROTOCOL)
    except BaseException:
        data = pickle.dumps(("error", traceback.format_exc()))
    with open(path + ".tmp", "wb") as f:
        f.write(data)
    os.replace(path + ".tmp", path)


def wait_for(path, timeout=SHARED_TIMEOUT):
    deadline = time.monotonic() + timeout
    while not os.path.exists(path):
        if time.monotonic() > deadline:
            raise TimeoutError(f"{path} never appeared")
        time.sleep(0.05)


def shared(directory, name, func):
    if directory is None:
        return func()
    path = os.path.join(directory, name)
    if _claim(path):
        _publish(path, func)
    wait_for(path)
    with open(path, "rb") as f:
        status, value = pickle.load(f)
    if status != "ok":
        raise RuntimeError(f"{name} failed in the worker that built it:\n{value}")
    return value


@pytest.fixture(scope="session")
def rom():
    from tools.rom import load_rom, rom_path

    path = rom_path()
    if not os.path.exists(path):
        pytest.skip("ROM not found")
    return load_rom(path)


@pytest.fixture(scope="session")
def real_check(rom, request):
    from tools.check_build import build
    from tools.hints import load_project_hints
    from tools.rom import ROOT
    from tools.symbols import load_symbols

    result = shared(shared_dir(request.config), "real_check", build)
    return SimpleNamespace(
        rom=rom,
        build=result,
        codemap=result.codemap,
        emitted=result.emitted,
        hints=load_project_hints(ROOT),
        symbols=load_symbols(os.path.join(ROOT, "symbols")),
    )


def pytest_collection_modifyitems(config, items):
    for item in items:
        if {"rom", "real_check"} & set(item.fixturenames):
            item.add_marker(pytest.mark.real_rom)


def pytest_configure(config):
    if not hasattr(config, "workerinput") and needs_build(LIBRARY, inputs()):
        build()
