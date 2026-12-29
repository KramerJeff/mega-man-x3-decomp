import pytest

from tools.opcodes import MODES, OPCODES


def test_every_opcode_has_entry():
    assert len(OPCODES) == 256
    for mnemonic, mode in OPCODES:
        assert mnemonic == mnemonic.upper()
        assert mode in MODES


@pytest.mark.parametrize("opcode,entry", [
    (0x00, ("BRK", "immediate8")),
    (0x22, ("JSL", "long")),
    (0x54, ("MVN", "block_move")),
    (0x7C, ("JMP", "absolute_x_indirect")),
    (0x89, ("BIT", "immediate_m")),
    (0xA2, ("LDX", "immediate_x")),
    (0xB7, ("LDA", "direct_indirect_long_y")),
    (0xFC, ("JSR", "absolute_x_indirect")),
])
def test_known_opcodes(opcode, entry):
    assert OPCODES[opcode] == entry
