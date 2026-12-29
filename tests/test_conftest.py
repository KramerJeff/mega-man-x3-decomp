import os
from types import SimpleNamespace

import pytest

from tests import conftest


def _config(basetemp=None, workerinput=None):
    config = SimpleNamespace(option=SimpleNamespace(basetemp=basetemp))
    if workerinput is not None:
        config.workerinput = workerinput
    return config


def _item(*names):
    item = SimpleNamespace(fixturenames=list(names), markers=[])
    item.add_marker = item.markers.append
    return item


def test_shared_dir_is_none_outside_an_xdist_worker(tmp_path):
    assert conftest.shared_dir(_config(str(tmp_path / "popen-gw0"))) is None


def test_shared_dir_sits_beside_the_worker_basetemp_and_names_the_run(tmp_path):
    config = _config(str(tmp_path / "popen-gw3"), {"testrunuid": "abc"})
    assert conftest.shared_dir(config) == os.path.join(str(tmp_path), "mmx3_shared_abc")


def test_only_the_first_caller_builds_a_shared_value(tmp_path):
    calls = []

    def build():
        calls.append(1)
        return (3, 1)

    assert conftest.shared(str(tmp_path), "answer", build) == (3, 1)
    assert conftest.shared(str(tmp_path), "answer", build) == (3, 1)
    assert calls == [1]


def test_without_a_shared_dir_the_value_is_built_in_place():
    assert conftest.shared(None, "answer", lambda: 5) == 5


def test_a_failed_build_is_raised_with_its_traceback_for_every_caller(tmp_path):
    for _ in range(2):
        with pytest.raises(RuntimeError, match="ZeroDivisionError"):
            conftest.shared(str(tmp_path), "broken", lambda: 1 // 0)


def test_wait_gives_up_after_the_timeout(tmp_path):
    with pytest.raises(TimeoutError, match="missing"):
        conftest.wait_for(str(tmp_path / "missing"), timeout=0.1)


def test_real_rom_marker_follows_the_fixtures():
    items = [_item("rom"), _item("real_check"), _item("tmp_path")]
    conftest.pytest_collection_modifyitems(_config(), items)
    assert [[m.name for m in i.markers] for i in items] == [["real_rom"], ["real_rom"], []]
