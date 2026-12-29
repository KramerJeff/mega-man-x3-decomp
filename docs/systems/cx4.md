# The Cx4 program

The Cx4 is a maths chip in the cartridge. Its program is in the ROM at `$02:8000`: 15 pages of 256 words, `$1E00` bytes. The unused end of each page is `$FF`.

It is X2's program with two bytes changed. X2's note `docs/systems/cx4.md` describes every routine, and all of it holds here. This note covers what is different in X3.

## The two changed bytes

`$02:9076` and `$02:9588` hold `$08`; X2 has `$28`. Both are the bank of the wireframe points: X3 keeps its models in bank `$08`. The play logs show the chip reading points there, up to `$08:FB41`.

## How it becomes source

`tools/cx4_trace.py` follows the program from the entries in `cx4_programs` in `config/hints.yaml`. `tools/emit_cx4.py` writes one macro per instruction. All 3,051 instructions are source, and every byte of chip code in the play logs is one of them.

The program address is a label in both places that write it: boot at `$00:80E2`, and the register list at `$06:A666`.

## How the game starts a job

A table of seven jumps at `$00:D770` is copied to `$7E:26A0` (X2: `$7E:2680`). `A` is the page, `X` the cache, `Y` the word.

| Jump | Loads the page | Starts it | Interrupts off |
| --- | --- | --- | --- |
| `$7E:26A0` | yes | yes | yes |
| `$7E:26A3` | no | yes | yes |
| `$7E:26A6` | yes | no | yes |
| `$7E:26A9` | starts a DMA instead | | yes |
| `$7E:26AC` | no | word `A` of the page set before | yes |
| `$7E:26AF` | yes | no | no |
| `$7E:26B2` | no | yes | no |

## Who uses it

| Site | Routine | Seen running |
| --- | --- | --- |
| `$03:8DEC` | `cx4_build_sprites`, every frame | yes |
| `$03:8494` | `cx4_rotate_scale_sprite` | yes |
| `$03:8315`, `$03:834B` | `cx4_distance`, `cx4_set_length` | yes |
| `$01:E73A`, `$05:8D69`, `$08:D688` | `cx4_light_beam` | yes |
| `$04:DADB` | `cx4_clear_and_draw_wireframe`, then `cx4_draw_wireframe` for each further model | yes |
| `$07:80DF` | `cx4_rotate_points` | yes |
| `$05:FA08`, `$05:FA38` | self-tests at power-on | yes |
| `$03:8E32` | `cx4_draw_surface`, when `$1F6C` is set | no |
| `$03:8EA9` | page 0, word 0, after a DMA from `$06:FD00` | no |
| `$05:F9C8`, `$05:FB20`, `$05:FB8E` | the longer self-test | no |

The wireframe list is at `$1E28`, 8 bytes per model, and its size is at `$1F69`. The model table is at `$08:E000`.

No traced code starts `cx4_scale_tiles`, `cx4_rotate_sprite`, `cx4_scale_sprite`, `cx4_rotate_point`, `cx4_divide`, `cx4_polar`, `cx4_polar_fine`, `cx4_angle`, `cx4_multiply`, or the square root, sine and cosine entries. They are left over from X2.
