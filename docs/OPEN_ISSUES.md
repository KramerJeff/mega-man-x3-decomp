# Open issues

What the audit of 2026-12-29 left open. None of it stops the ROM from rebuilding. Types and stages are hexadecimal.

## Names

- Likely by the order or text of the credits, not proved: Spycopter `update_spycopter`, Escanail `update_escanail`, Caterkiller `update_caterkiller`, Meta Capsule `update_meta_capsule`, Mine Tortoise `update_mine_tortoise`, Atareeter `update_atareeter`, Snow Rider `update_snow_rider`, Drimole-W `update_drimole`, Rex-2000 `update_rex`, Volt Kurageil `update_volt_kurageil`.
- No official name known: `update_cargo_flyer`, `update_spiked_ball`, `update_pole_spark`, `update_swivel_gun`.
- Credit names without an enemy: Hangerter, Earth Commander. Snow Slider is likely the Snow Rider on his sled.
- Words taken from the likely look: "door" in `update_vault_door`, "box" in `update_box_stack`, "jets" in `update_godkarmachine_jet`, "sight" in `swivel_gun_spawn_sight`.

## Makers and starters not found

- Stage objects: 03 `update_extra_life_item`, 0C `update_boss_teleporter`, 0E and 0F `update_stepped_door`, 10 `update_door`, 13 to 15 `update_captive_x`, 18 and 19 `update_stage_teleporter`.
- Effects: 03 `update_parallax_split`, 08 `update_falling_part`, 1B `update_buffalo_effect`, 28 `update_rex_part`, 3A to 3F `update_beaten_teleporter_blocks`.
- Small objects: 01 `update_side_window`, 02 `update_wall_opener`, 06 `update_layer_3_parallax`, 07 `update_water_box`, 0F `update_maoh_backdrop`, 11 and 12 `update_graphics_line`, 13 `update_stage_end_line`, 14, 16, 19, 1C, 1D `update_section_line`, 1F `update_back_layer_offset`. 1B `update_map_part_writer` has a maker, `spawn_map_part_writer`, that nothing calls.
- Shot effects: 00 `update_giga_crush_particle`, 02 `update_parasitic_bomb_marker`, 05 and 06 `update_player_aura`, 08 to 0A `update_particle`.
- Enemy shots: 00 `update_snow_rider_shot`; kind 2 of `update_tombort_shot`; kind 6 of `update_seahorse_acid`; kind 4 of `update_crawfish_shot` (only `crawfish_spawn_shot_unused`).
- Enemies: 01 `update_hold_player_while_loading`, 15 `update_unused_hornet`. For 04 `update_stage_clear` no plain store was found, though it runs.
- Placed nowhere: `update_helit` param `$80`, `update_wild_tank` param 0, `update_ganseki_carrier` params 0 and 3.
- Player and vehicle states nothing starts: `player_scene_walk` (3A), `player_new_power` (40), `player_knocked_down` (74), ride armour sub state 2E, back layer state 6 `back_layer_scroll_in`.
- RAM with no writer found: `wram_water_level`. Mode 4 of `wram_nmi_mode` is never set. A search cannot rule out an indirect write.
- What lets the player go from the hold of `update_sigma_virus_chase`.

## Bugs not replayed

All rows of `bugs.md` come from reading. Those worth a movie, as the effect should be seen:

- `load_stage`: wrong graphics set after a death with the helmet and the item map shown (stages 2, 4, 0A, 0B). How much the section's own tiles hide is not known.
- `breakable_wall_spawn_debris`: the four pieces of debris almost never come.
- `gravity_beetle_init_effect`: dash debris can jump to an old height.
- `latched_bomb_find_target`, `bomb_sight_find_target`, `frog_torpedo_find_target`: first target in the list, not the nearest.
- `frog_torpedo_run`: 44 frames of aiming, not 300.
- `charged_tornado_fang_check_solid_enemy`: only the first enemy slot counts.
- `spawn_ride_armour_hawk_jet`: no jet for the Kangaroo's dash. What was meant is likely only.
- `goliath_lobbed_shot_fly`, `volt_kurageil_start_right_hand`: a pixel off by a stray carry.
- `falling_bridge_limit_fall_speed`, `press_disposer_junk_limit_speed`: fall speeds.
- `sigma_recoil`: no push back. `toxic_seahorse_hop_land`: always one more hop. `catfish_thrown_spark_run`: double speed.
- `kaiser_sigma_missiles_fire_all`: a wait of 256 frames.
- `doppler_shot_resume`, `byte_shot_resume`: a shot caught by Gravity Well.
- `cargo_flyer_cargo_released`: the ambush of stage 1 must be reached first.
- `spawn_boss_intro_effect`, `spawn_boss_intro_pieces`, `find_enemy_slot`: need a full list.
- Quirk: `player_scene_wait` started in the air reads speeds past its table (`set_state_speed`).

## Looks not seen

No picture was looked at by the audits.

- `update_cargo_ambush` and `update_cargo_flyer`: never seen in play.
- The panels of `player_radar` (effect 10, params 7, 8, 9).
- The right end part of `update_press_disposer`, param 3.
- `update_godkarmachine_jet`: likely the jets he flies up on.
- `update_factory_entrance_cover`: likely the floor over the way to Vile's factory.
- `update_player_state_flash`: made by `spawn_after_image`, so it may be an after-image.

## Not checked by play

- Vile's fights, the other ways to beat Bit and Byte, and most ride armour moves: no movie shows them, so their pointers are proven only by reading.
- Bank `$09`, the sound data, has no byte added in the moved ROM.
- The second TAS versions 3241M and 3247M need BizHawk, which we do not run.
- `$02:F81E` is the one logged address that is not shown as code: see `quirks.md`.

## C port

What the checks do not prove (`systems/c_port.md`, "Known gaps", has the rest):

- 33 routines never ran, in a movie or in `check_port`. Their C was compared with the assembly by eye (2026-12-29). Among them: the stepped doors, the stage teleporter, the Cross Shot after a hit, the breakable floor for ride armours when it is caught, the debug map editor.
- `check_port` last ran with few random states (up to 6 tries, not 60) and reached 95,287 of 115,157 instructions. A longer run may find more.
- `latched_bomb_push_enemy` and `gravity_well_drop_debris` leave another high byte in Y. No reader was found.
- `cx4_build_sprites` differs from the chip in 2 of 16,874 checks. The case shown is a made-up state. Not explained.
- `cx4_draw_wireframe` (2 of 2,006) and `cx4_clear_and_draw_wireframe` (3 of 2,468) also differ. In the cases shown a made-up address points at data that is no wireframe model, likely the cause.
- Routines that draw changed blocks (`sliding_wall_block_draw_blocks`, `hamma_hamma_explode_with_floor`, `press_disposer_defeat_begin` and others) differ when the checker borrows a state from another stage. The block list is then likely not one of theirs.

## Other

- `init_new_game` clears `wram_ride_armours_and_chips` twice; the second was likely meant for another byte.
- `radar_spawn_blips` compares a stage number with flag bytes; what was meant is not known.
- Which routine breaks tile `$3C` with the helmet was not read again.
- Comparisons with X2 were not checked, except `start_load_graphics_set`.
