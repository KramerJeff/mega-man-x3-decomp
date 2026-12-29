# Items and stage objects

The things to collect, and everything that belongs to a stage and is not a foe. They live in four lists: items (`$1518`), small objects (`$1D18`), effects (`$1818`) and enemies (`$0D18`). `objects.md` has the lists. Camera zones, checkpoints, section lines, action lines, palette zones and water are in `loading_and_maps.md`. Types and params are in hexadecimal, stages are numbered as in `enemies.md`.

"Not placed" means that no spawn list holds the type and no code was found that makes it.

## Things to collect

They pop up, fall, rest and are collected (`foo_pop_up`, `foo_fall`, `foo_rest`, `foo_collect`).

| Item | Routine | What it gives |
| --- | --- | --- |
| 01 | `update_weapon_energy_item` | 2 weapon energy, or 8 when the low seven bits of the param are 0 |
| 02 | `update_health_item` | Health, the same way |
| 03, 04 | `update_extra_life_item` | A life. Only 04 is placed |
| 05 | `update_sub_tank_item` | A sub tank. The param is its bit in `wram_armour` |
| 0B | `update_heart_tank_item` | 2 more in `wram_max_health`, up to `$20`. The param is its bit in `wram_heart_tanks` |
| 17 | `update_ride_armour_item` | A ride armour. The param is its bit in `wram_ride_armours_and_chips`: 2 Kangaroo (stage 4), 4 Hawk (6), 8 Frog (3). Chimera, bit 1, comes from the holding pod |

- An item that an enemy dropped lasts 240 frames once it lies on the ground and blinks in the last 60.
- Energy that the chosen weapon does not need goes to the others (`share_spare_weapon_energy`). A health item that X takes at full health puts 1 (small) or 2 (large) into a sub tank, each from `$80`, empty, to `$8E`, full. What is left over when an item fills him up is lost.
- Zero takes health, but not energy, heart tanks, sub tanks or lives. At full health he gets nothing from a health item.

### Light capsule (enemy 4D), armour piece (4E), hologram (5C)
The stage picks the gift. The spawn param is not used.

| Stage | Gives | Needs |
| --- | --- | --- |
| 7, 8, 5, 2 | head, arm, body, leg armour | |
| 1, 3, 6, 4 | head, arm, body, leg chip | the armour of that part |
| `$0A` | all four chips, the gold armour | see below |

- The capsule is gone when its gift is owned. Zero cannot use it.
- Only one chip can be had. The byte at `$7F:CFFF` is the answer: 0 gives, 1 armour part missing, 2 another chip owned. It is also the param of the hologram, which picks the extra message (`$45` or `$47`).
- Gold armour needs `wram_armour` and `wram_heart_tanks` at `$FF`, `wram_ride_armours_and_chips` at `$0F` (four ride armours, no chip), and full health when the capsule is spawned.
- `light_capsule_wait`, `light_capsule_hologram`, `light_capsule_wait_for_entry` and `light_capsule_upgrade` follow in that order. The upgrade locks the player, shows the armour piece, and plays a short recording of buttons.
- `update_armour_piece` gives the part when a flag in its animation says so.

### Item capsule (enemy 65)
`update_item_capsule`, in the rematch room of stage `$0C`. It sets bit 0 of `$1F5F`, which keeps the boss door shut, until all eight rematches are won. It holds 8 small and 2 large items. A hit drops one, then 120 frames must pass. It breaks when either count is 0.

| Hit by | Drops |
| --- | --- |
| Shots 0, 1, 6, `$0A` | out of 16: 3 small energy, 5 small health, 4 large energy, 4 large health |
| Shots 2, 4, 5 (sabre) | a life, and it breaks |
| anything else | a large item, health 12 in 16 |

## Doors and ways

### Doors (items 07, 11)
`update_door`; 07 and 11 use different blocks.

1. `door_wait` needs bit 0 of `$1F5F` clear and a player who is not hurt or held. Blinking after a hit is no hindrance.
2. It clears enemies and shots and freezes every object list.
3. `door_open` draws the door, `door_pass` walks the player through and moves the camera, `door_close` lets everything go.

Param bit 7 stops the music, bit 6 skips the opening picture. Type 11 with param `$0A` leaves enemies and shots frozen: the draining water lets them go.

`update_zero_call_line` (item 0A) stands on both sides of a boss door. Param 0, before it, opens the menu if the player is Zero, so that X comes back. Param 1, behind the corridor, allows calling Zero again.

`update_floor_hatch` (06, stages 1 and `$0D`) clears shots and enemies, opens, lets the player fall and closes.

`update_opening_door_pair` (08, stage 0) goes straight to its last state: at camera x `$1400` it sets `wram_scene_vars` to 1 and is gone. The rest of its states never run.

### Teleporters
They wait for the landing, shake the player, hide the player and send. The stage teleporter makes `update_teleporter_platform` (enemy shot 19), which is its solid base and roof; the boss teleporter has none.

- **Stage teleporter** (item 1A, `update_stage_teleporter`), stages 2, 5, 6 to 9 and back. It works for X only, with two to seven Mavericks beaten and the Vile bits of `wram_rivals_beaten` clear. On the way back the player is at checkpoint 1, or 0 in stage 5.
- **Boss teleporter** (0D, `update_boss_teleporter`), stage `$0C`, params 1 to 8. It is dead when its boss is beaten. It sets the checkpoint, puts the number of the room in `wram_stage_kept_flags`, and reloads the stage. `update_beaten_teleporter_blocks` (effect 40) draws the used ones.

| Param | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Boss | Hornet | Buffalo | Seahorse | Tiger | Catfish | Beetle | Rhino | Crawfish |
| Room | 4 | 5 | 7 | `$0B` | 8 | 6 | `$0A` | 9 |
| Checkpoint | 3 | 4 | 6 | 6 | 5 | 6 | 8 | 6 |

### Covers and gates

| Object | Stage | What |
| --- | --- | --- |
| Enemy 3B, `update_factory_entrance_cover` | 6 | Closes the way to the stage teleporter, unless two to seven weapons are owned and Vile is not beaten |
| Small object 21, `update_rival_gate` | `$0A` | Opens blocks when Bit and Byte are both destroyed |
| Enemy 2A, `update_vault_door` | 6 | `$10` health, shot open. It then walks the player to `$1560`, brightens to white, clears its blocks and moves the view on. The word "door" is likely, from its picture |
| Enemy 04, `update_stage_clear` | | One frame: marks the opening done, or sets `wram_final_stage` to 5 in stage `$0D`, or gives the weapon. Then ends the stage. Not placed |

## Lifts

| Enemy | Routine | Stage | How it works |
| --- | --- | --- | --- |
| 05, 19 | `update_carry_arm` | 1, 3 | Waits for the player to stand on it, rises, shakes for 40 frames and waits. Past the top of the screen it waits and comes up again from below. Bits 4 to 6 of the param pick the height |
| 24 | `update_updraft_fan` | 2 | Always at `$1138,$0390`. Lifts a player within `$20` in x by 6 pixels a frame. Can be destroyed, which clears its blocks |
| 25 | `update_collapsing_floor` | 3 | Makes a row of solid pieces (shot 10). The param is the number of pieces. The first falls when the player passes its middle, each other 48 frames after it is made |
| 26 | `update_lift_platform` | 1, 5 | Speed `$00F0`, for the player and a ride armour. Waits 144 frames at each end. Param bit 7 starts it at the top. Param `$84` moves only while the stage teleporter would work |
| 31 | `update_powered_lift` | 9 | Moves only when Triad Thunder is owned. Waits 96 frames with the player on it and rises `$033A`. Its helper (shot 16) drops debris in the shaft |
| 37 | `update_gravity_well_lift` | 5 | A block that rises only while Gravity Well holds it, up to `$C0`. Waits 60 frames at the top and sinks |

### Ride armours
- `update_ride_armour_pad` (enemy 2F) takes its place from a table by stage. It works for X with the first ride armour owned and `wram_stage_flags` bit 2 clear, which means that no armour was lost here. The player is centred, a window opens, up and down choose, Y confirms, B cancels. A light beam then makes the armour. The icons are `update_ride_choice_icon`.
- `update_holding_pod` (enemy 4C). Param 0, stage 1, holds an empty Chimera until it is broken, and is gone once that is owned. Param 1, stage 0, holds X. Its health is put back while Mac lives.
- `update_ride_armour_breakable_floor` (3A, stage 5) breaks when a ride armour stands on it: the middle at once, the sides 16 frames later.

## Walls and floors that break

- **Breakable walls** (enemies 12, 13, 1A, `update_breakable_wall`). Hitboxes over the wall, made by small object 0C, `update_breakable_wall_set`, one a frame while the camera is in range. Each has a 16-byte record in `breakable_wall_start_data` (`$06:BE51`): place, two hitboxes, block change, and a bit in `wram_stage_kept_flags`, so a broken wall stays open after a death. The first box uses the row of the enemy type, the second row `$0F`.
- **Quake wall** (3C, `update_quake_wall`, stage 6) and **hanging rock** (34, `update_hanging_rock`, stage 7). Only the quake of charged Triad Thunder, shot `$12`, breaks or drops them.
- **Electric barrier** (21, `update_electric_barrier`, stage 0). Waits for `wram_boss_vars+64`, which a spiked ball sets when it hits a wall.
- **Falling ceiling** (20, `update_falling_ceiling`, stage 0). When the player comes within `$48` of it from the left, or is already past it, it shakes for 16 frames and falls.
- **Falling bridge** (39, `update_falling_bridge`, stage 9). Three bridges of 8, 10 and 8 pieces, one gone every eight frames.
- **Box stack** (4B, `update_box_stack`, stage 1). Five boxes, or six with bit 0 of the param. The lowest takes the hits for all, with a hitbox as tall as the stack. A broken stack sets its bit in `wram_boss_vars+64`, and then single boxes keep falling in its place. Param `$80` only clears that byte. "Box" is likely, from the picture.

## Dangers

| Enemy | Routine | Stage | What |
| --- | --- | --- | --- |
| 2E | `update_rising_fire` | `$0D` | Param 0 is lava that comes up and stays at the bottom of the screen, param 1 a solid floor below it. Made by the lava escape |
| 33 | `update_rolling_boulder` | 7 | Waits for the player within `$70`, shakes loose and rolls, `$250` at most. Params 0 and 1 pick the side, 2 falls straight. Bit 7 is held by a Ganseki Carrier. Tile `$3F` crumbles it |
| 36 | `update_lowering_ceiling` | `$0A` | Eight places. Draws the ceiling 16 pixels lower every eight frames while the screen shakes. `wram_scene_vars+1` has a bit for each that is down |
| 38 | `update_sliding_wall_block` | `$0A` | Five blocks slide `$80` pixels out of the walls of a shaft, each `$80` higher and from the other side. They crush. Bit 0 of `wram_scene_vars` marks the shaft as filled |
| 41 | `update_sliding_block_reset` | `$0A` | When the player starts left of x `$0930` and the shaft is filled, draws its walls again and empties it, level by level from the top |
| 3D | `update_swivel_gun` | 5, `$0C` | Sweeps a laser sight and fires a beam when the player is in line. The low seven bits of the param pick range and length, bit 7 puts it on the floor. Its parts are effect 2D |
| 3E | `update_spiked_ceiling` | `$0A` | Made by Rex-2000. Param 0 is a machine with `$30` health, 1 to 3 the ceiling. It comes down 16 pixels every 300 frames. Breaking the machine stops it, and so does bit 1 of `$1F5F` |
| 3F | `update_molten_pour` | 7 | Drips six times, then pours and takes the player down with it. Rests 96 frames |
| 40 | `update_escape_countdown` | 9 | 50 seconds on layer 3. Param 0 ones, 1 tens. At 0 the player dies, unless bit 1 of `wram_scene_vars+10` is set |

Also:

- `update_water_current` (small object 0E, stage 4) pushes the player between x `$0BC0` and `$1100`. It fills y `$0440` to `$04C0`. Each of two broken walls takes away one half, and with both broken it stops.
- `update_lava_escape` (20, stage `$0D`) is made by the Sigma Virus. It raises the lava, then the camera to y `$0600`, and ends at player x `$0900`.
- `update_sweeping_searchlight` (item 09, stage 0) is a cone drawn by the Cx4. It swings `$60` to each side of angle 0. `wram_scene_vars+3` allows one at a time.

## Scenes

| Object | Stage | Scene |
| --- | --- | --- |
| Item 12, `update_doppler_scene` | `$0C` | Doppler (0), Bit (1), Byte (2) and Vile (3) talk. Two flickering copies meet at each arrival. Then `wram_stage_end` is `$FF` |
| Item 16, `update_captive_x` | 0 | X is held until Zero is near. Makes an X actor, Mac and the holding pod, and waits for the rescue |
| Effect 19, `update_dr_cain_briefing` | 0 | Dr. Cain speaks. The text differs when Zero is lost |
| Effect 30, `update_sigma_stage_trigger` | `$0D` | Param 2: Zero runs ahead and opens the way, unless he is lost. Param 4: makes the last Sigma Virus |
| Enemy 17, `update_opening_ship` | 0 | The carrier the player hangs from. Shots never destroy it. At camera x `$0A00` it falls and breaks |
| Enemy 14, `update_passing_carrier` | 0 | Carriers that cross the picture. Some fall with explosions |
| Enemy 07, `update_title_three` | title | The "3" of the logo. Param 0 stands still, 1 flies in and flashes |
| Enemy 10, `update_weapon_get_picture` | weapon get | The turning weapon on layer 3 |
| Enemy 69, `update_boss_intro_piece` | boss card | Pieces of the card. Params 0 to 2 fall, 3 and 4 come from the sides, 5 to 8 fly to the corners |

Enemy 02, `update_animated_tiles`, changes stage tiles and allows only one of itself. Enemy 01, `update_hold_player_while_loading`, holds the player while a load runs, then lets go. It is not placed.

## Backdrops

| Small object | Routine | Stage | What |
| --- | --- | --- | --- |
| 03 | `update_snow` | 2 | Snow on layer 3 |
| 05 | `update_drifting_sky` | 3 | Sky, half a pixel a frame, from player x `$0A00` |
| 09 | `update_cave_shade` | 2 | A dark layer over the caves. It scrolls with the camera once Volt Catfish is beaten, and stands still before |
| 0D | `update_alarm_light` | 0 | Pulsing light in Mac's room |
| 10 | `update_maoh_backdrop` | 0 | The city behind Maoh. At player x `$1A10` it fades to black, swaps the back layer, and sets `wram_boss_vars+80` to start the fight |
| 1E | `update_drifting_clouds` | 3 | Clouds, two pixels right a frame |

Snow and cave shade share one pattern: wait for the camera to enter a box, load tiles in parts, darken, show and fade in, run, fade out and put things back. Drifting clouds do the same without the darkening. `update_opening_clouds` (effect 12, stage 0) also moves the left camera limit on, 2 a frame up to `$0A00`.

## Effects

Nearly all effects are made by another object and keep its slot in `$0C`, `$1A`, `$1B`, `$1C` or `$1E`. The ones that many objects share:

| Type | Routine | Use |
| --- | --- | --- |
| 02 | `update_explosion` | Explosion. The param is the animation |
| 07 | `update_gravity_well_debris` | Debris that Gravity Well turned into this type. The old type is kept in `$10` |
| 0C | `update_water_splash` | Splash, drip, breath, bubbles, by param bits |
| 10 | `update_particle` | Particle. The param picks tiles, sprite set, animation and layer; the sub state one of 17 movements. Enemy 66 is the same routine |
| 14 | `update_blinking_debris` | Blinks for 48 frames |
| 15 | `update_shaking_chunk` | Shakes, then falls |
| 16 | `update_static_part` | Still picture until the owner's `$3B` is 2 |
| 1E | `update_detachable_part` | Flies off when the owner's `$3E` is 1 |
| 2A | `update_message_window` | Message window. Bits 2 and 3 of `$1F5F` keep it open between messages |
| 2B | `update_debris` | Debris |
| 2F | `update_acid_splash` | Splash of Press Disposer's acid |
| 1A | `update_godkarmachine_jet` | Three parts below Godkarmachine, likely the jets he flies up on |

## Not placed

Leftovers, mostly from X2: items 03, 0C, 0E, 0F, 10, 13 to 15, 18 and 19; effects 03, 08, 1B, 28 and 3A to 3F; small objects 01 (`update_side_window`), 02 (`update_wall_opener`), 06, 07, 0A (empty), 0F, 11 to 14, 16, 19, 1C, 1D and 1F.
