# Object types

One table per object list. How slots, states and lists work is in `objects.md`.

## How the numbers work

- **Type** (`OBJ_TYPE`, `$0A`) is the index into the jump table of the list, in bank 0. The same number means something else in each list. The table holds small routines that call the real one; the tables below name the real one.
- **Param** (`OBJ_PARAM`, `$0B`) comes from the spawn list or from the object that made this one. Each routine reads it in its own way.
- `OBJ_STATE` (`$01`), `OBJ_SUB_STATE` (`$02`) and `OBJ_STEP` (`$03`) are byte offsets into tables of words, so they go up by 2. The same is true of a param or private byte that picks a routine.
- A spawn record's first byte picks the list in its low bits: 0 stage objects, 1 effects, 2 small objects, 3 enemies. No stage list can make shots, shot effects or enemy shots.

"Stages and params placed" is read from the spawn lists: `5: 00 B0` means stage 5 places it with params `$00` and `$B0`. No params are given when all are 0, or when there are too many to list. An empty cell means only other code makes the object, if anything does. Types and params are hexadecimal, stages are decimal.

Stages: 0 opening, 1 Blast Hornet, 2 Blizzard Buffalo, 3 Gravity Beetle, 4 Toxic Seahorse, 5 Volt Catfish, 6 Crush Crawfish, 7 Tunnel Rhino, 8 Neon Tiger, 9 Vile's factory, 10 to 13 Doppler's lab (12 the rematches, 13 Sigma), 14 the second lab stage before Vile is beaten.

"Nothing found makes it" means that no spawn list holds the type and no code was found that stores it. "Likely" marks a name or use the code does not prove.

## Stage objects

List at `$1518`, 16 slots. Table `run_item_type_jumps`.

| Type | Routine | Stages and params placed | What it is | Param |
| --- | --- | --- | --- | --- |
| `00` | `item_type_00_nothing` | | Empty routine | |
| `01` | `update_weapon_energy_item` | 3, 5, 6, 7, 9, 10: `80` | Weapon energy | Low seven bits: 0 gives 8 units, else 2. Bit 7: placed by the stage, so it stays and comes back. Without it the item goes after 240 frames |
| `02` | `update_health_item` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 12: `80` | Health | As type 01 |
| `03` | `update_extra_life_item` | | Extra life. Nothing found makes this type | |
| `04` | `update_extra_life_item` | 3, 6, 9: `80` | Extra life | As type 01 |
| `05` | `update_sub_tank_item` | 2: `10`; 5: `20`; 7: `40`; 8: `80` | Sub tank | Its bit in `wram_armour` |
| `06` | `update_floor_hatch` | 1: `00`; 13: `82` | Hatch in the floor: clears shots and enemies, opens, lets the player fall, closes | Bit 7 picks the last sound |
| `07` | `update_door` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14 | Boss door | `$80` stops the music, `$40` skips the opening picture, low five bits `$11` draw nothing |
| `08` | `update_opening_door_pair` | 0 | Two linked doors. Only the start and the last state run, see `bugs.md` | |
| `09` | `update_sweeping_searchlight` | 0 | Yellow light cone that swings | |
| `0A` | `update_zero_call_line` | 1, 2, 3, 4, 5, 6, 7, 8, 10, 11, 14: `00 01` | Line beside boss doors that controls calling Zero | 0 before the door: opens the menu while Zero is played, so X comes back. 1 after the corridor: allows the call again |
| `0B` | `update_heart_tank_item` | 1: `01`; 2: `02`; 3: `04`; 4: `08`; 5: `10`; 6: `20`; 7: `40`; 8: `80` | Heart tank | Its bit |
| `0C` | `update_boss_teleporter` | | Rematch teleporter. Nothing found makes this type | |
| `0D` | `update_boss_teleporter` | 12: `01 02 03 04 05 06 07 08` | Rematch teleporter | 1 to 8, the boss. Does nothing once its bit in `wram_rematches_won` is set |
| `0E` | `update_stepped_door` | | Door in block steps, as in X2. Nothing found makes it | |
| `0F` | `update_stepped_door` | | Door in block steps, as in X2. Nothing found makes it | |
| `10` | `update_door` | | Boss door. Nothing found makes this type | |
| `11` | `update_door` | 1: `00 01`; 2: `02`; 3: `03`; 4: `08 09 0A 0F`; 5: `04`; 6: `05 06`; 7: `07 0D 0E`; 8: `0B 0C` | Boss door, second set of blocks | As type 07. `$0A` leaves enemies and shots frozen until the water drain (small object 08) is done |
| `12` | `update_doppler_scene` | 12 | Scene of Doppler, Bit, Byte and Vile | 0 Doppler, 1 Bit, 2 Byte, 3 Vile. The first makes the rest |
| `13` | `update_captive_x` | | X held by a machine. Nothing found makes this type | |
| `14` | `update_captive_x` | | X held by a machine. Nothing found makes this type | |
| `15` | `update_captive_x` | | X held by a machine. Nothing found makes this type | |
| `16` | `update_captive_x` | 0 | X held by a machine until Zero arrives. Makes Mac (enemy 62) and the machine (enemy 4C) | |
| `17` | `update_ride_armour_item` | 3: `08`; 4: `02`; 6: `04` | Ride armour | Its bit in `wram_ride_armours_and_chips`: 2 Kangaroo, 4 Hawk, 8 Frog |
| `18` | `update_stage_teleporter` | | Teleporter to Vile's factory. Nothing found makes this type | |
| `19` | `update_stage_teleporter` | | Teleporter to Vile's factory. Nothing found makes this type | |
| `1A` | `update_stage_teleporter` | 2, 5, 6: `00`; 9: `01` | Teleporter to Vile's factory and back. Needs two to seven Mavericks beaten, and X | 0 goes there, 1 goes back |

## Effects

List at `$1818`, 40 slots. Table `update_effects_jumps`. Other objects make most of them. The owner is in `$0C`, `$1A`, `$1C` or `$1E`.

| Type | Routine | Stages and params placed | What it is | Param |
| --- | --- | --- | --- | --- |
| `00` | `effect_type_00_nothing` | | Empty routine | |
| `01` | `update_blady_dust` | | Dust under Blady while it runs | |
| `02` | `update_explosion` | | Explosion | The animation |
| `03` | `update_parallax_split` | | Splits a background into bands by HDMA. Nothing found makes it | |
| `04` | `update_cargo_flyer_part` | | Part of the cargo flyer (enemy 0A) | |
| `05` | `update_helit_propeller` | | Helit's propeller | |
| `06` | `update_doppler_effect` | | Dr. Doppler's effects | 0 thrown coat, 2 shield, 4 charge glow |
| `07` | `update_gravity_well_debris` | | Debris pulled in by Gravity Well. Loose debris is turned into this type; the old type is kept in `$10` | |
| `08` | `update_falling_part` | | Follows an owner, then falls. Nothing found makes it | |
| `09` | `update_hit_spark` | | Hit spark | |
| `0A` | `update_ready_text` | | READY | |
| `0B` | `update_player_state_flash` | | Flash on the player, in player states `$0E`, `$14`, `$54` and `$68` | Picks the state |
| `0C` | `update_water_splash` | | Splash, drip, breath or bubbles | Bits pick which |
| `0D` | `update_catfish_lightning` | | Volt Catfish's lightning | |
| `0E` | `update_death_orb` | | Orbs when the player dies | |
| `0F` | `update_shot_side_orb` | | Trail of orbs beside shots 1C, 1F and 20 | |
| `10` | `update_particle` | | General particle: 4 bytes of data pick tiles, sprite set, animation and layer, the sub state one of 17 movements | Row of `update_particle_data` |
| `11` | `update_ride_choice_icon` | | Pictures of the ride armour choice | 0 to 3 the armours, 4 the cursor |
| `12` | `update_opening_clouds` | 0 | Night clouds on layer 3. Also pushes the left limit of the camera on | |
| `13` | `update_opening_ship_part` | | Part of the opening ship (enemy 17) | |
| `14` | `update_blinking_debris` | | Debris that blinks for 48 frames | |
| `15` | `update_shaking_chunk` | | Chunk that shakes, then falls (enemies 29 and 3F) | |
| `16` | `update_static_part` | | Still picture that stays until the owner's `$3B` is 2 | |
| `17` | `update_bubble` | | Bubble | |
| `18` | `update_wading_ripple` | | Ripple at the water line | |
| `19` | `update_dr_cain_briefing` | 0 | Dr. Cain's briefing | |
| `1A` | `update_godkarmachine_jet` | | One of three jets under Godkarmachine (enemy 5D) | |
| `1B` | `update_buffalo_effect` | | Blizzard Buffalo's effects. Nothing found makes this type | |
| `1C` | `update_buffalo_effect` | | Blizzard Buffalo's effects | 0 overlay, 2 tip of his beam, 4 ice block that holds the player |
| `1D` | `update_hornet_wings` | | Blast Hornet's wings, in the fight and on the boss card | |
| `1E` | `update_detachable_part` | | Part that flies off when the owner's `$3E` is 1. Tombort's wings are two of them | |
| `1F` | `update_launched_ring` | | Ring sent up by the fan (enemy 24) | |
| `20` | `update_tossed_debris` | | Debris thrown by shot 07 and by Hell Crusher | |
| `21` | `update_drifting_puff` | | Drifting puff | |
| `22` | `update_goliath_overlay` | | Drawn over Vile's Goliath armour | |
| `23` | `update_black_hole` | | Gravity Beetle's black hole | 0 the hole, 2 stars, 4 dust |
| `24` | `update_hamma_hamma_chain_link` | | Chain link of Hamma Hamma's ball (enemy shot 15) | |
| `25` | `update_stage_select_marker` | | Eight markers of the stage select | |
| `26` | `update_mosquitus_rotor` | | Mosquitus' rotor | |
| `27` | `update_caterkiller_part` | | Part of Caterkiller (enemy 0B) | |
| `28` | `update_rex_part` | | Part of Rex-2000. Nothing found makes this type | |
| `29` | `update_rex_part` | | Part of Rex-2000 (enemy 51) | |
| `2A` | `update_message_window` | | Message window | |
| `2B` | `update_debris` | | Debris | Animation. Bit 7: the maker sets the speeds |
| `2C` | `update_ride_armour_effect` | | One-shot effect on a ride armour | Picks the picture: 0, or 4 for the jet |
| `2D` | `update_swivel_gun_part` | | Parts of the swivel gun (enemy 3D). The step picks: 0 the sight, 2 a piece of the beam, 4 the end of the beam | As the gun |
| `2E` | `update_weaving_spark` | | Sparks round Goliath's beam (enemy shot 2E) | |
| `2F` | `update_acid_splash` | | Splash of Press Disposer's acid (enemy shot 1B) | |
| `30` | `update_sigma_stage_trigger` | 13: `02 04` | Starts the scenes of stage 13 | 0 and 2 Zero runs ahead, unless he is lost. 4 makes the Sigma Virus (enemy 64). 0 is not placed |
| `31` | `update_rising_puff` | | Rising puff | |
| `32` | `update_spiral_shot_orb` | | Orbs that circle a spiral shot (shot 1D) | |
| `33` | `update_palette_zone` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Loads a palette when the camera is in a box | The box, 8 bytes in the table |
| `34` | `update_big_shot_trail` | | Trail of the big charged shot (shot 03) and of the cross shot (1F, 20) | |
| `35` | `update_drill_arm_segment` | | Segment of Hell Crusher's drill arm (enemy shot 2F) | |
| `36` | `update_shot_debris` | | Debris that goes when shots are cleared | As type 2B |
| `37` | `update_shot_debris` | | Debris that goes when shots are cleared | As type 2B |
| `38` | `update_kaiser_sigma_mouth` | | Kaiser Sigma's mouth while he talks | |
| `39` | `update_capsule_spark` | | Spark of the light capsule | |
| `3A` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `3B` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `3C` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `3D` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `3E` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `3F` | `update_beaten_teleporter_blocks` | | Draws beaten rematch teleporters as used. Nothing found makes this type | |
| `40` | `update_beaten_teleporter_blocks` | 12 | Draws beaten rematch teleporters as used | |
| `41` | `effect_type_41_nothing` | | Empty routine. `update_opening_portrait` still makes type 43 and `update_unused_flyby` type 44, but nothing calls them | |
| `42` | `effect_type_41_nothing` | | Empty routine. `update_opening_portrait` still makes type 43 and `update_unused_flyby` type 44, but nothing calls them | |
| `43` | `effect_type_41_nothing` | | Empty routine. `update_opening_portrait` still makes type 43 and `update_unused_flyby` type 44, but nothing calls them | |
| `44` | `effect_type_41_nothing` | | Empty routine. `update_opening_portrait` still makes type 43 and `update_unused_flyby` type 44, but nothing calls them | |
| `45` | `effect_type_41_nothing` | | Empty routine. `update_opening_portrait` still makes type 43 and `update_unused_flyby` type 44, but nothing calls them | |

## Small objects

List at `$1D18`, 16 slots. Table `update_small_objects_jumps`. They are not drawn as sprites.

| Type | Routine | Stages and params placed | What it is | Param |
| --- | --- | --- | --- | --- |
| `00` | `update_camera_zone` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14 | Camera limits | The zone |
| `01` | `update_side_window` | | Hides one side of the picture with a window, by camera x. Nothing found makes it | |
| `02` | `update_wall_opener` | | Opens a wall. Nothing found makes it | |
| `03` | `update_snow` | 2 | Snow on layer 3 | |
| `04` | `update_action_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14 | Runs a routine when the player crosses a line. Mostly offsets of the back layer | The line, one of 45 |
| `05` | `update_drifting_sky` | 3: `00 01` | Sky that drifts half a pixel a frame, once the player is past x `$0A00` | |
| `06` | `update_layer_3_parallax` | | Layer 3 in bands. Nothing found makes it | |
| `07` | `update_water_box` | | Water. Nothing found makes this type | |
| `08` | `update_water_box` | 4: `00 80`; 10: `03`; 11: `01 02` | Water | The box. `$80` only tints, 0 also drains |
| `09` | `update_cave_shade` | 2 | Dark layer over the caves | |
| `0A` | `small_object_type_0a_nothing` | | Empty routine | |
| `0B` | `update_checkpoint_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 11, 12, 14: `01 02`; 9: `01`; 10: `01 02 03` | Checkpoint line | Bits 0 to 5 the checkpoint, bit 6 compares y, bit 7 the side that counts. Leaves if a later one is held |
| `0C` | `update_breakable_wall_set` | 1: `00`; 2: `01`; 3: `05`; 4: `03`; 6: `06 07`; 8: `04` | Makes a set of breakable walls while the camera is in range | The set |
| `0D` | `update_alarm_light` | 0 | Pulsing light in Mac's room | |
| `0E` | `update_water_current` | 4 | Current that pushes the player | |
| `0F` | `update_maoh_backdrop` | | City behind the Maoh fight. Nothing found makes this type | |
| `10` | `update_maoh_backdrop` | 0 | City behind the Maoh fight | |
| `11` | `update_graphics_line` | | Loads graphics at player x `$15F0`. Nothing found makes it | |
| `12` | `update_graphics_line` | | Loads graphics at player x `$15F0`. Nothing found makes it | |
| `13` | `update_stage_end_line` | | Ends the stage at a line. Needs Neon Tiger's weapon. Nothing found makes it | |
| `14` | `update_section_line` | | As type 15. Nothing found makes this type | As type 15 |
| `15` | `update_section_line` | 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 14 | Section line: loads sprites. 15 compares x, 18 compares y | Low half the section on the left or top, high half the other |
| `16` | `update_section_line` | | Section line: loads tiles, 16 by x, 19 by y. Nothing found makes this type | As type 15 |
| `17` | `update_section_line` | 0: `01 34 45 67`; 1: `01 12 23 34 45 56 67`; 2: `23`; 3: `01 23 45`; 4: `01 23`; 5: `01 12`; 6: `12 23 34`; 7: `01 14 23 31`; 8: `12`; 10: `01 12 13`; 11: `01`; 12: `02` | Section line: loads palettes, 17 by x, 1A by y | As type 15 |
| `18` | `update_section_line` | 0: `12 43`; 2: `01 54`; 3: `20 55 B9`; 4: `01`; 5: `20 42 68 9A`; 6: `99`; 7: `21 32`; 9: `10 54`; 10: `21 56 79`; 11, 14: `12`; 13: `10 21 42` | Section line: loads sprites. 15 compares x, 18 compares y | Low half the section on the left or top, high half the other |
| `19` | `update_section_line` | | Section line: loads tiles, 16 by x, 19 by y. Nothing found makes this type | As type 15 |
| `1A` | `update_section_line` | 0: `12 23 65`; 2: `01 21`; 3: `21 43`; 4: `12 43 45`; 6: `01 23`; 7: `21`; 8: `01`; 13: `10` | Section line: loads palettes, 17 by x, 1A by y | As type 15 |
| `1B` | `update_map_part_writer` | | Writes a part of the map once and goes. Only `spawn_map_part_writer` makes it, and nothing calls that | Bit 7: blocks at a fixed place, else at the object. The number of the blocks is in `$0C` |
| `1C` | `update_section_line` | | Section line: sets a number nothing reads. Nothing found makes this type | As type 15 |
| `1D` | `update_section_line` | | Section line: sets a number nothing reads. Nothing found makes this type | As type 15 |
| `1E` | `update_drifting_clouds` | 3 | Clouds that move 2 pixels right a frame | |
| `1F` | `update_back_layer_offset` | | Moves the back layer. Nothing found makes it | |
| `20` | `update_lava_escape` | | Rising lava after Kaiser Sigma. Made by enemy 60 | |
| `21` | `update_rival_gate` | 10 | Opens blocks once Bit and Byte are both destroyed | |
| `22` | `small_object_type_22_nothing` | | Empty routine | |

## Shots

List at `$10D8`, 9 slots. Table `run_shot_type_jumps`. `choose_shot` picks the buster and weapon types.

| Type | Routine | What it is | Param |
| --- | --- | --- | --- |
| `00` | `update_small_shot` | Buster, no charge | 0 X, 2 Zero |
| `01` | `update_charged_shot` | Buster, first charge | 0 X, 2 Zero |
| `02` | `update_sabre_slash` | The sabre in the hand | 0 X, 2 Zero, `$82` Zero as a scene actor |
| `03` | `update_big_charged_shot` | Buster, strong shot | 0 X, 2 Zero |
| `04` | `update_sabre_wave` | Wave thrown by the sabre | |
| `05` | `update_sabre_wave` | The same wave after a hit, cutting the enemy four times | |
| `06` | `update_dash_shot` | Buster, no charge, from a dash | |
| `07` | `update_acid_burst` | Acid Burst | |
| `08` | `update_parasitic_bomb` | Parasitic Bomb | |
| `09` | `update_triad_thunder` | Triad Thunder: the three pods | |
| `0A` | `update_spinning_blade` | Spinning Blade: two blades | |
| `0B` | `update_ray_splasher` | Ray Splasher: the muzzle, which makes rays | |
| `0C` | `update_gravity_well` | Gravity Well | |
| `0D` | `update_frost_shield` | Frost Shield | |
| `0E` | `update_tornado_fang` | Tornado Fang | |
| `0F` | `update_ground_thunder` | Spark of charged Triad Thunder that runs along floor and walls | |
| `10` | `update_charged_acid_burst` | Charged Acid Burst | |
| `11` | `update_charged_parasitic_bomb` | Charged Parasitic Bomb | 0 to 3 a sight. Bit 7 a homing bomb |
| `12` | `update_charged_triad_thunder` | Charged Triad Thunder: the quake, hits everything on the ground | |
| `13` | `update_charged_spinning_blade` | Charged Spinning Blade | 0 the blade, 1 the grip at the muzzle, 2 the cord. 1 and 2 hit nothing |
| `14` | `update_charged_ray_splasher` | Charged Ray Splasher | |
| `15` | `update_charged_gravity_well` | Charged Gravity Well | |
| `16` | `update_charged_frost_shield` | Charged Frost Shield on the arm, or the raft in water | |
| `17` | `update_charged_tornado_fang` | Charged Tornado Fang, held on the arm | |
| `18` | `update_acid_drop` | Drop splashed by Acid Burst | |
| `19` | `update_ride_armour_punch_hit` | Ride armour punch | |
| `1A` | `update_ride_armour_punch_hit` | Ride armour punch, when bit 3 of the armour's animation flags is set | |
| `1B` | `update_triad_bolt` | Triad Thunder's lightning | 0 to 2 a side of the triangle, `$10` to `$12` a bolt shot outwards |
| `1C` | `update_splash_ray` | One ray of Ray Splasher | Bit 7: from the charged weapon |
| `1D` | `update_spiral_shot` | X's first strong shot with the buster upgrade | 0 the main shot, 1 to 3 the small ones that wind round it |
| `1E` | `update_latched_bomb` | Parasitic Bomb holding an enemy | |
| `1F` | `update_cross_shot` | Middle of the cross shot | |
| `20` | `update_cross_shot` | Outer part of the cross shot | 1 to 4 |
| `21` | `update_charged_frost_shield` | Charged Frost Shield after it leaves the arm | `$80` |
| `22` | `update_drill_arm` | Drill of the Kangaroo ride armour | 0 the drill, 1 the shaft, which hits nothing |
| `23` | `update_hawk_missile` | Missile of the Hawk ride armour | |
| `24` | `update_frog_torpedo` | Torpedo of the Frog ride armour | |
| `25` | `shot_type_25_nothing` | Empty routine. The damage table still has a column for it | |

## Shot effects

List at `$0B48`, 12 slots. Table `run_shot_effect_type_jumps`. Only four places make one: `spawn_hurt_flash` (from its `.skip_2`, type 01), `latched_bomb_start` (03), `try_start_body_armour_field` (04) and `spawn_heal_glow` (07).

| Type | Routine | What it is | Param |
| --- | --- | --- | --- |
| `00` | `update_giga_crush_particle` | Particle like that of X2's Giga Crush. Nothing found makes it | |
| `01` | `update_charge_glow` | Charge glow. Follows the player while the button is held; the second picture set needs the arm part, or Zero | |
| `02` | `update_parasitic_bomb_marker` | Marker over an enemy. Nothing found makes this type | As type 03 |
| `03` | `update_parasitic_bomb_marker` | Marker over the enemy a Parasitic Bomb (shot 1E) holds. The enemy is in `$0C` | 2, 4 or 6, the way the bomb moves the enemy |
| `04` | `update_body_armour_field` | Field of the body armour. Opens, lasts at most 300 frames, drawn one frame in three. Clears bits 4 to 7 of `wram_player_flags` at the end | |
| `05` | `update_player_aura` | Aura on the player, sprite set `$63` + param. Nothing found makes this type | As type 07 |
| `06` | `update_player_aura` | Aura on the player, sprite set `$63` + param. Nothing found makes this type | As type 07 |
| `07` | `update_player_aura` | Aura on the player. Goes with X's death or a change to Zero | 0 Hyper Charge, stays while bit 2 of `wram_player_shot_control` is set. 1 healing, plays once |
| `08` | `update_particle` | The general particle, effect 10. Nothing found makes this type | |
| `09` | `update_particle` | The general particle, effect 10. Nothing found makes this type | |
| `0A` | `update_particle` | The general particle, effect 10. Nothing found makes this type | |

## Enemy shots

List at `$1318`, 8 slots. Table `run_enemy_shot_type_jumps`. Some types keep the kind not in the param but in a private byte; the text says which.

| Type | Routine | What it is | Param |
| --- | --- | --- | --- |
| `00` | `update_snow_rider_shot` | Snow Rider's shots. Nothing found makes this type | As type 01 |
| `01` | `update_snow_rider_shot` | Snow Rider's shots | 0 ice ball that freezes the player, 2 snow blast along the ground |
| `02` | `update_notor_banger_ball` | Notor Banger's ball | |
| `03` | `update_spycopter_ring` | Ring round Spycopter | |
| `04` | `update_spycopter_jet` | Spycopter's flame | 0 and 1 short, `$80` and `$81` lasting |
| `05` | `update_caterkiller_spike` | Caterkiller's spike: out, stop, back | 0 or 1, the side |
| `06` | `update_wall_cancer_ball` | Wall Cancer's ball | 0 single, bounces. 2 held and charged. 4 joined, slides along the wall |
| `07` | `update_drill_waying_shot` | Drill Waying's shots | 0 drill, 2 bomb |
| `08` | `update_helit_missile` | Helit's missile | `$80` drops to the player's height first |
| `09` | `update_crablaster_shot` | Crablaster's shots | 0 ball, 1 barrier |
| `0A` | `update_meta_capsule_shot` | Meta Capsule's ball. Splits in two and runs along the walls | |
| `0B` | `update_head_gunner_shot` | Head Gunner's shots | 0 missile, 1 shell |
| `0C` | `update_cargo_flyer_cargo` | Cargo flyer's load. Solid | |
| `0D` | `update_wild_tank_mine` | Wild Tank's mine | 1 to 3, how far it is thrown |
| `0E` | `update_victoroid_shot` | Victoroid's shots | 0 bomb, 2 fist, 4 armour that takes its hits |
| `0F` | `update_tombort_shot` | Tombort's shots. The sub state picks: 0 bullet, 2 a wing nothing makes, 4 falling scrap | Direction of the bullet, or number of the scrap |
| `10` | `update_collapsing_floor_piece` | Solid piece of the collapsing floor (enemy 25) | Its number |
| `11` | `update_worm_seeker_claw` | Worm Seeker-R's claw | 0 or 1 |
| `12` | `update_walk_blaster_shot` | Walk Blaster's shot | |
| `13` | `update_de_voux_shell` | De Voux's shell. The step picks: 0 whole shell, 2 one piece of a new one | The piece |
| `14` | `update_drimole_part` | Drimole-W | 0 body, 2 drill, 4 pillar |
| `15` | `update_hamma_hamma_ball` | Hamma Hamma's spiked ball on a chain | 0 or 1, which ball |
| `16` | `update_powered_lift_debris` | Debris in the powered lift's shaft (enemy 31) | 0 the maker, not drawn. 1 a piece |
| `17` | `update_hanging_rock_falling` | The falling part of the hanging rock (enemy 34) | From the rock |
| `18` | `update_ganseki_carrier_shot` | Ganseki Carrier's shots | 0 missile, 1 the claw that holds the cargo |
| `19` | `update_teleporter_platform` | Solid base and roof of the stage teleporter. Not drawn | |
| `1A` | `update_volt_kurageil_shot` | Volt Kurageil's shots | 0 homing, 2 circling, 4 flying hand |
| `1B` | `update_press_disposer_shot` | Press Disposer's shots | 0 acid glob, 2 junk (block or gun), 4 acid flood, 6 bullet of the junk gun |
| `1C` | `update_mac_shot` | Mac's shots | 0 big, 1 rapid, `$80` the one that catches X |
| `1D` | `update_godkarmachine_shot` | Godkarmachine O Inary's shots | 0 cannon shot, 2 homing pair, 4 the cannon itself |
| `1E` | `update_doppler_shot` | Dr. Doppler's shots | 0 energy ball, 2 barrier of the charge |
| `1F` | `update_byte_shot` | Byte's shots | 0 magnet mine, 2 carries the player to the ceiling, 4 to the wall |
| `20` | `update_buffalo_ice_shot` | Blizzard Buffalo's ice. `$36` picks: 0 lobbed ball, 2 beam | |
| `21` | `update_hornet_shot` | Blast Hornet's shots. `$37` picks: 0 sticky bomb, 2 baby hornet, 4 sight | |
| `22` | `update_beetle_shot` | Gravity Beetle's shots | 0 throws the player at the ceiling, 2 gravity ball, 4 black hole |
| `23` | `update_seahorse_acid` | Toxic Seahorse's acid | 0 ball, 2 drop, 4 hopping blob. 6 is the same code as 0 and nothing found makes it |
| `24` | `update_crawfish_shot` | Crush Crawfish's shots. `$37` picks: 0 claw, 2 crawler, 4 ends at once (never made), 6 shove of the back dash | |
| `25` | `update_tiger_shot` | Neon Tiger's shots. `$3C` picks: 0 ray, 2 hitbox of the claws | Ray: direction times 2. Claws: 0 ground, 1 air |
| `26` | `update_rhino_drill` | Tunnel Rhino's shots. `$3C` picks: 0 big drill, 2 carries the tossed player, 4 small drill | Big drill: 1 to 3, height and wait |
| `27` | `update_catfish_shot` | Volt Catfish's shots | 0 running spark, 2 and 4 net balls, 6 shock pair, 8 thrown spark, `$0A` guard at his side |
| `28` | `update_mosquitus_shot` | Mosquitus' shots. `$37` picks: 0 spiked ball, 2 low spout, 4 tall spout, 6 sticky spout, 8 sticky drop | |
| `29` | `update_rex_shot` | Rex-2000's shots. `$3A` picks: 0 mouth fire, 2 homing missile | |
| `2A` | `update_bit_shot` | Bit's shots. `$37` picks: 0 ring that grabs, 2 sword, 4 homing ring | |
| `2B` | `update_vile_shot` | Vile's shots | 0 punch of his ride armour, 2 flame bomb, 4 aimed shot, 6 capture shot |
| `2C` | `update_sigma_shot` | Sigma's and Kaiser Sigma's shots | Sigma: 0 shield, 2 fireball, 4 leap shot. Kaiser Sigma: 6 drifting shot, 8 homing missile |
| `2D` | `update_kaiser_sigma_beam` | Kaiser Sigma's wide beam, drawn as a window | |
| `2E` | `update_goliath_shot` | Goliath's shots | 0 lobbed shot that becomes a wall, 2 hitbox of the dash, 4 beam |
| `2F` | `update_hell_crusher_drill` | Hell Crusher's drill | 0 on the arm, 2 shot into the roof |
| `30` | `update_hotareeca_shot` | Hotareeca's shots | 0 lobbed, 2 homing |
| `31` | `enemy_shot_type_31_nothing` | Empty routine | |
| `32` | `enemy_shot_type_31_nothing` | Empty routine | |

## Enemies

List at `$0D18`, 15 slots. Table `run_enemy_type_jumps`. Names are from the cast text of the credits, unless marked.

| Type | Routine | Stages and params placed | What it is | Param |
| --- | --- | --- | --- | --- |
| `00` | `enemy_type_00_nothing` | | Empty routine | |
| `01` | `update_hold_player_while_loading` | | Holds the player while a load runs, then goes. Nothing found makes it | |
| `02` | `update_animated_tiles` | 0: `02`; 2: `03`; 4: `00`; 7: `04`; 13: `05 06` | Animated stage tiles. Only one can be live | The record: tiles and range of camera x |
| `03` | `update_blady` | 3 | Blady | |
| `04` | `update_stage_clear` | | Ends the stage and gives its weapon. One frame. No plain store of this type was found | |
| `05` | `update_carry_arm` | 1 | Carry Arm: a claw crane that lifts the player | Bits 4 to 6 the top height. Low bits: the section in which it goes away |
| `06` | `update_spycopter` | 0, 3, 4, 5 | Spycopter (likely) | |
| `07` | `update_title_three` | | The "3" of the title logo | 0 stands still for the menu, 1 flies in |
| `08` | `update_notor_banger` | 0: `01`; 1: `00 01 80`; 2, 3, 4, 8, 9, 14: `00` | Notor Banger | Bit 0: jumps after each volley |
| `09` | `update_escanail` | 11, 14: `00 40` | Escanail (likely): slides down a wall fast and climbs back | `$40` the other wall |
| `0A` | `update_cargo_flyer` | | Cargo flyer. Made by type 0F, never seen in play | 0 body, 2 claw |
| `0B` | `update_caterkiller` | 0, 5, 10, 11: `00 80`; 4, 12: `00`; 8: `80` | Caterkiller (likely) | Bit 7: wall on the other side |
| `0C` | `update_drill_waying` | 7 | Drill Waying | |
| `0D` | `update_helit` | 1, 2, 6, 11, 14 | Helit | 0 hovers. `$80` flies at the player, not placed |
| `0E` | `update_wall_cancer` | 3: `00`; 6, 7, 9, 12, 14: `00 01` | Wall Cancer | 0 or not 0: which wall |
| `0F` | `update_cargo_ambush` | 1 | Runs a locked fight. Never seen in play | |
| `10` | `update_weapon_get_picture` | | The turning weapon picture of the weapon get screen. Always in slot `$0D58` | |
| `11` | `update_crablaster` | 5: `00 B0` | Crablaster | Bit 7: on the ceiling |
| `12` | `update_breakable_wall` | | Hitbox over a breakable wall. Made by small object 0C | The wall, 16 bytes in `breakable_wall_start_data` |
| `13` | `update_breakable_wall` | | Hitbox over a breakable wall. Made by small object 0C | The wall, 16 bytes in `breakable_wall_start_data` |
| `14` | `update_passing_carrier` | | Green carrier ship that crosses the picture | 0 to 3 opening flight, 4 to 7 hunter base |
| `15` | `update_unused_hornet` | | An early Blast Hornet. Nothing makes it | |
| `16` | `update_meta_capsule` | 5, 10, 11: `01`; 8: `00 01` | Meta Capsule (likely) | Bit 0: on the floor, else in the ceiling. Bit 1: starts at once and shoots once; only the ambush (0F) makes that |
| `17` | `update_opening_ship` | | The ship X hangs from in the opening | |
| `18` | `update_head_gunner` | 0, 3, 4, 5: `00`; 1: `00 01 02`; 10: `80` | Head Gunner | Low bits: 0 turns to the player, 1 and 2 keep a fixed side. Bit 7: always the strong kind |
| `19` | `update_carry_arm` | 3: `11` | Carry Arm: a claw crane that lifts the player | Bits 4 to 6 the top height. Low bits: the section in which it goes away |
| `1A` | `update_breakable_wall` | | Hitbox over a breakable wall. Made by small object 0C | The wall, 16 bytes in `breakable_wall_start_data` |
| `1B` | `update_spiked_ball` | 0: `00 01`; 10: `02` | Rolling spiked ball | 0 starts left, 1 right, 2 falls straight. Bit 7: held by a Ganseki Carrier |
| `1C` | `update_mine_tortoise` | 4, 11 | Mine Tortoise (likely) | |
| `1D` | `update_wild_tank` | 8: `01` | Wild Tank | 0 waits underground, not placed. 1 on the ground |
| `1E` | `update_victoroid` | 4: `00`; 11: `01` | Victoroid | 0 plain, 1 with armour |
| `1F` | `update_tombort` | 8 | Tombort | |
| `20` | `update_falling_ceiling` | 0 | Piece of ceiling that falls when the player is near | 1 pours dust first; not placed, made only in the scene of Zero's arrival |
| `21` | `update_electric_barrier` | 0 | Electric barrier that breaks on a signal | |
| `22` | `update_atareeter` | 8 | Atareeter (likely): eats floor blocks | |
| `23` | `update_snow_rider` | 2: `00 02` | Snow Rider (likely) | 0 on a sled, 2 on foot, `$80` thrown off the sled |
| `24` | `update_updraft_fan` | 2 | Fan that blows the player up until it is shot | |
| `25` | `update_collapsing_floor` | 3: `06` | Floor that falls piece by piece | Number of pieces |
| `26` | `update_lift_platform` | 1: `03`; 5: `00 01 02 84` | Lift that carries the player and a ride armour | Low bits the distance. Bit 7: starts at the top. `$84` moves only while the stage teleporter would work |
| `27` | `update_worm_seeker` | 8 | Worm Seeker-R, middle boss | |
| `28` | `update_walk_blaster` | 6, 10, 11, 12, 13 | Walk Blaster | |
| `29` | `update_de_voux` | 2: `02 03 04`; 7: `05 07 09 82 83 88` | De Voux: Ice in stage 2, Iwan in stage 7 | Low bits: its number, by which its rocks find it. Bit 7: already falling, else it hangs on four rocks |
| `2A` | `update_vault_door` | 6 | Door that is shot open (likely) | |
| `2B` | `update_drimole` | 7, 8, 9, 10 | Drimole-W (likely). Only looks after its parts, enemy shot 14 | |
| `2C` | `update_genjibo` | 1 | Genjibo, which beams in Shurikein | |
| `2D` | `update_hamma_hamma` | 6: `00 01 02`; 8, 9, 10, 14: `00` | Hamma Hamma | 1 the ambush from above, 2 takes the floor away when killed |
| `2E` | `update_rising_fire` | | Lava of the last escape | 0 the lava, 1 a floor under the screen |
| `2F` | `update_ride_armour_pad` | 1, 2, 6, 10, 11, 14: `0B`; 3, 4: `0A`; 5, 8: `0C` | Pad where X picks a ride armour | Not read; the place comes from the stage |
| `30` | `update_hell_crusher` | 7 | Hell Crusher, middle boss | |
| `31` | `update_powered_lift` | 9: `00 01` | Lift that runs only with Triad Thunder | Its x |
| `32` | `update_pole_spark` | 5 | Spark that slides on a pole | |
| `33` | `update_rolling_boulder` | 7: `00 01 02` | Rolling boulder | 0 and 1 the side it rolls to, 2 falls straight. Bit 7: held by a Ganseki Carrier |
| `34` | `update_hanging_rock` | 7: `00 01` | Rock on ropes that only the quake (shot 12) drops | Which blocks it clears |
| `35` | `update_ganseki_carrier` | 0: `04`; 7: `01`; 13: `02` | Ganseki Carrier | 0 with a spiked ball, 1 with a boulder, 2 only its gun, 3 nothing, 4 the supply of stage 0. 0 and 3 are not placed |
| `36` | `update_lowering_ceiling` | 10: `00 01 02 03 04 05 06 07` | Lowers a piece of ceiling | The piece |
| `37` | `update_gravity_well_lift` | 5 | Block that only Gravity Well lifts | |
| `38` | `update_sliding_wall_block` | 10 | Blocks that slide out of the walls of a shaft | 0 from the left, then by turns |
| `39` | `update_falling_bridge` | 9: `00 01 02` | Bridge that falls piece by piece | The bridge |
| `3A` | `update_ride_armour_breakable_floor` | 5 | Floor that breaks under a vehicle | |
| `3B` | `update_factory_entrance_cover` | 6 | Closes the floor over the way to Vile's factory (likely) | |
| `3C` | `update_quake_wall` | 6 | Wall that only the quake (shot 12) breaks | |
| `3D` | `update_swivel_gun` | 5: `00 01 02`; 12: `00` | Gun that sweeps a laser sight. Official name not known | Bits 0 to 6 range and beam length. Bit 7: on the floor and aims up, else it hangs and aims down |
| `3E` | `update_spiked_ceiling` | | Spiked ceiling of the Rex-2000 fight. Made by type 51 | 0 the machine, 1 to 3 the ceiling |
| `3F` | `update_molten_pour` | 7: `00 01 02 03 04 05 06` | Molten metal that pours from a pipe | Picks the fall of its drips |
| `40` | `update_escape_countdown` | 9 | The 50 second countdown | 0 ones, 1 tens. The first makes the second |
| `41` | `update_sliding_block_reset` | 10 | Empties the shaft of type 38 when the player comes back | |
| `42` | `update_hotareeca` | 4 | Hotareeca, middle boss | |
| `43` | `update_godkarmachine_part` | | Parts of Godkarmachine O Inary | 0 body hitbox, 2 grab hand, 4 punch hand, 6 carries the player to the wall |
| `44` | `update_kaiser_sigma_part` | | Parts of Kaiser Sigma | 0 the arm on the right, 2 the arm on the left, 4 the body |
| `45` | `update_rival_fusion` | 10 | Scene where Bit and Byte become Godkarmachine O Inary | 0 runs the scene, 2 Bit, 4 Byte |
| `46` | `update_bit` | 1, 2, 3, 4, 5, 6, 7, 8 | Bit | |
| `47` | `update_byte` | 1, 2, 3, 4, 5, 6, 7, 8 | Byte | |
| `48` | `update_doppler` | 12: `00 01` | Dr. Doppler | 1 only darkens the room |
| `49` | `update_vile_ride_armour` | 9 | Vile's ride armour in his factory | |
| `4A` | `update_volt_kurageil` | 11 | Volt Kurageil, boss (likely) | 0 body, 1 to 3 guns, 4 and 5 hands |
| `4B` | `update_box_stack` | 1: `01 02 04 80` | Stack of solid boxes | Its bit in the list of broken stacks. Bit 0 set: six boxes, else five. `$80` clears the bits of all stacks |
| `4C` | `update_holding_pod` | 1 | Machine that holds a prisoner | 0 the Chimera ride armour, 1 X in stage 0 |
| `4D` | `update_light_capsule` | 1, 7, 10: `10`; 2, 4: `80`; 3, 8: `20`; 5, 6: `40` | Dr. Light's capsule | Set but not read; the stage picks the upgrade |
| `4E` | `update_armour_piece` | | The upgrade that comes down in the capsule | Which upgrade |
| `4F` | `update_shurikein` | | Shurikein, middle boss. Made by type 2C | |
| `50` | `update_maoh` | 0 | Maoh the Giant. Its fists and arm links are of the same type | Links and fists: even one arm, odd the other |
| `51` | `update_rex` | 10 | Rex-2000, middle boss (likely) | |
| `52` | `update_blizzard_buffalo` | 2, 12 | Blizzard Buffalo | |
| `53` | `update_blast_hornet` | 1, 12 | Blast Hornet | |
| `54` | `update_crush_crawfish` | 6, 12 | Crush Crawfish | |
| `55` | `update_tunnel_rhino` | 7, 12 | Tunnel Rhino | |
| `56` | `update_neon_tiger` | 8, 12 | Neon Tiger | |
| `57` | `update_toxic_seahorse` | 4, 12 | Toxic Seahorse | |
| `58` | `update_volt_catfish` | 5, 12 | Volt Catfish | |
| `59` | `update_gravity_beetle` | 3, 12 | Gravity Beetle | |
| `5A` | `update_press_disposer` | 10 | Press Disposer | 0 body, 1 acid spitter, 2 grab hand, 3 hitbox at the right end of the floor, 4 crane |
| `5B` | `update_mosquitus` | 11 | Mosquitus | |
| `5C` | `update_light_hologram` | | Dr. Light's hologram. Made by the capsule | Kind of upgrade |
| `5D` | `update_godkarmachine` | | Godkarmachine O Inary. Made by type 45 | |
| `5E` | `update_sigma` | 13 | Sigma | |
| `5F` | `update_kaiser_sigma` | | Kaiser Sigma. Type 5E turns into it | |
| `60` | `update_sigma_virus_chase` | | Sigma Virus that chases the player up the shaft | |
| `61` | `update_vile` | | Vile | 0 in the ride armour of type 49, 2 on foot |
| `62` | `update_mac` | 0 | Mac | 0 catches X, 1 fights Zero |
| `63` | `update_goliath` | 14 | Vile in Goliath. Turns into type 61 | |
| `64` | `update_sigma_virus_end` | | Sigma Virus of the last scene. Made by effect 30 | 0 the face, 1 cuts drawn over it |
| `65` | `update_item_capsule` | 12 | Machine in the rematch room that drops items when hit | |
| `66` | `update_particle` | | The general particle, effect 10. Made for the cast of the ending (`spawn_ending_cast_part`) | |
| `67` | `update_press_disposer_chain_link` | | Chain of Press Disposer's hand | |
| `68` | `update_press_disposer_spitter_segment` | | Middle parts of Press Disposer's spitter | 0 to 2 |
| `69` | `update_boss_intro_piece` | | Flying pieces of the boss card | 0 to 8 |
| `6A` | `enemy_type_6a_nothing` | | Empty routine | |
| `6B` | `fade_last_scene_text` | | Fades the text of the last scene | |
| `6C` | `enemy_type_6c_nothing` | | Empty routine | |
| `6D` | `enemy_type_6c_nothing` | | Empty routine | |
