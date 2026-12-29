# Objects

Everything that moves is a slot in low RAM. A slot is live when its first byte is not zero. The fields are in `config/structs.yaml` (`obj`, `player`).

## Lists

| Start | Slots | Size | Types | Holds | Run by | Free slot finder |
| --- | --- | --- | --- | --- | --- | --- |
| `$09D8` | 1 | | | the player, X or Zero | `update_player` | |
| `$0AE8` | 3 | `$20` | 1 | arm, body and leg armour, drawn over X | `update_special_objects` | |
| `$0B48` | 12 | `$20` | 11 | effects of shots | `update_shot_effects` | `find_shot_effect_slot` |
| `$0CC8` | 1 | `$50` | 2 | the ride armour, or a Zero scene | `update_vehicle` | |
| `$0D18` | 15 | `$40` | 110 | enemies | `update_enemies` | `find_enemy_slot` |
| `$10D8` | 9 | `$40` | 38 | player shots | `update_shots` | `find_shot_slot` |
| `$1318` | 8 | `$40` | 51 | enemy shots | `update_enemy_shots` | `find_enemy_shot_slot` |
| `$1518` | 16 | `$30` | 27 | items and stage parts | `update_items` | `find_item_slot` |
| `$1818` | 40 | `$20` | 70 | effects | `update_effects` | `find_effect_slot` |
| `$1D18` | 16 | `$10` | 35 | small objects | `update_small_objects` | `find_small_object_slot` |

"Types" is the size of the code table, type 0 included. The starts, counts and sizes are the same as in X2.

A finder returns with Z set and X at the slot. `find_enemy_shot_slot` also sets `OBJ_WEAKNESS` to 3. `find_slot_by_kind` picks a finder from X: 0 items, 2 effects, 4 small objects, 6 enemies.

`clear_objects` wipes everything from `$09D8` to `$1F75`. `clear_enemies` empties only the enemy list.

## One frame

`update_objects` runs, in order:

1. the vehicle, then the player;
2. shots and shot effects, unless `wram_shots_after_enemies` is set;
3. enemy shots, items, enemies;
4. shots and shot effects, if they were put off;
5. the player's second pass, `player_collide`, with `wram_player_collision_pass` at `$80`;
6. `update_camera`, `move_back_layer_with_object`, `update_back_layer`;
7. effects, small objects, special objects.

`stage_play` calls it, then `spawn_on_scroll`, `check_pause` and `draw_all_sprites`.

Each list has its own code table in bank 0, indexed by `OBJ_TYPE`. The object's slot is the direct page. The runner saves the last position for shots, enemy shots, items and enemies, so `OBJ_X - OBJ_LAST_X` is this frame's movement. The ride armour saves its own. `update_objects` saves the player's, unless `wram_freeze_camera` is set. The other lists do not.

A `wram_freeze_*` byte that is not zero stops its list: the slots are drawn but not run, except small objects, which are not drawn either. A slot whose `OBJ_ACTIVE` has bit 7 set still runs.

- `wram_freeze_enemies` also stops the vehicle.
- `wram_freeze_shots` also stops the shot effects.
- `wram_freeze_camera` also stops the player's second pass and the back layer.
- Special objects always run.
- In the shot, enemy shot, item and enemy lists the byte is tested after every slot. An object that sets it stops the rest of its list in the same frame.

## The special objects

`update_armour_overlay` is the only type. Each frame it copies the player's place, frame, attributes and visible byte, with its own sprite set: `$5D` plus 0 for the arms, 1 for the body, 2 for the legs. `armour_piece_give_arm`, `armour_piece_give_body` and `armour_piece_give_legs` start them. The head part has no slot; it changes X's sprite set to `$18`. A negative state hides the piece.

## The vehicle slot

`wram_vehicle_type` picks the code. X2's ride chaser is gone from type 1.

| Type | Routine | Use |
| --- | --- | --- |
| 0 | `update_ride_armour` | One of four ride armours. `wram_ride_armour_kind`: 0 Chimera, 1 Kangaroo, 2 Hawk, 3 Frog |
| 1 | `update_zero_scene` | An actor: Zero, or X while the player is Zero |

A ride armour uses `$0B-$0D` and `$10` for its own flags and dash tap, so `OBJ_PARAM`, `OBJ_SPAWN_FLAG` and `OBJ_GROUP` do not apply to it. It goes when it is more than 128 pixels off the sides of the screen or 96 above or below it.

`start_zero_scene` starts an actor with the scene number in A. It counts `OBJ_ACTIVE` down from 0 to `$FF`, so bit 7 is set and the scene runs while enemies are frozen. `OBJ_STATE` is the scene:

| State | Routine | State | Routine |
| --- | --- | --- | --- |
| `$00` | `zero_opening` | `$0C` | `zero_stops_ceiling` |
| `$02` | `x_captured` | `$0E` | `zero_lost` |
| `$04` | `x_freed` | `$10` | `zero_splits_up` |
| `$06` | `zero_opening_end` | `$12` | `sigma_end_rescue` |
| `$08` | `zero_wrecked_in_lab` | `$14` | `ending_zero_stand` |
| `$0A` | `zero_in_lab` | `$16` | `credits_zero_run` |

The playable Zero is not here: he uses the player's slot, with 2 in `wram_player_character`.

## Life

1. `build_spawn_columns` reads the stage's spawn list, found through a table at `$3C:CE4B`, and makes one entry of 5 bytes for each object: a flag, y, and a pointer to its record. `spawn_on_scroll` starts what enters a 32 pixel band at the edge of the screen and stores 1 in the flag byte.
2. The object's routine calls `init_object`, which sets state 2 and looks up damage, health, weakness and the sprite set by type. `init_object_as` does it with the type number in A.
3. `remove_and_respawn` clears the flag byte so the object can come back. `remove_for_good`, just before it, sets the byte to `$87`, which `build_spawn_columns` leaves alone, so the object is gone for good. `remove_object` leaves the byte as it is. `remove_enemy` also clears `OBJ_CONTACT`.

A spawn list is a run of columns 32 pixels wide. A column is its number, then records of 7 bytes:

| Offset | Meaning |
| --- | --- |
| `+0` | Low four bits: the list, as for `find_slot_by_kind` before doubling |
| `+1` | y, 2 bytes |
| `+3` | Type |
| `+4` | Param |
| `+5` | x, 2 bytes. Only the low five bits of the high byte count. Bit 7 marks the last record of the column |

A column number that repeats the last one ends the list.

## Drawing

`draw_on_screen` lets an object be 32 pixels off the screen. `draw_near_screen` allows 96 at the sides and 80 above and below. If the slot passes, it is added to one of six lists by `OBJ_LAYER`:

| `OBJ_LAYER` | List |
| --- | --- |
| negative, or `$0A` | `wram_draw_list_0`, in front |
| 0, 2, 4, 6, 8 | `wram_draw_list_1` to `wram_draw_list_5` |
| `$0C` | none: the slot is marked visible but not drawn |

A list holds 32 slots and drops the rest.

`draw_sprites` updates the three bars, then sends everything to the Cx4 in this order: lists 0 to 2, the special objects at `$0B08`, `$0B28` and `$0AE8`, the player, lists 3 to 5. The first sent is in front. `cx4_draw_big_sprites` follows.

New in X3: when `wram_copy_sprites` is set, the finished sprite table is copied to `wram_sprite_copy`, and the NMI uploads that copy.

## Animation

`set_anim` starts script A of the object's sprite set, from a table of 3-byte pointers at `$3F:8000`. `step_anim` moves it on. A step is three bytes: time, `OBJ_FRAME_FLAGS`, frame. When bit 7 of the flags is set, the next word is a jump from its own address. A new frame sets bit 7 of `OBJ_FRAME`; `load_frame_tiles` sees it, clears it and queues the frame's tiles.

## Touch

`check_overlap` compares two boxes. A box is four bytes in bank 6: centre x, centre y, half width, half height. `OBJ_ATTR` bit 6 mirrors x and bit 7 mirrors y. An object with no box never touches. It returns carry set on a hit, with the overlap in `$0000-$0007`.

- `hurt_player_on_touch`: the enemy against the player, or, when `wram_player_hurt_off` or `wram_player_contact_immune` is set, against a vehicle that is not invulnerable. Nothing is hurt while `wram_scene_running` is set.
- `touch_enemies`: an object against every other enemy.
- `absorb_enemy_shot`: an object against every enemy shot. The shot is removed, unless its weakness is 0 (reported, not removed) or `$0D` (ignored).
- `push_player_out` and `push_vehicle_out` move the target out of a solid object. An object that presses down on a player who stands on the floor sets damage 127, unless bit 7 of its `OBJ_CONTACT` is set.
- `collide_terrain`: walls first, then floor or ceiling by the direction of movement. `collide_terrain_walls` leaves out the floor when the object has not moved up or down.

### Hurting an enemy

`take_shot_hits` tests the enemy against the player shots and stops at the first one that touches. It returns A = 1 for a hit that hurts, `$FF` when the enemy has no health left, and 0 for everything else. Overflow is set when the shot was reflected.

- The scan ends at the first Gravity Well shot, type `$0C` or `$15`. Those catch enemies by themselves.
- Type `$12`, charged Triad Thunder, needs only the enemy to be on the ground.
- The damage is at `$06:E4A5`, by `OBJ_WEAKNESS` and then shot type. `$80` is `shot_reflected`. `$82`, `$84` and `$86` are `shot_latches_on`, for the Parasitic Bomb. 0 is a hit that takes nothing.
- Shot types `$04`, `$0E` and `$17` put an enemy that lives in state `$0A`, the hit pause.

### Hurting the player

`damage_player` takes the enemy's `OBJ_DAMAGE`; 0 or a negative value does nothing. X's upgrades change it, Zero has none:

- Buster chip: 64 for each point is added to `wram_hyper_energy`, up to `$1C00`.
- Body armour: `armour_reduce_damage` halves it, then takes off one or two more while the field that a hit raises is up. At least one is always left. The field bits are in `wram_player_flags`.

A hit on the ride armour takes the full damage from `wram_vehicle_health`.

## Shared enemy states

New in X3. Most enemies use the same numbers in `OBJ_STATE`, because the weapons write them from outside:

| State | Meaning |
| --- | --- |
| 0, 2, 4 | start, run, remove |
| 6 | caught by Gravity Well |
| 8 | let go. The object puts itself back to 2 |
| `$0A` | hit pause |

**Gravity Well.** `gravity_well_catch_enemies` and `gravity_well_catch_enemy_shots` look at every enemy and enemy shot in state 2 that is not invulnerable. They do not test the distance. If the damage table has a value for the weapon it goes to `$33` and the state becomes 6. `gravity_well_catch_effects` turns effects with bit 6 of `OBJ_ACTIVE` set into type 7, debris that flies to the well.

In state 6 the object calls `run_gravity_well_catch`. The bits of `$33`:

| Bits | Meaning |
| --- | --- |
| 0-2 | Kind |
| 3-4 | Step: begin, run, end. `OBJ_INVULNERABLE` is the timer, 30 frames for a step |
| 5 | Shake up and down instead of sideways |
| 6 | Being lifted. The charged well waits for these |
| 7 | Begun |

| Kind | Routine | What happens |
| --- | --- | --- |
| 1 | `gravity_well_pull` | Slowly, then faster to the well, losing pieces. Flickers and dies |
| 2 | `gravity_well_shake` | Shakes on the spot, loses pieces, dies |
| 3 | `gravity_well_tremble` | Shakes until the well ends, then goes on |
| 4 | `gravity_well_lift` | Shakes, then falls upwards off the screen |
| 5 | `gravity_well_ignore` | Nothing. State 8 when the well ends |

`check_gravity_well_active` looks only at the first shot slot. If the well ends early, kinds 1 to 4 also go to state 8, but not in their last step: an object that is already pulled in, flickering or rising goes on to its end. Anything more than 64 pixels off the screen is removed.

**Hit pause.** In state `$0A` the object calls `run_enemy_stun`, which draws it, or `run_enemy_stun_undrawn`, which leaves drawing to the object. Both give back the enemy's own palette. What they do next depends on the weapon the player holds now, not on the shot that hit:

| Weapon | Effect |
| --- | --- |
| `$10`, Tornado Fang | Waits until `OBJ_INVULNERABLE` has counted down, and still takes hits |
| `$04`, Parasitic Bomb | Follows the bomb whose slot is in `$33`, and is removed when the bomb ends |
| other | Waits until `OBJ_INVULNERABLE` has counted down, then state 2. Bit 6 of `OBJ_HEALTH` is a cut from the sabre wave: it takes `$33` off the health and starts a new pause of 32 frames |
