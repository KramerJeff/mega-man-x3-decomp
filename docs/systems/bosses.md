# Bosses

Every boss, middle boss and rival is an enemy, so `objects.md` holds for them too. Types, shot types and rows of the damage table are in hexadecimal. Health `$20` is 32. Stages are numbered as in `enemies.md`.

## What they share

- `foo_run` jumps by `OBJ_SUB_STATE`, the attack. `OBJ_STEP` is the step of the attack.
- The intro ends by filling health to `$20`, one every two frames.
- Most copy state, sub state and step to `wram_scene_vars+1` to `+3`. Their shots read them there, and end when they see state 4.
- `blink_boss_after_hit`: after a hit the boss blinks for 60 frames (Doppler 96) on row 1, where nothing hurts. The real row is kept in `wram_scene_vars+4`. Worm Seeker-R and Hell Crusher blink but keep their row, so they can be hurt again at once.
- `end_if_player_dead` stops the fight when the player dies. `boss_death_begin` and `boss_explode` run the defeat.
- Bit 0 of `$1F5F` marks a locked fight and keeps the boss doors shut.
- `wram_boss_vars` is shared scratch: orders between parts, counts of live shots. Its meaning is different for each boss.
- `player_held_by_boss` holds the player for a grab. The boss or shot that made the grab counts the frames with a new press. The count starts again every 30 frames, so all the presses must fall in one such window.

## Table
"Hurt most by" gives damage as normal, charged. The sabre takes 16 on rows `$12` to `$20`, and 30 on rows 2, 3, `$10` and `$21`. Touch is the usual damage; some attacks do more.

| Type | Routine | Stage | Health, touch, row | Hurt most by |
| --- | --- | --- | --- | --- |
| 27 | `update_worm_seeker` | 8 | `$40`, 4, `$21` | Charged Spinning Blade 30. Triad Thunder, Frost Shield 15 |
| 30 | `update_hell_crusher` | 7 | `$20`, 2, `$19` | Spinning Blade 2, 4 |
| 42 | `update_hotareeca` | 4 | `$20`, 2, `$1A` | Frost Shield 3, 5. Triad Thunder 3 |
| 46 | `update_bit` | Maverick stages | `$20`, 1, `$1A` | the same |
| 47 | `update_byte` | Maverick stages | `$20`, 1, `$1B` | Ray Splasher 2, 5. Tornado Fang 2, 5 |
| 48 | `update_doppler` | `$0C` | `$20`, 6, `$1E` | Acid Burst 3, 5 |
| 49 | `update_vile_ride_armour` | 9 | `$20`, 2, `$1C` | Spinning Blade 2, 5. Ray Splasher 2, 5 |
| 4A | `update_volt_kurageil` | `$0B` | `$20`, 6, `$1A` | as Bit |
| 4F | `update_shurikein` | 1 | `$12`, 3, `$18` | Acid Burst 3, 5 |
| 50 | `update_maoh` | 0 | `$20`, 1, `$10` | Spinning Blade 15, 30. Buster 2, 3, 4 |
| 51 | `update_rex` | `$0A` | `$20`, 8, 2 | Charged Spinning Blade 30 |
| 52 | `update_blizzard_buffalo` | 2 | `$20`, 3, `$13` | Parasitic Bomb 3, 3; latched 4 |
| 53 | `update_blast_hornet` | 1 | `$20`, 3, `$12` | Gravity Well, see below |
| 54 | `update_crush_crawfish` | 6 | `$20`, 4, `$17` | Triad Thunder 3, 3 |
| 55 | `update_tunnel_rhino` | 7 | `$20`, 3, `$18` | Acid Burst 3, 5 |
| 56 | `update_neon_tiger` | 8 | `$20`, 3, `$19` | Spinning Blade 2, 4 |
| 57 | `update_toxic_seahorse` | 4 | `$20`, 2, `$15` | Frost Shield 3, 5 |
| 58 | `update_volt_catfish` | 5 | `$20`, 2, `$16` | Tornado Fang 2, 3 |
| 59 | `update_gravity_beetle` | 3 | `$20`, 3, `$14` | Ray Splasher 2, 5 |
| 5A | `update_press_disposer` | `$0A` | `$20`, 6, `$1B` | as Byte |
| 5B | `update_mosquitus` | `$0B` | `$20`, 8, `$10` | Spinning Blade 15, 30 |
| 5D | `update_godkarmachine` | `$0A` | `$20`, 8, `$14` | Ray Splasher 2, 5 |
| 5E | `update_sigma` | `$0D` | `$20`, 8, `$1F` | Spinning Blade 2, 5. Frost Shield 2, 4 |
| 5F | `update_kaiser_sigma` | `$0D` | `$20`, 8, `$20` | Charged buster 1 to 3. All weapons bounce off |
| 61 | `update_vile` | 9, `$0E` | `$20`, 4, `$1C` | Spinning Blade 2, 5. Ray Splasher 2, 5 |
| 62 | `update_mac` | 0 | `$20`, 2, 3 | Charged Spinning Blade 30 |
| 63 | `update_goliath` | `$0E` | `$20`, 6, `$1D` | Parasitic Bomb 2, 3. Tornado Fang 2, 3 |

Rex-2000 and Volt Kurageil get their names from the credits by their place in the list, so they are likely, not proved.

## Opening

### Maoh the Giant (50)
Nine slots: the body, two fists and six arm links, told apart by sub state. Only the body can be hurt. `maoh_choose` bobs half the time, but not more than twice in a row. Else it sends a random fist straight down, or the fist on the player's side at the player. The body's `OBJ_PARAM` holds the order for the fists, and the fist clears it when it is back. A fist on the floor shakes the screen and breaks the floor blocks. The defeat sets `wram_opening_done`.

### Mac (62)
- Param 0 is a scene. He talks (message `$34`), fires the shot that catches X (shot 1C, `$80`), and leaves when X is carried off.
- Param 1 fights Zero. `mac_fight_wait` waits 120 frames the first time, then 60. `mac_fight_attack` starts at one of four places, one in four each: jump and fire on the way down, one big shot and then rapid ones, rapid ones only, or a leap at the player. All shots are aimed.

## Middle bosses
Hotareeca, Shurikein, Worm Seeker-R and Hell Crusher drop an item from group 1.

### Shurikein (4F) and Genjibo (2C)
`update_genjibo` is a fly that comes down, makes Shurikein in its beam, and leaves. Shurikein is a layer 3 picture, turned and scaled by the Cx4. It keeps its size, spin and timers in `wram_fade_palette`. The order is fixed: spin up, dash along the floor (`$0400`, until it has met 8 walls; a hit makes it hop), circle the room, and, below 9 health, eight bounces.

### Hotareeca (42)
It appears when `wram_section_data` is 8. Swimming (`OBJ_SUB_STATE`) and shooting (`OBJ_STEP`) run side by side. It swims at one of two heights and changes between them. Three homing shots and six lobbed ones (shot 30) come by turns, one every 30 frames. The next set waits until `wram_boss_vars+64`, the count of live shots, is 0. A hit makes it flinch for 10 frames.

### Worm Seeker-R (27)
- The head runs a figure of eight (`worm_seeker_loop`). At two points of the upper loop it goes down three times in four, and at two points of the lower loop it climbs half the time.
- It fires both claws (shot 11) in the middle of a climb or descent, and at two points of the upper loop. A claw ends at its eighth bounce.
- The head writes its path into a ring of `$120` places at `wram_boss_vars+64` and after. The five segments, on row `$22`, read it later.
- It blinks for 96 frames after a hit.

### Hell Crusher (30)
Three slots by sub state: `hell_crusher_body`, `hell_crusher_arm`, `hell_crusher_tracks`. The tracks are drawn on the back layer, and the player can stand on them.

| Player is | The body |
| --- | --- |
| behind it | backs away, then hangs |
| not level with it | hangs: drills into the roof, pulls itself up, lets the tracks ram alone |
| within `$60` | uses the arm drill |
| further away | rams the left wall |

`wram_boss_vars+65` is the order between the parts: 1 fire the arm drill, 2 roof drill in or arm drill back, 3 body is up, 4 roof drill back, 5 tracks back. Both drills are shot 2F and deflect everything. It blinks for 96 frames after a hit.

### Rex-2000 (51)
It is solid and drives between x `$0A80` and `$0B20`. At each end `rex_attack` fires a missile. Then a player in front, to his left, gets mouth fire for 120 frames and one more missile, and a player behind four missiles. A missile falls to any hit.

It makes the spiked ceiling (enemy 3E). `wram_scene_vars+5` counts the drops left, from 9, one every 300 frames. Below 4 Rex stands still. At 2 Rex is destroyed. Breaking the ceiling machine stops the count. If Zero is not lost, he comes to stop the ceiling (scene `$0C`).

### Mosquitus (5B)
- `mosquitus_hover` lasts 30, 60, 90 or 120 frames. When time is out he throws the ball if the player is higher, else swoops as soon as the player is within `$30` in x.
- The ball (shot 28) homes for up to 256 frames and comes back. Each new ball turns more often than the last, from every seventh frame to every second.
- A swoop that catches the player drains 4 health after 60 frames and then every 90, seven times at most. Eight presses break free.
- A swoop that misses drinks from one of 15 pools, in three colours by turns. The colour goes to `$3D`. The second, different colour makes a spout: low, tall, or one that throws sticky drops which hold the player.
- Beaten by X he explodes. Beaten by Zero he hovers and crashes into Zero, whose health becomes 1, and scene `$0E` starts.

## Rivals

`wram_rivals_beaten`: Bit `$03`, Byte `$0C`, Vile `$30`. `wram_rivals_appeared` holds the stage where Bit (low four bits) and Byte (high four) last came.

| | Comes with | Got away | Destroyed | Destroyed by |
| --- | --- | --- | --- | --- |
| Bit | 2 to 4 weapons; always at 4 | `$01` | `$03` | Frost Shield, Triad Thunder |
| Byte | 5 to 7 weapons; always at 7 | `$04` | `$0C` | Ray Splasher, Tornado Fang |
| Vile | stage 9 | `$20` | `$30` | Spinning Blade, Ray Splasher |

The last shot decides. With fewer weapons than "always", Bit and Byte come half the time, or always in the stage kept in `wram_rivals_appeared`. They stay away once beaten, and from a stage whose weapon is owned.

- Stage `$0A`: both destroyed opens the rival gate, and behind it is Press Disposer. Else `update_rival_fusion` (45) plays the scene with those who are left, and makes Godkarmachine.
- Any Vile bit closes the ways to stage 9. Without bit `$10` the second lab stage is `$0E`, with Vile in Goliath. With it, it is `$0B`, with Mosquitus and Volt Kurageil.

### Bit (46)
`bit_throw` throws one ring, or two below 16 health. Then `bit_dash` makes 3 to 6 sword dashes (`$3A`): he jumps, waits until he falls to within `$18` of the player's height, and dashes at `$0400` to the wall. `$3B` counts the rounds: the ring grabs in even ones and homes in odd ones. The grabbing ring flies to the wall, sinks, and sweeps the floor. Six presses break free. The sword deflects shots. `$3D` 1 means he gets away.

### Byte (47)
Mine and charge by turns, with 60 frames between. After a combo he charges again.

- `byte_throw_mine`: the mine sticks to a wall for `$1E0` frames and pulls the player. It does no damage itself. It blows up when his charge hits the wall.
- `byte_charge` runs at `$0400`. The wall hit holds a player who touches a wall, for up to 60 frames.
- `byte_combo`, when the charge touches the player: an uppercut to the ceiling, then a punch into a wall if the player comes down within `$38` in x and `$40` in y.

### Vile's ride armour (49)
Made with Vile on top (enemy 61, param 0). It dashes up to `$0600`, stops within `$30` of the player or at a wall, punches, and rests 60 frames, or 120 while the player is in state `$74`. If the player is still within `$30` it punches again. A player with a wall behind is pinned to it. When it explodes Vile jumps off and fights on foot.

### Vile (61)

| Sub state | Attack |
| --- | --- |
| 0 `vile_leap` | Leap at the player and drop a flame bomb, which runs along the floor |
| 2 `vile_hover_volley` | Rise and fire six aimed shots |
| 4 `vile_wait` | Wait 30 frames, then `$36` |
| 6 `vile_hover_capture_shot` | Rise and fire a shot that splits in five. A piece holds the player until eight presses |
| 8 `vile_grab` | Dash at `$0400`, lift, hurt, hold for 60 frames, hurt again |

In stage 9 leap and volley come by turns. In stage `$0E` each leap is followed by 2 or 6, half each, and a captured player (`wram_boss_vars+65`) by the grab. In stage 9 both endings open the wall (`vile_open_factory_exit`). In stage `$0E` he explodes, and `wram_final_stage` becomes 2.

### Goliath (63)
`goliath_wait` picks: lob 1 in 4, dash 2 in 4, beam 1 in 4. After a lob or a beam he always dashes. The waits are 120 frames after a lob, 48 after a dash, 60 after a beam.

- `goliath_lob`: three capsules, each shorter than the last, that stand as solid pillars. They break when he comes within `$28`.
- `goliath_dash`: up to `$0400` into the wall, which shakes the screen for 50 frames.
- `goliath_beam`: charges 180, 140, 100 or 80 frames at random, for 10, 8, 6 or 4 damage. He cannot be hurt meanwhile.

Beaten, his slot becomes type 61, param 2: Vile on foot with a full bar.

### Godkarmachine O Inary (5D)
`godkarmachine_choose`: the homing pair if the low byte of the player's x is `$A0` or more, else cannon or hands at random.

- `godkarmachine_cannon`: one to four shots. If the player is higher he flies up first. A shot splits up and down at the wall.
- `godkarmachine_hands`: the grab hand, then the punch hand. The hands and the solid body box are enemy 43, by param: 0 body, 2 grab, 4 punch, 6 carries the player to the wall. A hand that holds the player shoots up to the ceiling with them.
- `godkarmachine_homing`: two shots of `$0F` damage. He waits until both are gone (`wram_boss_vars+65` is 3).

`wram_final_stage` becomes 1.

### Press Disposer (5A)
Parts by param: 0 body, 1 acid spitter, 2 grab hand, 3 a hitbox at the right end of the floor, 4 crane. Types 67 and 68 are the links of the hand and of the spitter. The body has row `$0D`; the small box of the head takes the damage.

`wram_boss_vars+64` is the order: 0 none, 1 hand, 2 spitter, 3 spitter destroyed, 4 slam, 5 and 6 spitter or hand must stop for a slam.

- **Slam**, when the player is far right (x `$16D0`, y `$0680` or more) or junk is there. 48 frames of shaking, then `$20` damage under it.
- **Hand**: grabs the player and carries them under the press.
- **Spitter**: four globs (shot 1B). It has its own health. Once it is destroyed, the next slam floods the floor with acid. After that only the hand attacks; junk still falls, but it dissolves and its guns are silent.
- **Crane**: drops junk, one piece at a time. Half are blocks to stand on, half guns. They ride to the right.
- **Right end**: `$20` damage until the flood. What it is in the picture is not known.

`wram_final_stage` becomes 1.

### Volt Kurageil (4A)
Six slots by param: 0 body, 1 and 2 side guns, 3 bottom gun, 4 and 5 hands. Only the body can be hurt. It drifts towards the player for 112 frames, then puts the number of a part in `wram_boss_vars+64`:

- player higher: the gun on that side, three circling shots;
- player lower: the bottom gun within `$40` in x, six homing shots; else the hand on that side.

`wram_final_stage` becomes 2.

## The eight Mavericks

- In their own stage they are skipped when the weapon is owned: the start goes straight to the end of the stage. Beaten, they give the weapon and end the stage.
- In stage `$0C`, `end_rematch` sets their bit in `wram_rematches_won` and reloads at checkpoint 1. Rhino, Tiger, Seahorse, Beetle and Crawfish only stay when `wram_stage_kept_flags` is the number of their room. Catfish, Hornet and Buffalo have no such test.

| Boss | Weapon | Energy at `wram_weapon_energy` | Rematch bit | Room |
| --- | --- | --- | --- | --- |
| Blast Hornet | Parasitic Bomb | +2 | `$01` | 4 |
| Blizzard Buffalo | Frost Shield | +12 | `$02` | 5 |
| Toxic Seahorse | Acid Burst | +0 | `$04` | 7 |
| Neon Tiger | Ray Splasher | +8 | `$08` | `$0B` |
| Volt Catfish | Triad Thunder | +4 | `$10` | 8 |
| Gravity Beetle | Gravity Well | +10 | `$20` | 6 |
| Tunnel Rhino | Tornado Fang | +14 | `$40` | `$0A` |
| Crush Crawfish | Spinning Blade | +6 | `$80` | 9 |

### Blast Hornet (53)
The order is fixed: path, sting, spread shot, path. The path is a figure of eight; at two points of it he stings 15 times out of 16. The spread is five sticky bombs that burst after 180 frames.

Below 20 health he goes to `blast_hornet_swarm` after the next dive and stays there. A sight looks for the player for up to 300 frames, and meanwhile he lets out up to four babies that circle him. When the sight locks on, they home in on the player. When its time runs out, they fly off.

Gravity Well holds him and takes 1 health every 32 frames, four at most. The charged one lifts him, and the fall takes 6.

### Blizzard Buffalo (52)
The first move is a dash. After that, first match:

1. He is off the screen: ram or beam, at random.
2. His ice is still about: ram, which breaks it.
3. Player high up: ice balls, or a dash away from the wall.
4. Else the grabbing charge, ice balls, beam or ram, at random.

The beam needs 16 health or less; otherwise he dashes. It freezes the player until eight presses; he deflects shots meanwhile. The charge carries the player to the further wall; five presses of B break free. The Parasitic Bomb (shots `$08`, `$11`, `$1E`) staggers him for 30 frames.

### Toxic Seahorse (57)
One or two hops, then one acid ball, or two hopping blobs below 16 health. One time in eight he hops again first. After 120 frames of rest he hops, or below 16 health, and also at the full 32, melts half the time (`toxic_seahorse_rest` tests only bit 4): he sinks into the floor and rises at one of eight places. Frost Shield stops him for 50 frames, and breaks balls and blobs in one hit.

### Neon Tiger (56)
One of four at random. From the floor: circle the room, rays, leap to the wall, rays. The same below 10 health: circle, rays, and twice the glowing dash. From the wall: circle, rays, pounce, rays.

A charged buster shot makes him guard for 60 frames on row `$0D`. He cannot be hurt in the dash. Spinning Blade throws him back.

### Volt Catfish (58)
With 16 health or more he hops, then picks a running spark or the net, half each. If he does not face the far wall, the net becomes the spark. The net is six balls on the wall; he pulls them back, and the player with them, and gives off a shock. Below 16 he only charges up: lightning, two guards, eight rounds of sparks, then a dash for 6 damage. He deflects shots meanwhile, except that Tornado Fang takes 2 and ends the attack. It otherwise stops him for 60 frames.

### Gravity Beetle (59)
One to three hops, then a dash one time in four, else one or two bouncing gravity balls. A ball grows and doubles its damage on its first two bounces. Below 16 health, in the middle of the room, the black hole comes in place of the balls. It stays until he is beaten, and then he only hops and dashes. The dash throws the player at the ceiling. Ray Splasher stops him for 30 frames, and ends the dash without damage.

### Tunnel Rhino (55)
With 12 health or more: big drills one time in four if none is live (`$3D`), else a charge. The big drills are followed at once by a full charge. A quarter of the other charges are feints (`$3B`), and only those that cross the middle of the room: he brakes and fires three small drills. Below 12: the glowing charge, which deflects shots and throws the player up, and the big drills by turns. Acid Burst knocks him out of any attack.

### Crush Crawfish (54)
Player high up: claw and crawlers by turns. Below 16 health, half the time a backwards dash that shoves the player to the wall. Else the grab: it crushes every 32 frames for up to 191 frames, or until eight presses. `$3C` bit 7 means the claw is on his arm. A crawler sits on the player and drags them down. Triad Thunder shocks him for 60 frames and makes him let go.

## The end

### Dr. Doppler (48)
`doppler_guard` comes before every attack; then energy balls and charge by turns, balls first (`$3C`). The guard waits 120 frames for a shot. If one comes he raises a shield for 90 frames, and a hit heals him by its damage. The charge has a barrier that does 8 damage and deflects shots. The defeat sets `wram_final_stage` to 3.

### Sigma (5E)
Nothing is random:

1. `sigma_fireballs`: six fireballs. While the shield is out, he repeats them.
2. `sigma_leap`: if the player is within `$60` in x at the top, he fires once from the air.
3. With 16 or more health, fireballs again. Below, `sigma_throw_shield`, then fireballs.

The shield deflects shots, in his hand or thrown. Its path is longer below 8 health. `wram_boss_vars+65` is 1 while it flies. Beaten, the slot becomes type 5F.

### Kaiser Sigma (5F)
Enemy 44 is his arms and body, effect 38 his mouth. The order is fixed: `kaiser_sigma_move` to the left, four homing missiles, move to the right, beam. `$3C` is 1 on the left. The beam goes high or low by the player's height on the screen (`$60`). It drains one health every 8 frames, or 16 with the body armour. A drifting shot, 1 health, also comes every 128 frames.

### Sigma Virus (60, 64)
- `update_sigma_virus_chase`: a Cx4 wireframe face that follows the player up the shaft, one pixel a frame. It cannot be hurt. A touch holds the player (state `$1E`). The next hit, in the shaft the lava's, puts him in the hurt state and so frees him. It does not go below the middle of the screen. It shrinks as it goes, and leaves at camera y `$0680`. The rising lava is small object 20.
- `update_sigma_virus_end`: the last scene. Message `$50`, then `$18`, then scene `$12`: Zero strikes the face, or Doppler if Zero is lost.
