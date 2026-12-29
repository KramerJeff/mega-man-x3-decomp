# Source map

Where each part of the game's code is, and which note describes it. File names are the names of the objects or systems they hold. `config/layout.yaml` decides which routine goes in which file.

| Folder in `asm/` | What it holds | Note |
| --- | --- | --- |
| `engine/` | reset, interrupts, tasks, camera, block changes, graphics and sound uploads | `boot_and_interrupts.md`, `loading_and_maps.md`, `sound.md` |
| `game/` | the main loop, stage select, pause, password, text, scenes and the ending | `game_flow.md`, `menus.md` |
| `title/` | title screen, menu, attract mode and opening | `game_flow.md`, `menus.md` |
| `objects/` | the object lists, movement, animation, hits and drawing | `objects.md` |
| `terrain/` | blocks, floors, walls and ceilings | `player.md` |
| `player/` | X and Zero under the player's control | `player.md` |
| `weapons/` | the player's shots and their effects | `weapons.md` |
| `vehicles/` | ride armours, and Zero's scenes, which use the same slot | `vehicles.md` |
| `items/`, `stage_objects/` | pickups, doors, teleporters, lines and zones | `items_and_stage_objects.md`, `object_types.md` |
| `enemies/`, `enemy_shots/` | enemies, and what enemies and bosses fire | `enemies.md`, `object_types.md` |
| `bosses/` | bosses and their parts | `bosses.md` |
| `effects/` | sparks, smoke, debris and attached parts | `object_types.md` |
| `cx4/`, `cx4.asm` | the wireframe logo and the chip's self-test, and the chip's own program | `cx4.md` |
| `bank_XX.asm` | the data left in each bank | `data_formats.md` |

## How much the notes cover

Every file belongs to a system that has a note, and every object type has a row in `object_types.md`. The notes describe behaviour by system and by object, not routine by routine. `docs/COVERAGE.md` counts only routines whose exact name appears in a note, so its "Documented routines" line is low.
