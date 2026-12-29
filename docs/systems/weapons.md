# Weapons

Shots are the nine slots of `$40` at `$10D8`, code `$01:88D2-$01:CB9F`. Their helpers and trails are shot effects and effects. How an enemy takes a hit, the Gravity Well catch and the hit pause are in `objects.md`. The charge states are in `player.md`.

## Weapon numbers

`PLAYER_WEAPON` is always even. `wram_weapon_energy` is the high byte of weapon 2. Each weapon has two bytes, and the byte before each high byte is the fraction. In the high byte, bit 6 means owned, bit 7 asks for the bar to be drawn again, and the low bits are the energy, at most `$1C`.

| Number | Weapon | Shot | Charged | Most at once |
| --- | --- | --- | --- | --- |
| `$00` | Buster | see below | | 3; 5 for the second strong shot on a wall |
| `$02` | Acid Burst | `$07` | `$10` | 2 |
| `$04` | Parasitic Bomb | `$08` | `$11`, four of them | 1 |
| `$06` | Triad Thunder | `$09` | `$12` | 1 |
| `$08` | Spinning Blade | `$0A` | `$13` | 1 |
| `$0A` | Ray Splasher | `$0B` | `$14` | 1 |
| `$0C` | Gravity Well | `$0C` | `$15` | 1 |
| `$0E` | Frost Shield | `$0D` | `$16` | 2 |
| `$10` | Tornado Fang | `$0E` | `$17` | 3 |
| `$12` | Hyper Charge | as the buster | | the same |

- `choose_shot` picks the type from `$06:B38B`: 11 bytes for normal shots, then the same for charged ones.
- Charged `$04` and `$10` do not go through it. `hold_fire_for_parasitic_bomb` and `hold_fire_for_tornado_fang` make them at the third charge level, frame 140, while fire is still held.
- While a strong shot lives, `wram_player_big_shot_count` stops charging, special weapons and Hyper Charge shots. Plain buster shots still leave.

## Energy

`spend_weapon_energy` works in 256ths of a unit. The buster is free.

- Every shot costs one unit, a Hyper Charge shot four.
- A charged shot costs extra: Acid Burst 1, Ray Splasher 1.5, Triad Thunder, Spinning Blade, Frost Shield and Tornado Fang 2, Parasitic Bomb and Gravity Well nothing.
- X's helmet halves the extra cost. Helmet and body armour together also halve the base cost.

`refill_weapons` fills every owned weapon. Only `stage_intro_load` calls it, so a death does not refill them. Hyper Charge is topped up only when it is already full.

**Hyper Charge.** `update_hyper_charge` waits until `wram_hyper_energy` is full. Hits on X fill it, by the buster chip. Until then fire does nothing with it selected (`hyper_charge_start`). Then pressing or holding fire gives both strong shots, and the sabre if X has it, again and again until the energy is gone or X takes another weapon.

## Shot types

| Type | Routine | What it is |
| --- | --- | --- |
| `$00`, `$06` | `update_small_shot`, `update_dash_shot` | Buster without charge; the same from a dash |
| `$01` | `update_charged_shot` | First charge level |
| `$02` | `update_sabre_slash` | The sabre. Param 0 X, 2 Zero, `$82` Zero as an actor |
| `$03` | `update_big_charged_shot` | Strong shot. Param 2 is Zero's |
| `$04`, `$05` | `update_sabre_wave` | Wave from the sabre; the same wave cutting an enemy |
| `$07`, `$18`, `$10` | `update_acid_burst`, `update_acid_drop`, `update_charged_acid_burst` | Acid Burst, its drops, charged |
| `$08`, `$1E`, `$11` | `update_parasitic_bomb`, `update_latched_bomb`, `update_charged_parasitic_bomb` | Parasitic Bomb in flight, on an enemy, charged |
| `$09`, `$1B` | `update_triad_thunder`, `update_triad_bolt` | Triad Thunder's pods and its lightning |
| `$12`, `$0F` | `update_charged_triad_thunder`, `update_ground_thunder` | The quake, and its two sparks |
| `$0A`, `$13` | `update_spinning_blade`, `update_charged_spinning_blade` | Spinning Blade |
| `$0B`, `$1C`, `$14` | `update_ray_splasher`, `update_splash_ray`, `update_charged_ray_splasher` | The muzzle, one ray, the charged ball |
| `$0C`, `$15` | `update_gravity_well`, `update_charged_gravity_well` | Gravity Well |
| `$0D`, `$16`, `$21` | `update_frost_shield`, `update_charged_frost_shield` | Frost Shield; charged on the arm; the piece that drops from it |
| `$0E`, `$17` | `update_tornado_fang`, `update_charged_tornado_fang` | Tornado Fang |
| `$19`, `$1A` | `update_ride_armour_punch_hit` | Ride armour punch, two strengths |
| `$1D` | `update_spiral_shot` | X's first strong shot. Param 0 the main one, 1 to 3 the small ones round it |
| `$1F`, `$20` | `update_cross_shot` | Middle and four outer shots of the cross |
| `$22`, `$23`, `$24` | `update_drill_arm`, `update_hawk_missile`, `update_frog_torpedo` | Ride armour weapons |

`OBJ_STATE` of a shot is also written from outside:

| State | Meaning |
| --- | --- |
| 0, 2 | Start, run |
| 4 | Deflected by `shot_reflected` |
| 6 | The enemy died, or the bomb latched on. Strong shots go on |
| 8 | The enemy was hurt but lives |
| `$0A` | Remove, and lower the shot counts |

`OBJ_INVULNERABLE` not zero means the shot hits nothing. `$33` and `$35` hold the point of the hit, `$38` often the enemy.

`claim_shot_buffer` gives a bit of `wram_shot_buffers_used` and a block of 128 bytes from `$7F:B800`. Rays and cross shots keep their last 32 positions there for the trail. Cross shots and the small spiral shots do not claim a block: each uses a fixed one, by its param. The bomb, its sights and the torpedo use the same RAM as a list of targets.

## Buster and sabre

**Spiral and cross.** The cross needs a second shot of type `$03`, so a charge of 200 frames or Hyper Charge. `$1D` starts at `$0080` for 16 frames, then speeds up to `$0500`. If X's second shot, type `$03`, catches it, `spiral_shot_check_meets_big_shot` stops `$1D` there and throws `$03` off the screen. One `$1F` and four `$20` leave from that point. If `$1D` hits something first, two of its small shots spread up and down.

**Sabre.** The slash follows the player and lives only in states `$5C` and `$5E`. With the buster upgrade it also throws the wave. `sabre_slash_run` tests only `wram_armour`, so this goes for Zero and the actor too. When the wave hits an enemy that lives, it waits 14 frames and cuts four times. Each cut sets bit 6 of the enemy's health, and `run_enemy_stun` takes the damage kept in the enemy's `$33`.

## The eight weapons

**Acid Burst.** Thrown in an arc, higher with up, lower with down. It splashes on terrain or an enemy: four drops and fumes. In flood water it only dissolves. Charged: two globs that leave a splash at every bounce and end at the fifth.

**Parasitic Bomb.** Flies straight at `$0300`. It latches on where the damage table says `$82`, `$84` or `$86`:

| Value | What the bomb does |
| --- | --- |
| `$82` | Carries the enemy at another one, or in circles when there is none, for up to 180 frames |
| `$84` | Holds it for 240 frames |
| `$86` | Pushes it along until a wall, at most 240 frames |

The enemy dies at the end. Charged: four sights stay round X while fire is held. Each takes an enemy that no other sight has, flies to it, locks on and fires a homing bomb, which costs energy.

**Triad Thunder.** Three pods spread for 8 frames, wait 30, are joined by lightning for 38, shoot a bolt each and fall. Pressing fire at least four times makes the triangle turn over and strike again, up to three times, each for energy. Charged: X punches the ground. The quake hurts every enemy on the ground, and two sparks run along floor and walls.

**Spinning Blade.** Two blades curve up and down, slow, turn and fly back past X. Charged: a blade on a cord goes out 80 pixels for 120 frames. Up or down swings it round once and pulls it in.

**Ray Splasher.** One ray every 8 frames for 60 frames, in 8 directions near straight ahead. Charged: a ball rises above X and fires for 180 frames in 16 directions.

**Gravity Well.** Flies out 64 pixels, opens for 180 frames, then comes back. Charged: everything it can move is lifted off the screen for 300 frames. It lasts longer while a caught object is off the screen but not yet removed (`check_lifted_objects_in_list`). It then clears bit 3 of `wram_player_flags`, which lets X go.

**Frost Shield.** Ice grows round a missile. Up and down steer it. When it shatters the core drops and grows spikes for 240 frames. In water it is larger and slower. Charged: a shield on the arm for 360 frames that removes enemy shots, then drops and slides. In flood water it becomes a raft for 240 frames.

**Tornado Fang.** The drill waits 60 frames, then flies at `$0300`, or `$0400` in water. A second press while it waits, or in its first 60 frames of flight, sends two more. It hits an enemy up to seven times, 16 frames apart. Charged: the drill stays on the arm while fire is held and costs energy every 64 frames. It digs into a wall and holds X there.

**Ride armours.** The drill goes out 56 pixels and stays 28 frames. Missiles fly at `$0600`. Torpedoes turn towards an enemy every 4 frames, only in water.

## Damage

`take_shot_hits` reads `$06:E4A5`: 35 words, one for each `OBJ_WEAKNESS`, then rows of 38 bytes, one for each shot type. The row numbers of the eight Mavericks:

| Row | Boss | Weak to | Normal, charged |
| --- | --- | --- | --- |
| `$12` | Blast Hornet | Gravity Well | 3, 3 |
| `$13` | Blizzard Buffalo | Parasitic Bomb | 3, 3 |
| `$14` | Gravity Beetle | Ray Splasher | 2, 5 |
| `$15` | Toxic Seahorse | Frost Shield | 3, 5 |
| `$16` | Volt Catfish | Tornado Fang | 2, 3 |
| `$17` | Crush Crawfish | Triad Thunder | 3, 3 |
| `$18` | Tunnel Rhino | Acid Burst | 3, 5 |
| `$19` | Neon Tiger | Spinning Blade | 2, 4 |

Row `$12` also takes 3 from the charged Spinning Blade, and row `$17` 3 from the sparks of the charged Triad Thunder (`$0F`).

All eight take 1 from a small or charged shot, 2 from a strong shot or the spiral, 3 and 2 from the cross, `$10` from the sabre, and 8 from the wave, then 4 for each cut.

## Original bugs

- `latched_bomb_find_target`, `bomb_sight_find_target` and `frog_torpedo_find_target` were meant to pick the nearest enemy. Their test is the wrong way round: they keep a new enemy only when it is farther than `$7FFF`. So they always take the first one in slot order.
- `parasitic_bomb_deflected` runs 16-bit code with an 8-bit A, so it does not turn the bomb back. The bomb flies on, harmless.
- `charged_tornado_fang_check_solid_enemy` steps Y but reads through X, so it tests only the first enemy slot. The drill clings to a solid object only when it is there.
- `frog_torpedo_start` sets 300 frames of aiming as a word. `frog_torpedo_run` counts only the low byte, so aiming stops after 44.
- `blade_cord_swing` compares with `$A2` where `$17` was meant. An `ora #$80` before the branch also spoils the result, so the tiles are loaded again every frame whatever the address.

## Leftovers

- `spinning_blade_fly_timer_unused`, `ground_thunder_check_punch_unused` and `charged_gravity_well_check_pose_unused` are older ends of the routines beside them.
- `charged_frost_shield_spawn_bubble_unused` is a copy of `frost_shield_spawn_bubble`.
