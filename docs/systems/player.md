# Player

Code: `$04:8000-$04:BBCC`, entered at `update_player`. The slot starts at `$09D8` (`wram_player_active`). `PLAYER_*` offsets count from there and are in `config/structs.yaml`.

Shots, weapons and energy are in `weapons.md`. Touching, object damage and the item map are in `objects.md` and `loading_and_maps.md`.

## X or Zero

`PLAYER_CHARACTER` is 0 for X and 2 for Zero. Bit 1 of `wram_player_flags` holds the character that is wanted. `pause_menu_call_switch` flips that bit and starts state `$76`. `swap_change` copies it to `PLAYER_CHARACTER` while the player is hidden. `player_start` always starts a stage as X.

| | X | Zero |
| --- | --- | --- |
| Most health | 16, and 2 for each heart tank (`set_max_health`) | 28 |
| Weapons | All | Buster only: `switch_weapon` returns at once |
| Charge | The third level, and any charged weapon, need the buster upgrade | All levels, then the sabre |
| Air dash, chips, body armour | With the upgrades | Never |
| Ride armour | Yes | No |
| After-image on a dash | Yes | No |
| Standing hitbox | `$06:B404` | `$06:B40E`: half height 18, not 14, and centre 4 pixels lower |
| Death | A ring of 8 orbs, again every 32 frames | Falls over |

- `PLAYER_X_HEALTH` keeps X's health while Zero plays. Zero starts with full health.
- The swap to Zero sets bit 0 of `wram_stage_flags`. The pause menu then refuses another call in that stage.
- Zero's death sets bit 7 of `wram_death_done`. `game_flow.md` tells what follows.
- Bit 6 of `wram_progress_flags`: Zero is lost for good. Bit 7: X has Zero's sabre.

## Each frame

`update_player`:

1. Joins terrain sides and solid object sides in `PLAYER_SOLID_SIDES`.
2. Sets `PLAYER_HURT_OFF` from `wram_scene_running`, `PLAYER_INVULNERABLE` and `PLAYER_CONTACT_IMMUNE`.
3. Sets gravity, and makes splashes and drips.
4. Adds the buttons that scenes press.
5. Switches weapon. `hold_fire_for_parasitic_bomb` and `hold_fire_for_tornado_fang` then look at the fire button.
6. Runs `player_start` once, and `player_run` after that.
7. Adds slope and ice speed. The player skips this while `PLAYER_SCENE_HOLD` is set, or in states `$6E`, `$70` and `$72`.
8. Makes bubbles and loads the tiles of the frame.

`player_run`:

1. If `wram_stage_end` is positive and the player lives, it starts state `$1A`.
2. It runs the blink after a hit, `update_hyper_charge`, `update_charge`, `check_dash_tap`, `check_dash_button` and `check_low_health`.
3. It takes a forced state, runs `heal_while_standing`, then the state in `PLAYER_SUB_STATE`. `PLAYER_STEP` is the step inside a state.
4. It clears bits `$29` of `PLAYER_SHOT_CONTROL` and starts the state asked for in `PLAYER_NEXT_ACTION`: 2 Gravity Well, 4 Ray Splasher, 6 Triad Thunder, 8 sabre.

## States

| State | Routine | What it does |
| --- | --- | --- |
| `$00` | `player_stand` | Waits |
| `$02`, `$04` | `player_walk_start`, `player_walk` | Five slow frames, then the full speed |
| `$06`, `$08`, `$0A` | `player_jump`, `player_fall`, `player_land` | Rises while jump is held. Landing takes 4 frames |
| `$0C` | `player_die` | 30 frames frozen, then 160 with the burst and a fade to white |
| `$0E` | `player_hurt` | Thrown back. Blinks for 60 frames after |
| `$10`, `$12` | `player_wall_kick`, `player_wall_slide` | 4 frames on the wall, then away. The slide hangs for 8 frames first |
| `$14`, `$20` | `player_dash`, `player_dash_end` | 33 frames, then 8 to stop |
| `$16`, `$18`, `$1C` | `player_held_still`, `player_hold_state`, `player_in_grab` | Held by a boss; by an item or a scene; by a door or a teleporter |
| `$1A` | `player_leave_stage` | The end of a stage: song, pose, beam out |
| `$1E`, `$46` | `player_scene_wait` | Falls, stands and waits. `$46` does not go back to falling |
| `$22` | `player_arrive` | Beams in, poses, then stands or shows the item map |
| `$24` to `$2A` | `player_ladder_grab`, `player_ladder_climb_off`, `player_ladder_climb_down`, `player_ladder` | Ladders. Twice as fast with leg and buster upgrades |
| `$2C` | `player_ride_armour` | Plays `PLAYER_SCENE_ANIM`. The ride armour moves the player |
| `$34`, `$38` | `player_teleport_out`, `player_weapon_pose` | Pose, then up and away; the pose in an armour capsule |
| `$3A`, `$40` | `player_scene_walk`, `player_new_power` | A walk to the left side; a shooting pose. Nothing starts them |
| `$48` | `player_water_jump` | A jump from the surface |
| `$4A`, `$4C` | `player_first_shot`, `player_second_shot` | The two strong shots on the ground. `$4E` and `$50` are the same in the air |
| `$54`, `$56`, `$68`, `$6A` | `player_air_dash`, `player_air_dash_end`, `player_up_dash`, `player_up_dash_end` | The air dash, 17 frames; the dash straight up, 33 |
| `$5C`, `$5E`, `$76` | `player_sabre`, `player_air_sabre`, `player_swap` | The sabre; X and Zero change places, hidden for 30 frames |
| `$5A`, `$64`, `$7A` | `player_intro`, `player_ending_walk`, `player_ending_stand` | The start of the opening stage; the ending |
| `$66` | `player_walk_to_x` | Walks to `PLAYER_WALK_TARGET_X`, turns right, waits |
| `$6C` | `show_shoot_pose` | Never entered. Forced state `$EC` runs it once inside the current state |
| `$6E`, `$70`, `$72` | `player_gravity_well`, `player_ray_splasher`, `player_triad_thunder` | Poses for three charged weapons |
| `$74` | `player_knocked_down` | Lies down until 240 frames are up. Nothing starts it |
| `$78` | `player_radar` | The item map |

`$2E`, `$30`, `$32`, `$36`, `$3C`, `$3E`, `$42`, `$44`, `$52`, `$58`, `$60` and `$62` are a bare `rts`. `set_state_speed` reads x speed, y speed and gravity from `$06:B272`, 6 bytes for each state before `$3C`.

## Moves

Walking is `$0178` (`$0198` or `$01C8` on slopes), a dash `$0375`, a jump `$0553` up (`$05C9` or `$0621` from a walk on a slope). The dash straight up starts at `$0078` and goes on at `$0500`. A wall slide falls at `$0200`. Gravity adds `$40` a frame, up to `$0580`.

- **Dash.** The dash button, or two taps the same way within 12 frames, from states `$00`, `$02`, `$04` and `$0A`.
- **Air dash.** X with the leg upgrade, from `$06` or `$08`. Two taps up, or up and the dash button, give the dash straight up.
- **Second air dash.** One more, or one after a dash jump, needs the leg chip and `PLAYER_AIR_DASH_READY`. Standing, landing, a wall kick, a wall slide and a jump from the water surface set that byte.
- **Ice and water.** `PLAYER_ICE_SPEED` carries the player on after letting go, and drops by `$10` a frame. Gravity is `$20` below the water level. In water tiles it is `$21`, and the fall is at most `$02C0`.

## Upgrades

`wram_armour`: `$01` helmet, `$02` buster, `$04` body, `$08` legs. The high four bits are the sub tanks found.

`wram_ride_armours_and_chips`: `$01` to `$08` are the ride armours (see `vehicles.md`), and `$10` to `$80` the chips:

- `$10`, helmet: 1 health after standing 308 frames with no button, then every 180. With full health it fills a sub tank.
- `$20`, buster: a hit adds 64 times its damage to `wram_hyper_energy`.
- `$40`, body: the force field takes off more.
- `$80`, legs: the second air dash.

All four chips give the gold palette. No other effect of the full set was found in the player's code. With the helmet, X may start a jump right under a `$3C` tile (`check_ceiling`). His head still stops at it, and it does not break.

## Damage

- `damage_player` takes an object's `OBJ_DAMAGE`. `damage_player_knockback` takes `PLAYER_DAMAGE`, which spikes set. `damage_player_quietly` does the same without the throw.
- The body armour halves damage and always leaves at least 1. The upward throw is half as fast.
- That hit also starts a force field, bits 4 to 7 of `wram_player_flags`, for up to 300 frames (`update_body_armour_field`). Without the chip the next hit does 1 less and ends the field. With the chip the next hit does 2 less. The field then stays on screen, but takes nothing more off.
- `check_low_health` picks the tired pose at a quarter of full health.

## Charge

`update_charge` counts `PLAYER_CHARGE_TIME` while fire is held.

| `PLAYER_CHARGE_STATE` | Routine | From frame | When fire is let go |
| --- | --- | --- | --- |
| `$02` | `charge_start` | | Nothing extra |
| `$04` | `charge_first_level` | 20 | Shot level 2 |
| `$06` | `charge_second_level` | 80 | Shot level 8. X with the sabre but no buster upgrade gets the sabre too |
| `$08` | `charge_third_level` | 140 | Two strong shots. Another weapon fires its charged shot |
| `$0A` | `charge_full` | 200 | The same, and the sabre for Zero, or for X with the buster and bit 7 of `wram_progress_flags` |
| `$0C` | `charge_wait_for_sabre` | | Waits until the sabre is used |

`PLAYER_FIRST_SHOT_READY`, `PLAYER_SECOND_SHOT_READY` and `PLAYER_SABRE_READY` are used in that order. The first strong shot leaves when fire is let go. The second, and then the sabre, take one press each.

| Charge | X's shots | Zero's shots |
| --- | --- | --- |
| Level 8, frame 80 | `$03` | `$03` |
| Frame 140 | `$1D`, then `$01` | `$01`, then `$03` |
| Frame 200 | `$1D`, then `$03` | `$03`, then `$03` |

The types come from `choose_shot_type`, `fire_first_shot_type` and `fire_second_shot_type`, and are listed in `weapons.md`. On a wall the strong shots leave without a state of their own: `$1D` first for X, then `$01` or `$03`.

`PLAYER_SHOT_CONTROL`: `$01` hyper shot fired, `$02` hyper energy full, `$04` aura shown, `$08` this shot is free, `$10` knocked down, `$20` no normal shot this frame, `$40` a scene ended while scene flag `$10` was set, `$80` hyper charge on.

## Scenes

A caller stores a state with bit 7 set in `PLAYER_FORCED_STATE`. It is ignored while the player dies. Bit 7 of `PLAYER_SCENE_FLAGS` also takes the step from `PLAYER_FORCED_STEP`.

| Routine | State | Used by |
| --- | --- | --- |
| `player_hold_for_scene`, `player_resume` | `$18`, then the saved state | Items, doors |
| `player_enter_door`, `player_end_scene_wait` | `$1E`, then `$00` | Messages, boss entrances |
| `player_grab`, `player_let_go` | `$1C`, then the saved state | Doors, teleporters |
| `force_walk_to_x`, `player_end_scene` | `$66`, then `$00` | Scenes with a walk. A ride armour gets the order if the player rides one |
| `player_held_by_boss`, `player_release_grab` | `$16`, then `$08` | Bosses that hold the player |
| `force_teleport_out` | `$34` | The end of a scene |

The player talks, animation `$87`, while a message prints and `wram_message_cue` is 2. `player_intro` hides the player until a ship (enemy `$17`) comes. The player jumps onto its side, hangs there and shoots, and drops when the camera reaches x `$0A00`. `wram_random_seed` is `$0D37` during the scene and is put back after it.

## Terrain

A collision byte is a kind, with bit 6 set for a moving tile and bit 7 for a slippery one.

| Kind | Meaning | Kind | Meaning |
| --- | --- | --- | --- |
| 0, `$0F`, `$10` | Empty | `$33` and up | Solid |
| 1 to `$0C` | Slopes, 1 to 4 steep | `$36` | Solid, with no wall slide or wall kick |
| `$0D`, `$0E` | Water | `$37`, `$38` | Conveyor to the left, to the right |
| `$11` | Quicksand | `$3C` | Solid, with no wall slide or wall kick. The girders of the crane shaft in stage 6 |
| `$12`, `$13` | Ladder and its top | `$3E` | Spikes, 2 damage |
| `$30`, `$31` | Empty, but they splash; see below | `$3F` | Deadly, 127 damage |

`$30` is tested 8 pixels below the player's centre (`splash_at_feet`), and also stops the dust of a dash. `$31` is tested 8 pixels above it (`splash_on_head`). It splashes on entering and on leaving, and stops the dust of a wall slide.

## Original bugs

- `check_struggle` has `lda #$3B` where `lda $3B` was meant. The opposite direction always counts as pressed. `check_knocked_down_over` has `lda #$2B` for `lda $2B`, so the player always stands up. Nothing starts the state that uses them.
- `radar_spawn_blips` compares the stage number with `wram_rivals_beaten` and `wram_rivals_appeared`, which are flag bytes. It never uses the result.

## Leftovers

Nothing calls `force_scene_walk`, `force_new_power`, `force_flame_dash`, `force_flame_air_dash`, `player_set_flame_dash`, `player_start_fall`, `keep_sabre`, `spawn_bike_parts` or `player_freeze`.
