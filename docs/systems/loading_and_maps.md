# Loading, palettes and map drawing

## Stage start

`load_stage` runs inside the main task and does this in order:

1. Finds the checkpoint record and copies its first four bytes to `wram_section_data`.
2. Loads graphics set `$10`, then the stage's own set from the table at `$06:8943` (or the item map, below).
3. Loads palette set `$30` + stage, then the maps with `load_stage_maps`.
4. `start_camera`, `draw_front_screen`, `draw_back_screen`.
5. In stage 0 loads graphics set 2, and set `$31` at checkpoint 3.
6. Loads the player's palettes and graphics set 0.
7. Loads the section's sprites, tiles and palettes, and waits for the first two.
8. `build_spawn_columns`.

`load_stage_full_health` fills the player's health first. Stage `$0E` uses the palettes of stage `$0B`.

## Checkpoints

`find_checkpoint` returns the offset of a record from `$06:A8E4`. A record is `$20` bytes. Two word tables lead to it: the stage, then `wram_checkpoint`.

| Offset | Meaning | Offset | Meaning |
| --- | --- | --- | --- |
| `$00` | Section numbers: sprites, tiles, palettes, and a fourth | `$12` | Camera right limit |
| `$04` | Player x | `$14` | Camera top limit, used only by `reset_camera_top` |
| `$06` | Player y | `$16` | Camera bottom limit |
| `$08` | Camera x | `$18`, `$1A` | Back layer offset x, y |
| `$0A` | Camera y, and the top limit at the start | `$1C` | Offset into `write_ram_list` |
| `$0C`, `$0E` | Back layer x, y | `$1D`, `$1E` | `PLAYER_TERRAIN_OFF`, `PLAYER_FACING` |
| `$10` | Camera left limit | `$1F` | Back layer state |

The fourth section number is only ever written, never read.

## Graphics

Packed files are numbered. The table at `$06:F732` has five bytes for each: 24-bit address, then the unpacked size. `start_unpack_graphics` starts the unpacker in slot 6 for the file in `$98` and puts it in bank `$7F` at the offset in `$F9`. `$F5` is not 0 while it runs. The unpacker hangs on purpose if it passes `$7F:8000`.

Format: a flag byte covers 8 items, top bit first. A clear bit is one plain byte. A set bit is two bytes: length in the top six bits of the first, distance back in the other ten.

| Routine | Input | What it does |
| --- | --- | --- |
| `load_graphics_set` | Y = set number times 2 | Unpacks each file of the set and queues its parts. It waits, so it must run inside a task |
| `start_load_graphics_set` | `$F2` = set number times 2 | The same as task 1. X2 never used it. X3 uses it in play: the armour pieces, the item map, the ride armour platform and several bosses |
| `start_load_section_sprites` | `wram_section_data+0` | Task 1. Unpacks and uploads the sprites of a section, with their palettes |
| `start_load_section_tiles` | `wram_section_data+1` | Task 2. Uploads background tiles that are not packed, `$400` bytes a frame |
| `load_section_palettes` | `wram_section_data+2` | At once. Copies rows of 16 background colours |
| `start_unpack_fill` | `$98` | A second unpacker: a flag byte and a fill byte cover 8 items; a set bit reads a byte, a clear bit writes the fill byte. Never used |

| Table | Base | Entry |
| --- | --- | --- |
| Graphics sets | `$06:F3C3` | File number, then parts of size and VRAM address. Bit 15 of the address marks the last part. `$FF` ends the set |
| Section sprites | `$08:8623` | 6 bytes: file, VRAM address, palette set times 2, colours to add. `$FF` ends it |
| Section tiles | `$06:A085` | 9 bytes: size, VRAM address, 24-bit source, palette set times 2. Size 0 ends it |
| Section palettes | `$06:A172` | 3 bytes: source in bank `$0C`, first colour. `$FFFF` ends it |

The section tables are looked up by stage, then by section number. All offsets count from the base.

`upload_sprite_tiles` cuts a sprite file into the pieces listed at `$08:D7C9` and waits when too much is queued. It also fills `wram_sprite_set_tile` and the loader fills `wram_sprite_set_attr`; `init_object` reads both to give an object its first tile and palette.

Bit 2 of `wram_scene_vars+10` is set while section tiles load. `$40` and `$50` are not 0 while the two tasks run.

`load_section_palettes_changed` would pick another list, 5 further on, in stages 4 and 6. Nothing calls it, and it tests weapon bytes that mean something else in X3: an X2 leftover.

## Section lines

Small objects `$15` to `$1A`, `$1C` and `$1D` are lines that load a section when the player crosses them (`update_section_line`). The low four bits of `OBJ_PARAM` are the section on the right or lower side, the high four the one on the left or upper side.

| Type | Loads | Compares |
| --- | --- | --- |
| `$15`, `$18` | sprites | x, y |
| `$16`, `$19` | tiles | x, y |
| `$17`, `$1A` | palettes | x, y |
| `$1C`, `$1D` | sets the fourth number, which nothing reads | x, y |

`update_action_line`, small object 4, works the same way but runs a routine by its param, usually to change the back layer's offset. The table at `$06:DFBE` says whether a line compares x or y.

## The item map

New in X3. With the helmet, X looks at a map of the stage's items on arrival.

1. `player_finish_arrival` checks `wram_armour` bit 0 and that bit 1 of `wram_stage_flags` is clear. That bit is set after the map was shown, so a death does not show it again.
2. `load_item_map` takes the stage's graphics set from `$06:8934` (sets `$4D` to `$54` for stages 1 to 8), loads it as task 1, and loads palette set `$AB`. It refuses when the first section number is not 0 or the stage has no map.
3. `player_radar` loads sets `$4C` and `$67`, sends rays out of X's helmet (effect `$10`, params 8 and 7) for 48 frames, darkens the screen and hides the health bar. After 60 frames it adds the rays of param 9 and shows the map on layer 3, brightens the lines, and `radar_spawn_blips` marks the items not yet taken. The colours flicker until the fire button is pressed. Then the lines darken, layer 3 goes off and the screen gets light again.
4. `radar_restore_graphics` puts back the stage's own set from `$06:8943`.

The helmet capsule calls `light_capsule_show_item_map`. It sets bit 4 of `$1F5F`, which skips the check of the section number and stage.

At a stage start under the same conditions `load_stage` loads sets `$4C` and `$67` beforehand, in place of the stage's own set. It tests the table one byte too far on, at `$06:8935`, so stage 8 reads 0 and skips this. It does no harm, because `player_radar` loads both sets anyway.

## Maps

`load_stage_maps` fills both layers. `pick_stage_map` gives the map number, and nine tables of 3-byte pointers give the parts:

| Part | Front | Back |
| --- | --- | --- |
| Layout, packed | `$06:89B3` | `$06:8BDE` |
| Screens: 8 x 8 blocks of 32 pixels | `$06:8A22` | `$06:8C4D` |
| 32 pixel blocks: four 16 pixel blocks | `$06:8A91` | `$06:8CBC` |
| 16 pixel blocks: four tile words | `$06:8B00` | `$06:8D2B` |
| Collision byte of each 16 pixel block | `$06:8B6F` | |

The last two stay in ROM: their addresses go to `wram_blocks_front`, `wram_blocks_back` and `wram_collision_table`. The rest is unpacked:

- `unpack_layout` reads width, height and number of screens, then runs. A run is a count and a value; bit 7 of the count means repeat the value, otherwise it goes up by one each time. `$FF` ends it.
- The layout goes to `wram_map_front` or `wram_map_back`, 32 screens to a row.
- `unpack_layer_map` writes every screen as 16 x 16 block numbers, `$200` bytes each. The front starts at `$7E:2800` (`wram_block_map`), the back at `$7E:A600`.

Three stages can use another map. The layout, screens and 32 pixel blocks change; the 16 pixel blocks and the back layer stay.

| Stage | Map | When |
| --- | --- | --- |
| 2, Blizzard Buffalo | `$0E` | Triad Thunder is owned, so Volt Catfish is beaten |
| 3, Gravity Beetle | `$0F` | Parasitic Bomb is owned, so Blast Hornet is beaten |
| `$0E`, lab 2 before Vile is beaten | `$10` | always |

## Map drawing

- `select_front_layer` and `select_back_layer` fill `$1FE2` to `$1FF2`: VRAM base, position, last position, block numbers, 16 pixel blocks, layout. The front is at VRAM `$5000`, the back at `$5800`.
- `draw_front_screen` and `draw_back_screen` draw a whole screen from the bottom up, two rows a frame.
- `draw_front_edges` and `draw_back_edges` draw a new row or column when the position passes an 8 pixel line. They run only when the first byte of the layer's record is not 0.
- `redraw_front_block` updates one 16 x 16 block at the point `$00`, `$02` if it is near the screen.
- All of them write to `wram_vram_long_queue`.
- `back_layer_start_scroll_in` would bring in a whole new back layer in play: state 6, `back_layer_scroll_in`, jumps the layer 256 pixels down and moves it back 16 pixels a frame, so each new row is drawn at the edge. Nothing calls it.

## Changing blocks in play

- `change_blocks_at` (`$02:C411`): A is a patch number for the stage, `$002C`/`$002E` the origin in pixels. `change_blocks` (`$02:C400`) uses origin 0.
- Patch lists start at `$05:E739`, one per stage. A patch writes 16 pixel blocks to `wram_block_map`, and the ones near the screen are also sent to VRAM through the long queue.
- Bit 0 of a patch's first byte picks the layer: set is front, clear is back. Each run then holds a byte, x, y and an offset to the block numbers. In the byte, bit 0 set means down and clear means across, bits 1 to 6 are the length, bit 7 is sent on to the VRAM mode. Length 0 ends the patch.
- `spawn_map_part_writer`, which nothing calls, makes a small object that applies the patch on its next run. Bit 7 of the number in `$0000` means origin 0; the patch number is in `$0001`.
- `update_rival_gate` opens a wall in stage 10 with two patches once Bit and Byte are both beaten.

## Palettes and helpers

- `load_palette_set` (Y = set number times 2) and `load_palette_set_at` (X = colours to add to each target) read a list at `$06:8180`: colour count, source address in bank `$0C`, first colour; a count of 0 ends it.
- `write_ram_list` copies bytes to fixed RAM addresses from a list at `$06:A842`: run count, run length, address, bytes. Only `start_camera` calls it. Every checkpoint record gives list 0, which is empty, so in X3 it does nothing.
- `place_shot_at_muzzle` puts a shot at the player's gun, by the player's frame. X and Zero have their own tables in bank `$39`.
- `spawn_debris` makes effect `$2B` at the object. Y is the kind. Nothing calls it. `spawn_own_debris` uses the pieces listed for the enemy type at `$06:A69F`, four for each.

## Going back from the pause menu

`restore_stage_graphics` loads everything the menu overwrote: the front layer, palettes, sprites, tiles and sets. Two bytes let a scene add its own set, stored as the set number times 2:

- `$1F60` replaces the stage's own set. `$FF` means two fixed uploads for a scene.
- `$1F61` is loaded last.

## Camera zone (small object 0)

`update_camera_zone`. The stage and param pick a record: right, left, bottom, top, then a list of numbers ending in 0. While the player is inside, each number picks a pair (address, value) at `$03:F2CC` that is written. All pairs in the table set one of the four target limits of the camera. The camera then moves to them two pixels a frame. The object goes when the box is more than 64 pixels off the left, right or top of the screen, or 96 below it.

## Palette zone (effect `$33`)

`update_palette_zone` loads a palette while the player is in a box: left, right, top, bottom, 8 bytes at `$06:DBE1`, by param. In stage 2, params below `$11` work only until Volt Catfish is beaten, and `$11` to `$1F` and from `$58` up only after that, like the map. `$20` to `$57` always work.

## Water (small objects 7 and 8)

`update_water_box` replaces X2's water surface effect. The param picks a box at `$06:DFF3`: right, left, bottom, top. While the camera is near the box, an HDMA table shows layer 3 over the part of the screen that lies in it, blended with the picture. It loads tile sections 1 and 2 itself, and holds `wram_message_state` at `$80`. A negative param is only a tint zone, x `$0400` to `$07F0` (`water_tint_*`). Param 0 drains when the camera passes x `$1200` (`water_box_drain`). In stage 4, past x `$1000`, the water is off while the player is above y `$02C0` (`water_box_check_stage_4_top`).

`wram_water_level` is read by the player and the splashes, but nothing was found that writes it.
