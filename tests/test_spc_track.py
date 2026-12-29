import pytest

from tools.spc_track import walk_tracks


def test_walk_follows_a_loop_address_and_stops_at_the_end_byte():
    data = b"\x04\x20\x30\x0E\x02\x10\x02\x17"
    sizes, refs = walk_tracks(data, 0x1000, [0x1000])
    assert sizes == {0x1000: 2, 0x1002: 1, 0x1003: 4, 0x1007: 1}
    assert refs == {0x1005: 0x1002}


def test_walk_follows_a_jump_and_leaves_the_byte_after_it():
    data = b"\x30\x16\x10\x05\x17\x31\x17"
    sizes, refs = walk_tracks(data, 0x1000, [0x1000])
    assert sizes == {0x1000: 1, 0x1001: 3, 0x1005: 1, 0x1006: 1}
    assert refs == {0x1002: 0x1005}


@pytest.mark.parametrize("data,starts,why", [
    (b"\x30\x31", [0x1000], "runs past"),
    (b"\x16\x20\x00", [0x1000], "outside"),
    (b"\x04\x17\x17", [0x1000, 0x1001], "middle"),
])
def test_walk_refuses_a_track_that_does_not_fit(data, starts, why):
    with pytest.raises(ValueError, match=why):
        walk_tracks(data, 0x1000, starts)
