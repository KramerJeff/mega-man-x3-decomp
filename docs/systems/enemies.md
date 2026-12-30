# Enemies

The ordinary foes of the enemy list. Bosses are in `bosses.md`. Walls, lifts, platforms and other parts of a stage that use an enemy slot are in `items_and_stage_objects.md`. How slots, damage, Gravity Well and the hit pause work is in `objects.md`.

Names come from the cast text of the credits (`$39:EB16`), unless the table says otherwise. Types are in hexadecimal. Stages: 0 opening, 1 Blast Hornet, 2 Blizzard Buffalo, 3 Gravity Beetle, 4 Toxic Seahorse, 5 Volt Catfish, 6 Crush Crawfish, 7 Tunnel Rhino, 8 Neon Tiger, 9 Vile's factory, `$0A` to `$0D` Doppler's lab, `$0E` the second lab stage while Vile is not destroyed.

## Shape of an enemy

`update_foo` jumps by `OBJ_STATE`: `foo_start`, `foo_run`, `foo_remove`, `foo_caught`, `foo_resume`, `foo_stunned` for 0, 2, 4, 6, 8 and `$0A`. An enemy that Gravity Well cannot catch has `foo_ignore_catch`, or a state 6 that does nothing.

- `foo_run` jumps by `OBJ_SUB_STATE`, and long moves also by `OBJ_STEP`.
- State 4 with sub state 0 means killed: scraps, explosion, item. Any other sub state means gone off the screen. In the end both call `remove_and_respawn`, so the enemy comes back when the player does.
- `$33` and up are private to each type. `$10` often keeps the base attributes, so that a hit flash can clear the palette bits and the next frame put them back.

## Shared helpers

| Routine | What it does |
| --- | --- |
| `object_face_player` | Turns the object to the player |
| `check_player_near_x`, `check_player_near_y` | Carry clear when the player is within Y pixels |
| `direction_between` | Direction from one point to another, one of 32, 0 up and then clockwise |
| `direction_x_speeds`, `direction_y_speeds` | Speeds for the 32 directions, `$0200` a frame |
| `slow_direction_x_speeds`, `slow_direction_y_speeds` | The same at `$0180` |
| `check_far_off_screen` | Carry set when the object is more than 64 pixels off the screen |
| `carry_player`, `carry_vehicle` | Move the player or the ride armour as far as the object moved |
| `spawn_explosion`, `spawn_random_explosions` | One explosion here, or a stream of them in a box round the object |
| `spawn_debris_piece`, `spawn_own_debris` | Scraps (effect 2B). The second takes them from a table by enemy type |
| `start_shake_x`, `start_shake_y` | Shake the screen |
| `drop_random_item` | Drops an item from the group in A |

### Items dropped

`drop_random_item` takes one random byte and a row of `drop_random_item_data`. Chances out of 256:

| Group | Nothing | Small health | Large health | Small energy | Large energy | Extra life |
| --- | --- | --- | --- | --- | --- | --- |
| 0 | 191 | 40 | | 24 | | 1 |
| 1 | | 60 | 85 | 50 | 45 | 16 |
| 2 | 190 | 42 | 24 | | | |
| 3 | 220 | | | 24 | 12 | |
| 4 | 128 | 88 | 40 | | | |
| 5 | 178 | | | 48 | 30 | |
| 6 | 160 | | | | | 96 |
| 7 | | 128 | 128 | | | |
| 8 | | | | 128 | 128 | |
| 9 | 255 | 1 | | | | |
| `$0A` | 190 | 33 | | 33 | | |

Many enemies look up the killing shot in `drop_group_overrides` first. Frost Shield (shots `$0D`, `$16`, `$21`) gives group 7, always health. Acid Burst (`$07`, `$10`) gives group 8, always weapon energy. These are marked `*` below.

## The enemies

"Stats" is health, touch damage and row of the damage table, all in hexadecimal, as the type table gives them. Row `$0D` lets nothing hurt. On row `$0E` only Tornado Fang and the ride armours do. "Shots" is the enemy shot type and, after the colon, its param.

| Type | Routine | Name | Stages | Stats | Drop | Shots |
| --- | --- | --- | --- | --- | --- | --- |
| 03 | `update_blady` | Blady | 3 | 9, 2, 6; starts at `$10` | 2* | |
| 06 | `update_spycopter` | Spycopter (likely) | 0, 3, 4, 5 | 5, 2, 3 | | 03 ring, 04 jets |
| 08 | `update_notor_banger` | Notor Banger | 0 to 4, 8, 9, `$0E` | 9, 2, 3 | 2* | 02 ball |
| 09 | `update_escanail` | Escanail (likely) | `$0B`, `$0E` | `$3F`, 1, 2 | | |
| 0A | `update_cargo_flyer` | Name not known | 1, made by 0F | `$12`, 2, 2 | 2, cargo 0 | 0C cargo |
| 0B | `update_caterkiller` | Caterkiller (likely) | 0, 4, 5, 8, `$0A` to `$0C` | 5, 2, 5 | `$0A` | 05 spikes |
| 0C | `update_drill_waying` | Drill Waying | 7 | `$12`, 4, 2 | 4* | 07: 0 drill, 2 bomb |
| 0D | `update_helit` | Helit | 1, 2, 6, `$0B`, `$0E` | 5, 2, 3 | | 08 missile |
| 0E | `update_wall_cancer` | Wall Cancer | 3, 6, 7, 9, `$0C`, `$0E` | `$0C`, 2, 5 | `$0A` | 06: 0, 2, 4 |
| 11 | `update_crablaster` | Crablaster | 5 | `$0C`, 2, 2 | 5* | 09: 0 ball, 1 barrier |
| 16 | `update_meta_capsule` | Meta Capsule (likely) | 5, 8, `$0A`, `$0B` | 5, 2, 4 | 3* | 0A |
| 18 | `update_head_gunner` | Head Gunner | 0, 1, 3, 4, 5, `$0A` | `$0C`, 4, 4 | 0* | 0B: 0 missile, 1 shell |
| 1B | `update_spiked_ball` | Name not known | 0, `$0A` | 5, 2, `$0C` | 6 | |
| 1C | `update_mine_tortoise` | Mine Tortoise (likely) | 4, `$0B` | 9, 2, 3 | 2 | |
| 1D | `update_wild_tank` | Wild Tank | 8 | `$12`, 4, 4 | 0 | 0D mine |
| 1E | `update_victoroid` | Victoroid | 4, `$0B` | `$1E`, 8, 2 | 4* | 0E: 0 bomb, 2 fist, 4 armour |
| 1F | `update_tombort` | Tombort | 8 | `$12`, 6, 9 | 5* | 0F bullet, wing scrap |
| 22 | `update_atareeter` | Atareeter (likely) | 8 | `$1E`, 8, 4 | 0 | |
| 23 | `update_snow_rider` | Snow Rider (likely) | 2 | 9, 3, 2 | 0 | 01: 0 ice ball, 2 snow blast |
| 28 | `update_walk_blaster` | Walk Blaster | 6, `$0A` to `$0D` | `$0F`, 3, 2 | 2* | 12 |
| 29 | `update_de_voux` | Ice de Voux, Iwan de Voux | 2, 7 | `$0A`, 2, 2 | 0 | 13 shell |
| 2B | `update_drimole` | Drimole-W (likely) | 7 to `$0A` | `$0F`, 3, 2 | | 14: 0 body, 2 drill, 4 pillar |
| 2D | `update_hamma_hamma` | Hamma Hamma | 6, 8, 9, `$0A`, `$0E` | `$1F`, 3, 2 | 2* | 15 ball |
| 32 | `update_pole_spark` | Name not known | 5 | cannot be hurt | | |
| 35 | `update_ganseki_carrier` | Ganseki Carrier | 0, 7, `$0D` | `$0C`, 4, 2 | 4* | 18: 0 missile, 1 claw |

Type 15, `update_unused_hornet`, is an early Blast Hornet on the pattern of an X2 boss. Nothing spawns it. The real one is type 53.

## One by one

### Blady (03)
It rolls at `$0100`. After a hit from an uncharged buster shot (type `$00`), once on the ground, it opens (`blady_open_blades`), takes another hitbox and speeds up from a stop to `$0200`, by `$20` a frame. No other shot opens it. From then on effect 01 is the dust under it. A wall, or 480 frames of rolling, blows it up without an item. `$35` bit 0 is opening, bit 7 open. `$3C` is the target speed.

### Spycopter (06)
Sub states: 0 hover within `$30` of its start, 2 swoop, 4 fall, 6 chase. It swoops along an arc when the player is within `$40` in x at the top of the hover. Two short jets (shot 04) fire every 24 frames. The ring (shot 03, `$0C` health) can be shot off. Then the body falls, keeps two lasting jets, and chases the player along the ground at up to `$0200`. It turns at a wall. It explodes after 80 frames, at a second wall straight after the first, or `$80` above or below its start.

### Notor Banger (08)
Sub states: 0 wait, 2 aim, 4 fire three balls, 6 lower the cannon, 8 jump at the player. `$36` picks the high or low aim: whether the player is within `$40` in x. Param bit 0 adds the jump after each volley.

### Escanail (09)
Sub states: 0 wait 120 frames, 2 slide down fast, 4 wait, 6 climb. Param `$40` puts it on the other wall. `escanail_check_shell` looks at its health after a hit. At 56 or more it loses its shell: it then hurts nobody, cannot be hurt, and the player can ride on it. A hit that takes it below 56 leaves the shell on, and it can be killed.

### Cargo ambush (0F) and cargo flyer (0A)
Seen only in a scene movie (`scene_cargo_ambush`). The ambush stands at `$1390,$0580` in stage 1 and removes itself when Gravity Beetle is beaten.

1. At camera x `$1380` it locks the camera, walks the player to `$1430`, opens a window from the middle of the screen and lowers a platform.
2. For 2,400 frames it sends enemies. Bits 0 and 1 of `$1F54` are the two cargo places, bit 2 a Meta Capsule with param 3. A free place gets a flyer. When both are full it sends one Meta Capsule.
3. When everything is gone, all of it is undone.

The flyer has a body (param 0), a claw (param 2), an effect and the cargo (shot 0C). It lines up over x `$14B0` or `$14E8`, goes down to y `$0546` and leaves the cargo. Shooting the claw off also ends the cargo.

### Caterkiller (0B)
Sub states: 0 climb down, 2 fire two spikes and wait, 4 drop fast, 6 climb up, 8 melt. When it is within `$40` of the player in y it fires, or drops if the player is also within `$30` in x. The spikes (shot 05) go out, stop and come back. Acid Burst (`$07`, `$10`, `$18`) melts it: after 48 frames its health becomes 1.

### Drill Waying (0C)
It drives 40 frames each way and turns at walls and edges. With the player within `$10` in y it picks at random: lob a bomb aimed by distance, or launch both drills one after the other. Killed, it launches both at once. A drill bores into a wall for 48 frames before it ends.

### Helit (0D)
Param 0 bobs and fires each time it is level with the player. Param `$80` flies at the player and fires twice within `$60`; no stage places it. After two missiles it flies away. The propeller is effect 05.

### Wall Cancer (0E)
It walks up and down a wall. After four steps it attacks, by turns:

- two joined balls, param 4, which slide up and down the wall to its end;
- two balls of param 0, which fly straight and end at the fourth bounce.

While the player charges a shot it makes two balls of param 2 and holds them. If the player lets go within 48 frames, they fly as ordinary balls. After that they are full, and 90 frames later they fly at `$0500` for 8 damage, whatever the player does.

### Crablaster (11)
It walks on a floor, or on a ceiling with param bit 7. After seven steps or at an edge it turns and fires a pair of balls. Below 5 health it loses its guns and raises a barrier (shot 09, param 1) instead. While the barrier is up the crab takes no hits. A ball flies for 96 frames, then blinks for 48 and is harmless.

### Meta Capsule (16)
A dome in the ceiling, or in the floor with param bit 0. It opens when the player is within `$70`, shoots, rests `$B0` or `$F0` frames and goes again. Outside the attack its row is `$0D`. Its shot waits 30 frames, takes aim and flies. The first surface splits it in two, which run opposite ways round floor, walls and ceiling. They end 120 frames after the launch. `$34` of the shot is the side it clings to: 1 right, 2 left, 4 floor, 8 ceiling.

### Head Gunner (18)
Two kinds, told apart by `$38`. The stronger "customer" has 6 more health, 2 more damage and palette `$01D2`. It is used while Blast Hornet is not beaten, and always with param bit 7. Both fire missiles from two heights by turns. The customer adds three shells aimed by distance, and its missiles are faster and turn up or down to the player. Neither fires while facing away.

### Spiked ball (1B)
Param 0 starts to the left, 1 to the right, 2 straight down. Bit 7 waits in the claw of a Ganseki Carrier (`$3E`). It bounces, then rolls by the slope up to `$0280`, and shakes the screen when it hits floor or wall. A wall hit also sets `wram_boss_vars+64`, which the electric barriers of stage 0 wait for. Param 2 makes its next copy at its start point after 120 frames.

### Mine Tortoise (1C)
Sub states: 0 choose, 2 rest and sink, 4 chase, 6 go home, 8 turn, `$0A` burst, `$0C` float up, `$0E` bob at the surface. It goes home when it is more than `$60` from its start on either axis. Else it chases while the player is within `$60` on both axes, and rests if not. Killed in open water, the shell bursts, it gets `$10` health, row `$0E` and a smaller box, and floats up. It cannot be hit for the first 30 frames at the surface. Killed there or beside a wall, it is gone, and so it is if it floats into a wall.

### Wild Tank (1D)
Sub states: 0 buried, 2 rest 60 frames, 4 drive, 6 attack, 8 charge. It turns at walls and edges. Within `$40` of the player, with fewer than two mines live, it lays three mines, charges at `$0200` and pushes the player along. `$3C` counts its mines; while there are any, it stays alive off the screen. A mine that meets its own tank blows up. If Triad Thunder had lit that mine, the tank then loses 3 health a frame. Param 0 starts buried; no stage places it.

### Victoroid (1E)
Sub states: 0 fist attack, 2 lob bombs, 4 jump, 6 choose. Param 0, in stage 4, jumps straight up when a big shot of the player is live. Param 1, the "customer" in stage `$0B`, wears armour (shot 0E, param 4) that takes all hits. When it breaks, the enemy's param and state become 0, so a plain Victoroid starts in its place. The customer also lobs four bombs and does not jump away from shots.

### Tombort (1F)
Sub states: 2 fly, 4 fire, 6 turn, `$0A` fall. It fires three bullets whenever the player starts a new shot. The player can stand on it, and its touch does not hurt. Its wings are effect 1E. Spinning Blade (`$0A`, `$13`) cuts them off, and it falls.

### Atareeter (22)
Sub states: 0 wait, 2 wake, 4 walk at `$0020`, 6 stop, 8 stay. While it walks it removes floor blocks `$15`, `$16`, `$18` and `$19` under it. Triad Thunder (`$09`) stops the eating.

### Snow Rider (23)
Param 0 rides a sled, 2 is on foot, `$80` was thrown off its sled.

- On the sled it rides at `$0280`, waits 128 frames at walls and edges, and lobs an ice ball every 48 frames. The ball freezes the player until eight presses inside 30 frames. `$3B` stops a second ball from freezing.
- When the sled is destroyed it leaps off and cannot be hit while it rises.
- On foot it aims for 60 frames, then sends a blast along the snow.

Stage 2 places both param 0 and param 2. The credits also have a Snow Slider, likely the one on the sled.

### Walk Blaster (28)
Sub states: 0 walk, 2 attack, 4 fall, which ends in an explosion on the ground. After seven steps it fires a high shot, then ducks and fires a low one. If the player starts a shot within `$70`, it ducks at once and keeps firing while player shots are live.

### De Voux (29)
A core in a round shell (shot 13, 9 health). It can only be hurt without the shell.

- Without param bit 7 it hangs from the ceiling on four rocks (effect 15). It waits until the player is within `$80`, shakes 30 frames and falls. With bit 7 (`$82`, `$83`, `$88`) it is already falling. The low bits only number the rocks' place in `wram_boss_vars+64`.
- After it lands it faces the player once (8), then bounces across the floor and off walls (6) without aiming again. Floor type `$3F` burns it up (`$0A`) in 120 frames.
- When the shell breaks it goes to `$0C`. After 48 frames it opens, and 32 frames later four pieces start `$0120` away in x and y and fly **in** to the core at three times the speed table. There they vanish. 80 frames after they started a new shell is made, and the core aims and bounces again.

### Drimole-W (2B)
The enemy slot only looks after three shots, and cannot be hit. It leaves if fewer than four shot slots are free, though it uses three.

1. The body (param 0) is the one part to hit. The drill (param 2) sits on top of it and the pillar (param 4) stands below.
2. The drill rises 16 pixels, then pulls the body up, 4 pixels a frame, or 2 once it is in the roof. The pillar grows under it, and is solid.
3. At the roof the drill bores in, shakes for 48 frames and is gone. The body sinks to its first height and does nothing more.

When the body is destroyed the pillar explodes, and the slot blinks for 96 frames.

### Hamma Hamma (2D)
Sub states: 0 wait for the player within `$70`, 2 rest, 4 throw, 6 wait for the ambush, 8 drop, `$0A` break the floor, `$0C` explode with the floor.

- It throws two spiked balls on chains (shot 15, links effect 24), one after the other, then pulls each back. It throws again only within `$B0` of the player in x. Slots in `$3C` and `$3E`.
- Param 1, in stage 6, locks the camera at x `$0500`, walks the player to `$0520`, drops from above and breaks through floors.
- Param 2 starts with row `$0F` and takes the floor under it away when it is killed.
- Its shoulders are a second box with row `$0D`, which is off while it throws.

### Pole spark (32)
It slides `$28` up and down from its start at `$0120`, first towards the player.

### Ganseki Carrier (35)
A helicopter. Param 0 carries a spiked ball (1B), 1 a boulder (33), 2 stands on the ground with only its gun, 3 flies without cargo, 4 is the supply of stage 0. No stage places 0 or 3.

- Sub states: 0 patrol `$80` to each side with cargo, 2 patrol without, 4 stand and shoot, 6 let go of the rotor, 8 wait, `$0A` fall, `$0C` shoot in flight, `$0E` supply.
- On patrol it stops to fire when the player is in front and within `$10` in y.
- Param 1 drops its boulder within `$48` of the player, loses its rotor, lands and becomes a gun.
- Param 4 dives in, drops a spiked ball, flies off and makes the next one.
- The claw is shot 18, param 1. It opens when its `$35` is set.
