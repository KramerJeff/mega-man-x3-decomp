# Open issues

What the audit of 2026-12-29 left open. None of it stops the ROM from rebuilding. Types and stages are hexadecimal.

## Names

- Likely by the order or text of the credits, not proved: Spycopter `update_spycopter`, Escanail `update_escanail`, Caterkiller `update_caterkiller`, Meta Capsule `update_meta_capsule`, Mine Tortoise `update_mine_tortoise`, Atareeter `update_atareeter`, Snow Rider `update_snow_rider`, Drimole-W `update_drimole`, Rex-2000 `update_rex`, Volt Kurageil `update_volt_kurageil`.
- No official name known: `update_cargo_flyer`, `update_spiked_ball`, `update_pole_spark`, `update_swivel_gun`.
- Credit names without an enemy: Hangerter, Earth Commander. Snow Slider is likely the Snow Rider on his sled.
- Words taken from the likely look: "door" in `update_vault_door`, "box" in `update_box_stack`, "sight" in `swivel_gun_spawn_sight`.

## Types and states nothing makes

Settled (2026-12-29) with `python -m tools.makers`. It takes every store to a type or state byte and walks back to every number that can be in the register, through branches and callers. Stores that take the number from a table or from the maker's own type were read by hand. None of the numbers below comes out, and no stage places them. They are spare numbers, mostly from X2.

Many share a routine with a number that is in use, so the routine itself may run.

- Stage objects 03, 0C, 0E, 0F, 10, 13 to 15, 18, 19. Effects 03, 08, 1B, 28, 3A to 3F. Small objects 01, 02, 06, 07, 0F, 11 to 14, 16, 19, 1C, 1D, 1F; 1B only by `spawn_map_part_writer`, which nothing calls. Shot effects 00, 02, 05, 06, 08 to 0A. Enemy shot 00. Enemies 01, 04, 15.
- Kind 2 of `update_tombort_shot`, 6 of `update_seahorse_acid`, 4 of `update_crawfish_shot`. Param `$80` of `update_helit`, 0 of `update_wild_tank`, 0 and 3 of `update_ganseki_carrier`.
- Player states `$3A` and `$40`: only by `force_scene_walk` and `force_new_power`, which nothing calls. `$74` and ride armour sub state `$2E`: nothing.
- Back layer state 6: only by `back_layer_start_scroll_in`, whose only caller, `back_layer_start_scroll_in_long`, is never called.
- `wram_water_level` is only read and cleared. `wram_nmi_mode` is only cleared or put back, and nothing writes `$09D5`, so mode 4, the split screen, never runs.

Not covered: a store through a pointer. The code has 53. By their files they write map, tile, HDMA, shot position and spawn flag buffers.

## Bugs

The rows of `bugs.md` and `quirks.md` that were worth a movie are proved: `tests/test_original_bugs.py` runs the original routine with a chosen state and checks what it writes. How each looks in a real game was not seen.

Still from reading only:

- `load_stage`: wrong graphics set after a death with the helmet and the item map shown (stages 2, 4, 0A, 0B). How much the section's own tiles hide is not known.
- `spawn_ride_armour_hawk_jet`: that the Kangaroo gets no jet is proved. That one was meant is a guess.

## Not checked by play

- The second TAS, `movies/tas_3241m.txt` (100% items), plays Vile in his factory, the fusion of Bit and Byte, Godkarmachine, Volt Kurageil, the saber's waves and the stage teleporter from power-on, with no RAM set.
- Still only in scene movies (`config/scenes.yaml`), which set RAM to get there: Vile in the lab, Press Disposer, the four ride armours and the cargo ambush. They prove what the code does, not that play can reach it.
- The TAS 3247M (few upgrades) is not imported. The steps are in `docs/TAS.md`, but it would likely add little.
- `$02:F81E` is the one logged address that is not shown as code: see `quirks.md`.

## C port

What the checks do not prove (`systems/c_port.md`, "Known gaps", has the rest):

- 20 routines never ran, in a movie or in `check_port`. Their C was compared with the assembly by eye (2026-12-30): `acid_burst_throw`, `byte_resume`, `cargo_ambush_raise_platform`, `cargo_ambush_wait_for_player`, `crawfish_caught`, `crawfish_resume`, `crawfish_stunned`, `doppler_resume`, `doppler_stunned`, `goliath_resume`, `item_capsule_clear_blocks`, `mosquitus_set_drink_palette`, `neon_tiger_caught`, `neon_tiger_stunned`, `press_disposer_note_second_junk_unused`, `release_next_caught_enemy`, `run_debug_map_editor`, `sliding_block_reset_draw_blocks`, `update_map_part_writer`, `updraft_fan_clear_blocks`.
- `check_port` ran over all the C with 60 tries (2026-12-30). It found one fault, now fixed: video copies were started without waiting for them. It reached about 104,000 of 115,000 instructions. The rest was read, not proved.
- `palette_add_long`, `palette_subtract_long`, `upload_sprite_tiles_long` and `load_section_palettes_changed` still differ in made-up states. The game never calls them, so there is no real state to try.
- `latched_bomb_push_enemy` and `gravity_well_drop_debris` leave another high byte in Y. No reader was found.

## Other

- `init_new_game` clears `wram_ride_armours_and_chips` twice; the second was likely meant for another byte.
- `radar_spawn_blips` compares a stage number with flag bytes; what was meant is not known.
