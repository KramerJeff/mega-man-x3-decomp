# Bugs, dead code and leftovers

Everything here was read in the code. It is in the original ROM; the disassembly keeps it and a C port must copy what shows in play. Working oddities are in `quirks.md`.

The rows with a test in `tests/test_original_bugs.py` were proved by running the original routine with a chosen state. The others come from reading. No row was checked against a recorded play. Addresses are for looking things up; the labels are what the source uses.

## Bugs that can show in play

| Where | What it does | What was meant | Effect |
| --- | --- | --- | --- |
| `latched_bomb_find_target` `$01:9927`, `bomb_sight_find_target` `$01:B025`, `frog_torpedo_find_target` `$01:CAE0` | The best x and y distance start at `$7FFF`, and a candidate is kept only when it is not smaller. So nothing is ever kept as best | Keep the nearest | The bomb, the sight and the torpedo always pick the first fitting enemy in the list, however far away it is |
| `frog_torpedo_start` `$01:C989`, `frog_torpedo_run` `$01:C9F2` | The aiming time is stored as the word 300, but only the low byte is counted | Count the word | The torpedo looks for targets for 44 frames, not 300 |
| `charged_tornado_fang_check_solid_enemy` `$01:BFFE` | Steps Y through the enemy slots but reads through X | Read through Y | The drill clings to a solid object only when that is in the first slot (`$0D18`) |
| `player_up_dash` `$04:8C05`, `player_air_dash` `$04:8AB6` | `bit $04` tests the contact bits against the fraction of the x position | `bit #$04`, on the floor | `PLAYER_FLOOR_SNAP_OFF` is cleared or kept by chance during the dash |
| `load_stage` `$00:A1D0` | After a death, when the item map was already shown, it skips the load of the stage number into Y, which is still 0. It then loads the graphics set of the first entry of `$06:8943`, `$66` | Read the entry of the stage | Needs the helmet. Stages 0 and 3 want `$66`. Stages 2, 4, 10 and 11 do not get their own set back, and the others get one they should not. Wrong background tiles wherever the section's own tiles do not cover them (likely) |
| `spawn_ride_armour_hawk_jet` `$03:A67C` | Does nothing unless the armour is the Hawk, but the Kangaroo's `ride_armour_drill_hold` and `ride_armour_drill_dash` call it | An effect for the drill dash (likely) | The Kangaroo's dash has no jet |
| `goliath_lobbed_shot_fly` `$05:B5FC` | Adds `$A0` to the camera with the carry left by the calls before it (`step_anim` keeps the flags, so it comes from `draw_on_screen`), and compares only the low byte of y | `clc`, and a compare of the word | The shot stops a pixel low when its draw list already holds 32 sprites |
| `volt_kurageil_start_right_hand` `$3C:B87B` | `rep #$20` before an `adc`, where the left hand has `rep #$21` | Clear the carry | The right hand can start one pixel lower, by the carry of the call before |
| `victoroid_fist_count_down` `$04:FD2F`, `tombort_wing_scrap_count_down` `$05:CBE6` | `cmp $10`, the attribute byte | `cmp #$10` | The blink before the end changes speed at the wrong time |
| `walk_blaster_shot_remove` `$3A:FA16` | Compares what `step_anim` left in A | Load the timer `$34` | The fade does not blink as planned |
| `press_disposer_junk_limit_speed` `$08:D284` | Tests for `$0300` or more, which is a rising speed | Limit the fall at `$FD00` | Junk falls without a limit |
| `falling_bridge_limit_fall_speed` `$3C:B32A` | The test is the wrong way round | Limit the fall at `$FC00` | A piece that starts to fall jumps to `$FC00` at once |
| `meta_capsule_shot_probe_above_other_end` `$04:F588` | `dec` in the negation of the offset | `inc` | Looks 10 pixels away, not 8 |
| `cargo_flyer_cargo_released` `$04:F866` | Tells the flyer that its load was destroyed only in state 0, but runs in state 2 | Test for state 2 | The flyer never hears of it. Not seen in play |
| `draw_within_margin` `$02:D5DA` | Keeps only the low byte of the margin. `drimole_body_run`, `drimole_drill_run` and `drimole_part_blink_with_owner` ask for `$0140` | A margin of `$0140` | They get `$40` |
| `pole_spark_check_player_near` `$05:BBAF` | `eor #$0FFF` in the negation | `eor #$FFFF` | A player below always counts as near, so the spark is not removed |
| `worm_seeker_start_segment` `$39:92F8` | Tests for segment 6, but the last is 5 | Test for 5 | The tail has the picture of a middle segment until its first turn |
| `toxic_seahorse_hop_land` `$13:E752` | The random choice of one or two more hops always gives one | One or two | One pattern less |
| `breakable_wall_spawn_debris` `$07:BAF7` | `bit $80`, a byte of the slot two further on, normally 0 or 1. The wall's own values are all even | `bit #$80` | The four pieces of debris almost never come |
| `gravity_beetle_init_effect` `$13:F9CA` | `stz $000C` without `,x` | `stz $000C,x` | `update_debris` bounces at the height in this word. The slot keeps the word of its last user, so when that is above the debris, a piece from his dash jumps up to it |
| `sigma_recoil` `$05:983A` | `plx` replaces the flags of the wall test, so the push back is always skipped. The skipped code also has `stz $05` for `sta $05` in one branch | Keep the flags | Sigma is not pushed back |
| `hotareeca_lobbed_shot_start` `$3D:FD26` | Byte values are stored with a 16-bit A. The store of the health (2) comes after that of the weakness row and clears it | `sep #$20` first | The shot has row 0, not 2. It has 2 health, so little changes |
| `doppler_shot_resume` `$05:B1F8`, `byte_shot_resume` `$05:B350` | Store 2 in the sub state | Store 2 in the state | Doppler's energy ball and Byte's mine can be caught by Gravity Well, as their row is 3. They then stay in state 8 with the sub state forced to 2, so the mine is stuck in that step |
| `catfish_shot_run` `$08:AFC3`, `catfish_thrown_spark_run` `$08:B149` | Both draw, animate and test for touch | Do it once | The thrown spark is drawn twice and animated at double speed |
| `kaiser_sigma_missiles_fire_all` `$05:9D13` | One way in does not set the timer `$39` | Set it to 20 | `kaiser_sigma_missiles_wait` then counts from 0, which is 256 frames |
| `spawn_boss_intro_effect` `$01:8156`, `spawn_boss_intro_pieces` `$01:8129` | Do not check whether a slot was found | Test Z after the finder | With a full list they write over a wrong address. All slots full is needed |
| `find_enemy_slot` `$02:D8A7` | Returns with 16-bit X and Y, also when it fails. So do the other finders. Several callers take the failure branch and then misread their next instruction | `sep #$10` before going on | Only when all slots are full |
| `mosquitus_spiked_ball_chase` `$08:B295` | Calls `check_overlap` with 8-bit index registers, so only the low byte of each hitbox pointer is read, and never sets X to the player | 16-bit registers, X on the player | The ball does not turn back when it touches the player, only at a wall or when its time is up (likely). By chance it can turn back early |

## Bugs without effect

| Where | What it does | What was meant | Why it does not show |
| --- | --- | --- | --- |
| `parasitic_bomb_deflected` `$01:974E` | The code that should throw the bomb back is written for a 16-bit A, but A is 8-bit, so it runs as other instructions | `rep #$20` first | `shot_reflected` has already made the bomb harmless. It just flies on |
| `check_struggle` `$04:87C3` | `lda #$3B`, so the opposite direction always counts as pressed | `lda $3B`, the buttons just pressed | Used only by the knocked down state, below |
| `check_knocked_down_over` `$04:8799` | `lda #$2B`, so the player always stands up, even in the air | `lda $2B`, the terrain touched | The knocked down state (`player_knocked_down`, `$74`) is never started, though many bosses test for it |
| `radar_spawn_blips` `$04:9036` | Compares the stage number with `wram_rivals_beaten` and `wram_rivals_appeared`, which are flag bytes | Not known | The result is never read |
| `shot_latches_on` `$04:D00E` | Stores A in `$33`, then X over it | | The first value is lost, the second is right |
| `load_stage` `$00:A1D0` | Tests the item map table one byte too far (`load_stage_data` for `load_item_map_data`) | | Only stage 8 reads 0, and skips a preload |
| `blade_cord_swing` `$01:B6F6` | Compares the new picture number with `$A2`, a byte of another slot, and tests the result only after an `ora #$80`, which is never 0 | `ora #$80`, then `cmp $17` | The tiles are loaded again every frame, but they are the same tiles |
| `press_disposer_check_crane_blocked` `$13:CFAD` | Answers "blocked" at once when bit 0 is set, then tests bit 0 again, so the second piece of junk is never looked at | Bit 0, then bit 1 | Bit 1 is set only by `press_disposer_note_second_junk_unused`, which nothing calls |
| `spiked_ball_spawn_next` `$07:CB0C` | `sta $0016` without `,x` | `sta $0016,x` | The start of the new ball sets the byte |
| `notor_banger_unused_return` `$07:89CF` | `stz $0001` without `,x`, and clears `$1A` and `$1D` twice but never `$1B` and `$1C`. The live code follows a dead `rts` under this label | Clear the four speed bytes | Landing has already cleared the speeds, and a free slot already has state 0 |
| `unused_hornet_start` `$07:BC9F` | Clears `$3E` twice | | The object is never made |
| `shurikein_floor_dash_run` `$3C:C190` | Three cases all give the value 6 | | One would do |
| `blast_hornet_sting_dive_return` `$39:9F98` | Tests `$36`, which is only ever cleared | | The other path is never taken |
| `goliath_wait` `$05:AEB3` | Step 1 always gives a dash: sub states 2 and 4 run the same code. The path of step 2 is never used | | The moves are only less varied |
| `light_capsule_start` `$13:C00B` | Goes straight to sub state 2 | | `light_capsule_rise` never runs. The capsule's spawn param is never read either |
| `hell_crusher_drill_resume` `$39:B372`, `bit_resume` `$07:8F62`, `byte_resume` `$3C:C463`, `volt_kurageil_resume` `$3C:B8B8`, `press_disposer_resume` `$13:C798`, `shurikein_resume` `$3C:BEEB`, `holding_pod_resume` `$05:C63E` | Store 2 in the sub state | Store 2 in the state | Their rows have 0 for Gravity Well, so state 8 never comes |
| `rex_shot_stunned` `$08:B61E` | Goes on by `OBJ_PARAM`, though `$3A` tells the kinds apart | Read `$3A` | The missile ends on any hit |
| `catfish_thrown_spark_run` `$08:B149` | Has an `rtl` where `rts` is needed | `rts` | Its caller tests for the same thing first |
| `sigma_virus_chase_turn_by_timers` `$05:A1E5` | Reads timers in `wram_fade_palette` that nothing starts | | Never turns this way |
| `init_new_game` `$00:9995` | Clears `wram_ride_armours_and_chips` twice | Clear a second byte (likely) | |
| `ending_cast_load` `$00:ADB2` | Stores the same scroll value twice | | |

Some tests do the same thing whichever way they go: `load_stage` (`wram_stage_started`), `weapon_get_load`, `back_layer_fixed_point`, `update_gravity_well_debris`, `stage_select_marker_run` (is the boss beaten), `stage_select_scroll_start`, `stage_select_portrait_wait`, `stage_select_item_list_print`, `player_start`, `player_fall_step`, `knocked_down_fly`, `lift_platform_remove`, `powered_lift_remove`, `meta_capsule_shot_remove`, `wall_cancer_ball_remove`, `sigma_wait`, `swivel_gun_remove`, `escape_countdown_remove` and `volt_kurageil_run`. `rolling_boulder_crumble` has a `cmp #$02` whose result is never used.

Six jumps in the sound driver have wrong addresses: see `sound.md`.

## States that never run

| Where | What is dead |
| --- | --- |
| `player_scene_walk` `$04:A127` | State `$3A`. Only `force_scene_walk` starts it, and nothing calls that |
| `player_new_power` `$04:A021` | State `$40`. Only `force_new_power` starts it, and nothing calls that |
| `player_knocked_down` `$04:86F8` | State `$74`. Nothing found starts it |
| `opening_door_pair_start` `$01:E463` | Jumps to the last state, so the wait, open, pass, close and delay states of the pair of doors never run |
| `door_freezes_enemies` `$01:E3DD` | Always returns 1, so the part of `door_open` that starts the layer 3 scene (`start_layer_3_scene`, task slot 5) is dead |
| `stage_select_scroll_start` `$03:8184` | Keeps the scroll in its hold state, so `stage_select_scroll_idle`, `stage_select_scroll_to_lab` and `stage_select_scroll_to_map` never run |
| `back_layer_scroll_in` `$00:E1EE` | State 6 of the back layer. Nothing starts it |
| `press_disposer_grinder_weaken` `$13:CC3B` | Never started, nor is `press_disposer_grinder_do_nothing` |
| `crawfish_shot_unused_kind` `$08:A9E1` | Kind 4 of Crush Crawfish's shots. Only `crawfish_spawn_shot_unused` makes it |

RAM that does nothing: `wram_water_level` is only read, `wram_nmi_skip` is only cleared and read, and the fourth byte of `wram_section_data` is only written. Mode 4 of `wram_nmi_mode` is never set.

## Code nothing calls

| Where | What it is |
| --- | --- |
| `run_debug_map_editor` `$03:874C` | Map editor. Pad 1 scrolls, pad 2 moves a cursor, picks up a block with A and writes it with Y |
| `record_demo` `$05:8926`, `record_demo_start` `$05:88C8` | Records the buttons for a demo |
| `update_sigma_challenge` `$01:EB4C` | X2's talk before Sigma |
| `update_unused_flyby` `$01:EFA8` | An X2 effect. With `update_dr_cain` and `update_opening_portrait` it is part of a run of whole unused objects in bank 1 |
| `update_dr_cain` `$01:ED81`, `update_opening_portrait` `$01:EE55` | The portrait still makes effect 43, and `update_unused_flyby` effect 44. Both are empty now |
| `update_unused_hornet` `$07:BC3A` | Enemy 15, an early Blast Hornet on the pattern of an X2 boss. Nothing makes one |
| `update_giga_crush_particle` `$01:83A0` | Shot effect 00, from X2's Giga Crush. Nothing makes one |
| `open_wide_message_window` `$00:964C`, `show_stage_exit_text` `$00:9E48`, `stage_exit_load_unused_scene` `$00:9EF9`, `weapon_get_wipe` `$00:A7B7` | Screens and text |
| `check_off_screen_by_margin` `$02:D5AB`, `copy_parent_position_unused` `$04:EBF9`, `snap_x_to_block_centre_unused` `$04:F598`, `check_stage_flag_unused` `$02:FD1E`, `spawn_debris` `$02:D940`, `spawn_enemy_4a` `$04:D691`, `spawn_map_part_writer` `$39:C0A0` | Shared helpers |
| `load_section_palettes_changed` `$00:B68B` | Another palette list for stages 4 and 6, by weapon bytes that mean something else in X3 |
| `start_unpack_fill` `$00:B3C7` | A second unpacker, called only by its own far entry |
| `spawn_bike_parts` `$04:97D9`, `player_set_flame_dash` `$04:9885`, `force_flame_dash` `$04:D2EC`, `force_flame_air_dash` `$04:D2FA`, `empty_check_combo_flag` `$04:B860`, `empty_check_combo_input` `$04:B861` | X2 moves. The two force routines now give the sabre states |
| `ride_armour_dash_punch_unused` `$03:9C80`, `crawfish_spawn_shot_unused` `$03:D62E`, `place_shot_at_x_muzzle_unused` `$01:9102`, `ride_armour_check_forward_held` `$03:A632`, `spawn_ride_armour_step_spark` `$03:A6B4`, `player_start_fall` `$04:D0D9`, `keep_sabre` `$04:9C70` | Parts of the ride armour, Crush Crawfish, the buster and the player |
| `spinning_blade_fly_timer_unused` `$01:A133`, `ground_thunder_check_punch_unused` `$01:B2A5`, `charged_gravity_well_check_pose_unused` `$01:B977`, `charged_frost_shield_spawn_bubble_unused` `$01:BDC8` | Older pieces of the weapons |
| `stop_layer_3_scene_unused` `$01:E408`, `searchlight_show_long_unused` `$01:E6C5`, `teleporter_say_and_remove_unused` `$01:ED43`, `lift_platform_die_unused` `$07:E467`, `tombort_swoop_unused` `$07:DA85`, `electric_barrier_next_step_unused` `$04:DFF7`, `powered_lift_remove_unused` `$04:E0CF`, `ganseki_carrier_shot_end_unused` `$08:CA86` | Ends and entries of stage objects |
| `press_disposer_note_second_junk_unused` `$13:CDB4` | Notes a second piece of junk, which `press_disposer_check_crane_blocked` was to look at |

The motion of an older logo (`wireframe_logo_old_*`, from `$07:8233`) is unused too.

Two pieces of older code are kept as data, because newer code was put over their start:

- bank `$04` from `$04:FD5D`, after `victoroid_fist_count_down`: Victoroid's shot, then a gate that tests `wram_rivals_beaten`;
- bank `$3F` from `$3F:F19E`, after `powered_lift_debris_check_hits_lift`: the debris of the powered lift.
