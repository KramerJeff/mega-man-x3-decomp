# Quirks

Odd things in the original code that work, or that show in play because of how the code is written. A C port must copy the result. Mistakes are in `bugs.md`.

## How routines hand back results

- Many routines return an answer in a flag, not in A. The slot finders give Z set for "found" and X as the slot. `check_struggle`, `check_player_near_x` and `check_far_off_screen` answer with Z or carry.
- The finders return with 16-bit X and Y, found or not. `find_shot_effect_slot`, `find_effect_slot` and the rest branch into the end of `find_enemy_slot`, where `sep #$22` sets an 8-bit A and Z in one go.
- `rep #$21` means "16-bit A and carry clear", and `sep #$31` "8-bit and carry set". A routine that adds straight after one of them has not forgotten its `clc`.
- `random` saves and restores the flags, so an `adc` after it uses the carry from before the call. In `acid_burst_spawn_bubbles` that is a cleared one.
- Two places use a carry left by someone else: `goliath_lobbed_shot_fly` and `volt_kurageil_start_right_hand`. See `bugs.md`.

## Reads past the end of a table

- `load_stage` looks up the item map with an index one byte on, in the next table.
- `set_state_speed` reads six bytes for each player state from `$06:B272`. The table ends at `$06:B326`, before state `$3C`. If state `$46` (`player_scene_wait`) starts in the air, it reads `$06:B344`: x speed `$0501` and y speed `$0078`, which belong to other tables. Seen in code, not in play.
- The six y speeds of the up dash (`$06:B346`) are followed by `spend_weapon_energy_data`. Its first entry is for the buster, which costs nothing, and doubles as the last speed.
- `$02:F819`, in the code of the ring (effect 1F), is written for an 8-bit A but is also reached with a 16-bit one. The CPU then reads the same bytes as other instructions and runs straight on into `launched_ring_remove`, so the ring goes at once. `$02:F81E` is the one logged address the source does not show as code.

## Memory with more than one use

- `$7F:CFFC` to `$7F:CFFF` belong to whoever is running. Worm Seeker-R keeps half its health, its loop counter `wram_worm_loop_tick` and its path there. The light capsule keeps its armour kind in `$CFFF` and its beam in `$CFFC` and `$CFFE`. They never meet.
- `wram_boss_vars` is the same for all bosses, mid-bosses and some stage parts. Each gives the bytes its own meaning.
- `wram_scene_vars` is shared by bosses and scenes. Bytes `+1` to `+3` are the state, sub state and step of the boss, which its shots read. `+4` is the weakness row to put back after a hit for most bosses; Dr. Doppler, Goliath and Godkarmachine use it for other things too.
- `$0D08` to `$0D0E`, the end of the vehicle slot, pass animations and flags between Kaiser Sigma and his arms.
- `wram_shot_buffers` holds the trails of rays and spiral shots, and also the target lists of the Parasitic Bomb and the torpedo.
- The same `$0000` to `$0002` are arguments, results and scratch for nearly every helper. Read them at once after a call.

## Routines that share code

About 850 branches and jumps go into the middle of another routine, to 570 places. In C each needs its own helper or a copy of the tail. The busiest are:

| Target | Places in other routines |
| --- | --- |
| `doppler_scene_spawn_ghost` | 14 |
| `ride_armour_pad_narrow_beam` | 14 |
| `message_task` | 10 |
| `step_anim_or_set` | 10 |
| `frost_shield_spawn_bubble` | 9 |

- The body of `take_shot_hits` that works out the damage is inside `armour_reduce_damage`, which also holds the damage to the vehicle.
- `rex_mouth_fire_start` has no return: it runs on into `rex_mouth_fire_run`, so the first frame does both.
- `charge_start` makes the charge glow by jumping into the end of `spawn_hurt_flash`.

## Shots and enemies

- `take_shot_hits` stops at the first shot of type `$0C` or `$15` (Gravity Well). Shots in later slots do not hit that enemy on that frame.
- Gravity Well is found only in the first shot slot, `$10D8` (`check_gravity_well_active`).
- Shot type `$12`, the quake, hits only an enemy whose `$2F` is 0, which means on the ground. Everything else about it is an ordinary hit.
- For shots `$0C` and `$15` the damage table holds a kind of pull, not damage. Bosses do their own damage.
- The hit pause goes by the weapon held now, not by the shot that hit.
- `buffalo_ice_beam_run` puts the beam's health back to `$20` each frame. The test for hits is there only so that shots stop.
- `find_enemy_shot_slot` sets the weakness row to 3. A type that does not set its own row keeps that, so Gravity Well can catch it.
- `init_object` fills several fields from a table by type, and sets the state to 2. `init_object_as` takes the type from A instead, for an object that wants the numbers of another.
- A param often changes in play: Vile and the Snow Rider set their own to become the next form. Victoroid's is set to 0 by his armour (shot 0E) when it breaks.

## The player and the ride armour

- An armour other than the Frog that touches deep water stops answering the controls for good: bit 2 of its `$4C` is cleared only by `ride_armour_start`. It loses 8 health at once and 8 more every 64 frames in the water, five times at most (`ride_armour_hurt_by_water`). The player can still get out.
- Being caught ends after enough button presses. Most holds count for 30 frames, test the count only at the end, and then start again from 0. Each object has its own copy: eight presses for most, six for Bit's ring, five of B for Blizzard Buffalo's charge.
- `start_zero_scene` marks the vehicle slot with `OBJ_ACTIVE` `$FF`. Bit 7 keeps an object running while its list is frozen.

## Tasks, frames and queues

- A task wakes with the data bank and direct page of the task that ran before it. Each sets its own after a wait.
- Task slot 6 ignores the length of its wait.
- An object can freeze its own list in the middle of a frame. In the shot, enemy shot, stage object and enemy lists the test comes after every slot, so the later slots stop on the same frame.
- NMI hangs the game on purpose when one of its queues for video memory has overflowed: over `$100` bytes in two of them, `$800` in the long one.
