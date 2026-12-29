import pytest

from tests.test_console import console as console
from tests.test_facts import logged
from tools.facts import Facts, Pointer

STOP = "80FE"
TABLE = (0x1000, b"\x00\xA0\x80")


def uses(console, tmp_path, code, more=(TABLE,)):
    return logged(console, tmp_path, code + STOP, more).pointers


def test_pointer_word_loaded_from_a_table(console, tmp_path):
    found = uses(console, tmp_path, "18FBC220AD00908510B210")
    assert found == {Pointer("data", (0x9000,), (0x9001,), (), 0x8009, 0xA000)}


def test_immediate_pointer_loaded_a_byte_at_a_time(console, tmp_path):
    found = uses(console, tmp_path, "A9108510A9A08511A000B110")
    assert found == {Pointer("data", (0x8001,), (0x8005,), (), 0x800A, 0xA010)}


def test_long_pointer_has_a_bank(console, tmp_path):
    found = uses(console, tmp_path, "AD00908510AD01908511AD02908512A710")
    assert found == {Pointer("data", (0x9000,), (0x9001,), (0x9002,), 0x800F, 0x80A000)}


def test_pointer_in_an_index_register(console, tmp_path):
    found = uses(console, tmp_path, "18FBC230AC0090B90000")
    assert found == {Pointer("data", (0x9000,), (0x9001,), (), 0x8007, 0xA000)}


def test_index_of_a_table_is_not_a_pointer(console, tmp_path):
    assert uses(console, tmp_path, "AE0090BD00A0") == set()


def test_data_bank_from_the_stack(console, tmp_path):
    found = uses(console, tmp_path, "18FBC230F40505ABABA20090BD0000")
    assert found == {Pointer("data", (0x800A,), (0x800B,), (0x8006,), 0x800C, 0x059000)}


def test_sum_keeps_both_parts(console, tmp_path):
    found = uses(console, tmp_path, "18FBC23018AD0090690400AAB500BD0000")
    assert found == {Pointer("data", (0x8009, 0x9000), (0x800A, 0x9001), (), 0x800E, 0xA004)}


def test_masked_and_shifted_values_are_not_pointers(console, tmp_path):
    more = [(0x1000, b"\x00\x51")]
    assert uses(console, tmp_path, "18FBC230AD00900AAABD0000", more) == set()
    masked = uses(console, tmp_path, "18FBC230AD009029FF00090090AABD0000", more)
    assert masked == {Pointer("data", (0x800B, 0x9000), (0x800C,), (), 0x800E, 0x9000)}


def test_block_move_copies_pointers_and_uses_one(console, tmp_path):
    copy = "18FBC230A20090A00002A901005400004B"
    found = uses(console, tmp_path, copy + "ABAC0002B90000")
    assert Pointer("data", (0x8005,), (0x8006,), (0x800F,), 0x800D, 0x9000) in found
    assert Pointer("data", (0x9000,), (0x9001,), (), 0x8015, 0xA000) in found


def test_exchange_of_a_halves(console, tmp_path):
    found = uses(console, tmp_path, "18FBA9A0EBA910C230AABD0000")
    assert found == {Pointer("data", (0x8006,), (0x8003,), (), 0x800A, 0xA010)}


def test_jump_through_ram(console, tmp_path):
    found = uses(console, tmp_path, "18FBC220A900A08D00026C0002", [(0x2000, b"\x80\xFE")])
    assert found == {Pointer("jump", (0x8005,), (0x8006,), (), 0x800A, 0xA000)}


def test_return_to_a_pushed_address(console, tmp_path):
    found = uses(console, tmp_path, "18FBC220A9FF9F4860", [(0x2000, b"\x80\xFE")])
    assert found == {Pointer("return", (0x8005,), (0x8006,), (), 0x8008, 0xA000)}


def test_plain_return_has_no_origin(console, tmp_path):
    assert uses(console, tmp_path, "200681" + STOP, [(0x106, b"\x60")]) == set()


def test_dma_source(console, tmp_path):
    code = "9C0043A9188D0143A9108D0243A9908D0343A9008D0443A9108D05439C0643A9018D0B42"
    found = uses(console, tmp_path, code)
    assert found == {Pointer("dma", (0x8009,), (0x800E,), (0x8013,), 0x8021, 0x9010)}


def test_bytes_sent_to_ram_by_dma_keep_their_origin(console, tmp_path):
    port = "9C8121A9028D82219C8321"
    code = "9C0043A9808D01439C0243A9908D0343A9008D0443A9028D05439C0643A9018D0B42EAEA"
    found = uses(console, tmp_path, port + code + "18FBC230AC0002B90000")
    assert Pointer("data", (0x9000,), (0x9001,), (), 0x8036, 0xA000) in found


def test_hdma_table(console, tmp_path):
    code = "9C0043A9188D0143A9108D0243A9908D0343A9008D0443A9018D0C42"
    found = uses(console, tmp_path, code)
    assert found == {Pointer("hdma", (0x8009,), (0x800E,), (0x8013,), 0x8019, 0x9010)}


def test_cx4_dma_source(console, tmp_path):
    code = "A9108D407FA9908D417FA9008D427FA9018D437F9C447F9C457FA9608D477F"
    found = uses(console, tmp_path, code)
    assert found == {Pointer("cx4", (0x8001,), (0x8006,), (0x800B,), 0x801C, 0x9010)}


def test_cx4_sprite_list(console, tmp_path):
    code = "A9018D2066A9108D2762A9908D2862A9008D29629C4D7F9C4F7F"
    found = uses(console, tmp_path, code)
    assert found == {Pointer("cx4", (0x8006,), (0x800B,), (0x8010,), 0x8017, 0x9010)}


def test_merge():
    first, second = Facts(), Facts()
    second.pointers.add(Pointer("data", (1,), (2,), (), 3, 4))
    first.add(second)
    assert first.pointers == second.pointers


def test_pointer_in_y_with_an_empty_base(console, tmp_path):
    found = uses(console, tmp_path, "18FBC230AC0090641064118D0002E220A9058512B710", [(0x1000, b"\x00\xA0")])
    assert found == {Pointer("data", (0x9000,), (0x9001,), (0x8011,), 0x8014, 0x05A000)}
