# Vehicles

One slot of `$50` bytes at `$0CC8` holds a ride armour (type 0) or a story actor (type 1). `update_vehicle` runs it before the player. The list of actor scenes is in `objects.md`.

# Ride armours

Code: `$03:93ED-$03:A821`, `update_ride_armour`.

| Kind | Name | Bit in `wram_ride_armours_and_chips` | Fire button | Jump and dash |
| --- | --- | --- | --- | --- |
| 0 | Chimera | `$01`, stage 1 | Punch, air punch, dash punch | Normal |
| 1 | Kangaroo | `$02`, stage 4 | The same. Hold for 60 frames, then let go, for the drill | Normal |
| 2 | Hawk | `$04`, stage 6 | Two missiles | Hold jump while falling to hover, up to 40 frames |
| 3 | Frog | `$08`, stage 3 | Two torpedoes | Hops, does not walk. Dash is a jump on land and a stroke in water |

The missiles and torpedoes share `RIDE_MISSILE_COUNT`, at most 6. The shots are in `weapons.md`.

## Fields

Offsets from `$0CC8`. The common object fields hold up to `$32`, except those in the table.

| Offset | Field | Use |
| --- | --- | --- |
| `$0B` | `RIDE_FLAGS` | See below. Also `wram_ride_armour_flags` |
| `$0C`, `$0D`, `$10` | `RIDE_DASH_TAP_TIMER`, `RIDE_DASH_TAP_SIDE`, `RIDE_DASH_TAP_STEP` | Two taps within 12 frames |
| `$26` | `RIDE_HURT_TIMER` | Blinks for 121 frames after a hit |
| `$27` | `RIDE_HEALTH` | Starts at `$20`. Also `wram_vehicle_health` |
| `$32` | `RIDE_BLINK_TIMER` | Blink when out of health |
| `$33` | `RIDE_FACING` | Side |
| `$34` | `RIDE_AIR_SPEED`, 2 bytes | X speed kept in the air |
| `$36`, `$3A` | `RIDE_PAD_HELD`, `RIDE_PAD_PRESSED`, 2 bytes each | Copies of the player's buttons |
| `$3C` | `RIDE_TARGET_X`, 2 bytes | Where a scene sends it |
| `$3E` | `RIDE_BLAST_STEP` | Step of the explosion |
| `$3F`, `$40` | `RIDE_KNOCKBACK_SPEED`, `RIDE_KNOCKBACK_STEP` | Push after a hit |
| `$41`, `$43`, `$45` | `RIDE_SAVED_X_SPEED`, `RIDE_SAVED_Y_SPEED`, `RIDE_SAVED_ACCEL`, 2 bytes each | Kept during the push |
| `$47` | `RIDE_BLINK_PERIOD` | Goes down from 30 when out of health |
| `$48` | `RIDE_FIRE_HOLD_TIMER` | Charge of the drill. For the Frog, strokes left |
| `$49` | `RIDE_FIRE_STATE` | State of the fire button |
| `$4A` | `RIDE_MOVE_TIMER` | Hover 40, shuffle 5, swim 16 frames |
| `$4B` | `RIDE_KIND` | Also `wram_ride_armour_kind` |
| `$4C` | `RIDE_MOVE_FLAGS` | See below. Also `wram_ride_armour_move_flags` |
| `$4D` | `RIDE_MISSILE_COUNT` | Also `wram_ride_armour_missile_count` |
| `$4E` | `RIDE_WATER_HURT_TIMER` | Damage in water |
| `$4F` | `RIDE_DASH_TIMER` | Also the time of the explosion |

| Bit | `RIDE_FLAGS` | `RIDE_MOVE_FLAGS` |
| --- | --- | --- |
| 0 | Throw the rider off | In water |
| 1 | Being pushed back | Already falling |
| 2 | Blown up | Hurt by water |
| 3 | The dash came from the button | |
| 4 | Dash asked for during the drill | From an air punch |
| 5 | | Hit this frame |
| 6 | Has a rider | Missile pose in the air |
| 7 | Out of health | Jumped out of a dash |

## Sub-states

`OBJ_SUB_STATE`:

| Value | Move | Value | Move |
| --- | --- | --- | --- |
| `$00` | Empty | `$18` | Fall, and the Hawk's hover |
| `$02` | Stand | `$1A` | Drill |
| `$04` | Walk | `$1C` | Fire missiles on the ground |
| `$06` | Punch | `$1E` | Frog shuffle, 5 frames |
| `$08` | Jump | `$20` | Frog hop |
| `$0A` | Land | `$22` | Frog jump |
| `$0C` | Air punch | `$24` | Frog swim |
| `$0E` | Dash | `$26` | Go to `RIDE_TARGET_X`, for scenes |
| `$10` | Dash end | `$28` | Stand, for scenes |
| `$12` | Dash punch | `$2A` | Delivered by a pad, with the player aboard |
| `$14` | Board | `$2C` | The first Chimera, in its pod |
| `$16` | Get out | `$2E` | A test: the pad moves the rider. Nothing was found that starts it |

| Move | Speed |
| --- | --- |
| Walk | `$0130`, Frog `$0040` |
| Jump | `$0553`; Frog hop and stroke `$0340` |
| Dash | `$0400` for 64 frames |
| Drill lunge | `$0600` for 48 frames |
| Gravity | `$40`; in water `$20` |

The Frog can stroke again within 16 frames of starting to sink, up to 5 times.

## Riding

- An empty armour takes the player on touch. It refuses Zero, a player without health or with `wram_player_contact_immune` set, and anyone during a swap, a scene or the end of a stage.
- The player goes to state `$2C`, and the health bar shows the armour's health.
- Up and jump together get out.
- A hit takes the full damage from `RIDE_HEALTH`. The push is at most 7.
- Without health it blinks faster and faster, breaks into 7 pieces and throws the rider upwards. Bit 2 of `wram_stage_flags` is set, and no pad gives an armour in that stage again.
- **Water.** All but the Frog lose 8 health on entering and 8 more every 64 frames, and cannot move. Four hits of 8 destroy it.
- An armour more than 128 pixels off the sides of the screen, or 96 above or below it, is removed.

## Pads (enemy `$2F`)

`update_ride_armour_pad`:

1. Needs the Chimera, bit 2 of `wram_stage_flags` clear, and X. The slot must be empty, or X must be riding.
2. X walks to the centre and a window opens.
3. Up and down go through the kinds X owns. Fire takes one, jump cancels.
4. The old armour goes, graphics set `$68` + kind is loaded, and after 120 frames the new one starts in sub-state `$2A`.
5. The pad works again after X has moved away.

The Chimera must be found first. `holding_pod_start` (enemy `$4C`) puts it in sub-state `$2C`, but only with param 0 and while X does not own it. When the pod breaks, `ride_armour_first_chimera_free` sets its bit. The other three are items, `update_ride_armour_item`.

# Story actors

Code: `$03:A822-$03:BB97`, `update_zero_scene`. The actor is Zero, or X while the player is Zero. This is not the Zero the player controls, who uses the player's slot.

`start_zero_scene` takes the scene in A and stores it in `OBJ_STATE`. Some callers fill in the slot themselves. The slot is shared, so a stage scene and a ride armour cannot be on screen together.

| Scene | Started by | What happens | Message |
| --- | --- | --- | --- |
| `$00` | `intro_shoot_from_ship` | Opening stage. Zero rides the ship X hangs from, leaps off, slashes, lands, beams out | `$30` |
| `$02` | `mac_scene_shoot_player` | Mac catches X. The player becomes Zero, with 28 health | `$31` |
| `$04` | `captive_x_make_x_actor` | X is freed. Actor and player change places, X's health is filled, Zero beams out | `$3B` |
| `$06` | `maoh_defeat_end` | End of the opening stage. Zero beams in, talks, and ends the stage | `$3C` |
| `$08` | `dr_cain_briefing_start` | The base, after Zero is lost. Zero lies wrecked | `$53` |
| `$0A` | `dr_cain_briefing_start` | The base, with all eight weapons. Not shown if Zero is lost | `$3D` |
| `$0C` | `rex_start_fight` | REX-2000. Zero goes to hold the ceiling for 1800 frames, or until the boss is gone. Skipped if Zero is lost | `$48`, `$49` |
| `$0E` | `mosquitus_defeat_crash_into_zero` | Mosquitus crashes into Zero, who is lost. X beams in and gets the sabre | `$4D` |
| `$10` | `sigma_stage_trigger_zero` | Last stage. Zero runs ahead and cuts the wall open with the sabre | `$4F` |
| `$12` | `sigma_virus_end_call_rescuer` | The end of Sigma. Zero strikes, or Doppler if Zero is lost. A white box fills the screen | `$00`, `$01` |
| `$14` | `ending_lab_load` | Zero stands beside X in the ending | |
| `$16` | `ending_cast_load` | Zero runs beside X in the cast | |

- Scenes `$14` and `$16` draw nothing if Zero is lost.
- Scene `$0E` is the only way to get the sabre in play. It sets bits 6 and 7 of `wram_progress_flags`, and X continues with `PLAYER_X_HEALTH`.
- Scene `$10` runs once. Bit 0 of `wram_stage_kept_flags` keeps it over deaths. Later only the wall is opened.
- Scene `$12` sets `wram_stage_end` to 1 and `wram_final_stage` to 5, which leads to the ending.

Fields of an actor: `$0C` partner object, `$1E` owner, `$3C` timer, `$43` animation after a message, `$44` and `$45` the tiles loaded last.

# Original bugs

- Nothing clears bit 2 of `RIDE_MOVE_FLAGS`. An armour that touched water cannot move again, even if the water goes.

# Leftovers

- `ride_armour_dash_punch_unused` is a copy of the dash punch with another animation. Nothing calls it.
- Nothing calls `ride_armour_check_forward_held`, `spawn_ride_armour_step_spark`, `x_freed_nothing` or `zero_splits_up_unused_reset`.
- `spawn_ride_armour_hawk_jet` does nothing for the other kinds, yet the Kangaroo's drill calls it.
