# Data formats

Addresses are for the USA ROM. "Pointer" is 2 bytes in the bank named, "long" is 3 bytes. Each format is a `pointer_tables` form in `tools/pointer_tables.py`, so its pointers are labels in `asm/`.

## Stage layouts, screens and blocks

`$00:BD0C` builds a stage from its number `$1FAE`. Each table has 37 longs, 3 bytes apart.

| Front | Back | Holds |
| --- | --- | --- |
| `$06:89B3` | `$06:8BDE` | layout |
| `$06:8A22` | `$06:8C4D` | screens: 8 x 8 words, each the number of a 32 x 32 pixel block |
| `$06:8A91` | `$06:8CBC` | 32 x 32 blocks: 4 words, each the number of a 16 x 16 block |
| `$06:8B00` | `$06:8D2B` | 16 x 16 blocks. The two tables are the same |
| `$06:8B6F` | | one collision byte per 16 x 16 block |

- Entries 0 to 13 have their own data.
- Entries 14, 15 and 16 have their own front layout, screens and 32 x 32 blocks, and share the rest with entries 2, 3 and 11.
- Entries 17 to 36 are copies of entry 1.
- `$00:BE98` picks the entry. Stage 2 uses entry 14 when bit 6 of `$1FC0` is set, stage 3 uses entry 15 when bit 6 of `$1FBE` is set, and stage 14 always uses entry 16. Any other stage uses its own number.

A layout starts with its width, height and number of screens. Runs follow until `$FF`: a count, then a screen number. With bit 7 of the count clear, the number goes up by one for each cell. With it set, the number repeats. `tools/unpack.py` reads both layouts of entries 0 to 16, and each fills its rectangle exactly.

In RAM the front layout is at `$7E:E800` and the back at `$7E:EC00`, 32 cells per row. The front screens become 16 x 16 block numbers from `$7E:2800`, `$200` bytes per screen.

## Packed graphics

The list at `$06:F732` has 221 entries of 5 bytes: a long and the unpacked size. Entries 218 to 220 repeat 215 to 217, so there are 218 streams. They sit end to end from `$1A:8000` to `$2B:846F`. The task in `$00:B711` unpacks to bank `$7F`.

A flag byte covers the next 8 items, high bit first.

- 0: one plain byte.
- 1: two bytes, `lllllldd dddddddd`. Copy `l` bytes from `d` bytes back in the output.

Seventeen streams run from the end of one bank into the start of the next. All 221 entries unpack to their exact size.

Each stream is a file, `assets/packed_graphics_NNN.bin`, named after its first entry. A crossing stream is two files, `_a` and `_b`. The list is `config/assets.yaml`, written by `python -m tools.unpack`.

## Tile loads and tile sets

- Tile loads, `$06:97AD`, read by `$00:873B`: a pointer per load. Records are a size, a VRAM word address and a long. An odd size ends the list.
- Stage tiles, `$06:A085`: offsets from the table by stage, then by part of the stage (`$1F19`). Records are 9 bytes: a size, a VRAM word address, a long and a word. A size of 0 ends the list. An offset of `$FFFF` means no list.
- Tile sets, bank `$05`: an object holds the base in its `$31`. The base is a list of offsets from itself. Records are the size divided by 16, a long and a VRAM word address, whose bit 15 marks the last record. An offset may point back before the base. An offset of 0 means none.

## Palettes

Colours are in bank `$0C`. X2 keeps them in bank `$05`.

- `$06:8180`, read by `$01:805B`: a pointer per list. Records are a colour count, a pointer to colours and the first colour to set. A count of 0 ends the list.
- `$06:A172`: offsets from the table by stage, then by part of the stage (`$1F1A`). Records are a pointer to 16 colours and the first colour to set. `$FFFF` ends the list.
- `$05:8000`: palette scripts. The first colour and the count, then frames of a delay and a pointer. A delay of 0 is followed by a signed offset to loop to.

## Text

`$06:8D9A`, read by `$00:8691`: a pointer per text. A text is a list of lines: length, attribute, VRAM word address, then one byte per letter. A length of 0 ends the text. Calling with bit 7 set clears the text instead.

## Sprites and animation

- `$0D:8000`: a long per sprite set, chosen by the object's `$16`. Each set is a list of longs, one per metasprite, in banks `$0D` to `$12`.
- `$3F:8000`, read by `$04:B967`: a long per animation set, also chosen by `$16`. Each set is a list of offsets from itself to scripts of 3-byte frames.
- Hitboxes are in bank `$06`. An object holds the pointer in its `$20`.

## Wireframes

`$08:E000`: a pointer and a line count for each of 11 models. A line is 5 bytes: two vertex addresses with the high byte first, and a colour. The Cx4 reads them.

## Sound streams

`$09:8000`: 3-byte distances from the start of bank `$09`, with 32 KB per bank. Streams run across banks `$09` to `$0C`.

## Moving the data

`python -m tools.play_shifted` adds a byte to every bank it can, assembles, and replays every movie. A TAS must be named with `--movies`, and takes about half an hour.

`config/shift_points.txt` holds the special cases, one per line: a bank, the label the byte goes in front of (`-` for the start), and optionally the last bank of a chain.

- A chain is for data that runs on from bank to bank. The last byte of each bank moves to the start of the next one. Sound is one chain, `$09` to `$0C`. Packed graphics are another, `$1A` to `$2B`; it ends in the 23 KB of filler after the last stream.
- Bank `$2C` cannot move. It holds plain tiles up to its last byte, and a copy to VRAM cannot cross banks.
- A TAS is played step by step, and the emulator looks for the scheduler at fixed places. For a TAS, bank `$00` moves only from `$00:81A3` on.

A moved game takes a few cycles more or less, so now and then a frame shows one frame early or late. A frame that equals one of the original's frames at most 2 away counts as late, not wrong. So does any difference that is gone within 2 frames. The tool prints how many there were.

Pointers written as plain numbers hide in four places: a load, an `ADC` that adds a table base to an index, a `CMP` with a pointer (`$01:BECD`), and the `LDX` before an `MVN`. Every 16-bit number from `$8000` up was checked by hand for Phase 5. What is left is RAM, speeds and limits.

`config/logged_pointers.txt` holds the pointers seen in play. The emulator remembers which ROM byte each register and RAM byte came from, and logs it when the value is used as an address.

## A bug in the original

`$01:974E`, one state of the object at `$01:96EA`, is written for a 16-bit accumulator but runs with an 8-bit one: the `REP #$20` is missing. The chip reads `EOR #$FFFF` / `INC A` as `EOR #$FF` / `SBC $1A851A,X`, an address inside packed graphics. No movie reaches this state.
