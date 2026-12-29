# Game flow

What runs after the boot task: attract mode, title, the play loop and the ending. Boot, tasks and sound are in `boot_and_interrupts.md`, stage loading in `loading_and_maps.md`, menus and text in `menus.md`.

State numbers step by two. The mode bytes nest:

| Byte | In front of the title | In play |
| --- | --- | --- |
| `wram_game_mode`, `$38` | 0 attract, 2 title menu, 4 wireframe logo | |
| `wram_game_step`, `$39`; `wram_game_sub_step`, `$3A`; `$3B` | Steps inside the mode | |
| `wram_play_mode`, `$D0` | | 0 `init_new_game`, 2 `run_play` |
| `wram_play_step`, `$D1` | | See the play loop |
| `wram_play_sub_step`, `$D2`; `wram_play_sub_sub_step`, `$D3`; `$D4` | | Steps inside that |

## Attract mode

`run_attract_mode` goes round: opening, title logo, wireframe logo, one demo, and again. Start goes to the title menu from any step.

| `wram_game_step` | Routine | What it does |
| --- | --- | --- |
| 0 | `attract_mode_start` | Clears the screen |
| 2 | `run_opening` | The story, below |
| 4 | `run_title_logo` | Moves the logo layers, then sets mode 4, `run_title_screen` |
| 6 | `run_demo` | Load, fade in, play, end |

`run_wireframe_logo` ends by setting mode 0, step 4, sub-step 4. That is `title_logo_pick_demo`: it copies 1024 bytes of demo data to `$7F:8406` and moves `wram_next_demo` on from 0 to 2 and round. The three entries of the table are the same, so there is one demo. Its data also gives the random seed, the stage and the checkpoint. Bit 0 of `wram_progress_flags` stops new songs while it runs. `wram_demo_state` 4 or the player's death ends it.

The opening uses the maps of stage 0:

| `wram_game_sub_step` | Routine | Checkpoint | Message |
| --- | --- | --- | --- |
| 0, 2 | `opening_load_first_scene`, `opening_first_scene` | 5 | `$3E` |
| 6, 8 | `opening_load_riot_scene`, `opening_riot_scene` | 6 | `$19` |
| `$0C`, `$0E` | `opening_load_dispatch_scene`, `opening_dispatch_scene` | a picture | `$22` |
| `$12`, `$14` | `opening_load_base_scene`, `opening_base_scene` | 1 | `$23`, then `$51` |
| `$16` | `opening_end` | | |

4, `$0A` and `$10` are `opening_wait`.

## Title menu

`run_title_menu`: load, choose, shoot. The row is in `$3C`: new game, password, options. The player's slot shows X beside the rows. After 240 frames without a move (255 the first time), attract mode starts again.

Start makes X fire a charged shot. After 60 frames, or Start again, the row runs: `title_menu_new_game`, `title_menu_password` or `title_menu_options`.

## Play loop

`init_new_game` clears all progress and gives 2 lives and 16 health. `run_play`:

| `wram_play_step` | Routine | What it does |
| --- | --- | --- |
| 0 | `open_stage_select` | Stage select. Goes straight to stage 0 until `wram_opening_done` is set |
| 2 | `run_stage_intro` | Shows the boss, fills the weapons, loads graphics |
| 4 | `run_stage` | The stage, below |
| 6 | `run_ending_step` | The ending |
| 8 | `play_nothing` | |
| `$0A` | `run_game_over_step` | Password, 2 lives, stage select |

`run_stage`:

| `wram_play_sub_step` | Routine | What it does |
| --- | --- | --- |
| 0 | `stage_load` | Loads the stage at `wram_checkpoint`, starts its song |
| 2 | `stage_fade_in` | Waits for the READY text |
| 4 | `stage_play` | One frame of play, and the pause menu |
| 6 | `stage_player_died` | Up to 240 frames, until `wram_death_done` is set |
| 8 | `stage_clear_wait` | 480 frames, or until `wram_stage_end` is negative |
| `$0A` | `run_stage_exit` | Weapon, story scenes, password |
| `$0C` | `play_nothing` | |
| `$0E` | `run_section_change` | Loads again at a new checkpoint. Keeps health and weapon, and the ready shots only while Hyper Charge runs |
| `$10` | `run_zero_lost_scene` | After Zero's death |

What a frame of play runs is in `objects.md`. `wram_stage_end` tells it to go on: positive ends the stage, negative is a section change.

**Death.**

- With no lives left it is game over. Otherwise one life goes and the stage loads at the last checkpoint. In stage `$0C` it is checkpoint 1, if the player got past checkpoint 0.
- When Zero dies (bit 7 of `wram_death_done`), no life is lost, but bit 6 of `wram_progress_flags` is set and Zero is gone for good. The scene at the base plays (stage 0, checkpoint 3), and X continues from the stage's checkpoint. In stage 0 it is game over.
- `wram_stage_flags` and `wram_stage_kept_flags` last until the stage is left.

## Boss intro

`stage_intro_check` shows it for stages 1 to 8 while the boss's weapon is not owned. It runs as stage `$0F`, with the real stage kept in `$0D3E`. The states in `wram_play_sub_sub_step` run from `boss_intro_load` to `boss_intro_end`: pieces fly in (enemy `$69`), a window opens, two flashes, the boss appears and poses, and its name is printed, text `$37` + stage. B, Y or Start skips it from state 4 on.

## Leaving a stage

`stage_exit_choose_scene` decides, in this order:

1. The weapon get screen, unless `wram_skip_weapon_get` is set or it is stage 0. That byte is set when no boss was shown, and by the exit in the pause menu.
2. `wram_final_stage` 5: the ending.
3. Exactly two weapons owned, once: Doppler's lab scene (stage `$0C`, checkpoint 7).
4. All eight weapons and `wram_final_stage` 0, once: the base scene (stage 0, checkpoint 3).
5. The password, then stage select. It also follows 3 and 4.

Bits 6 and 7 of `wram_story_scenes` keep 3 and 4 from playing again.

`run_weapon_get` uses the record at `$0D18` and stage `$10`: the weapon turns in the picture, the text runs, and X fires the weapon twice. B, Y or Start leaves. The messages are 2, then 2 + stage.

## Ending

1. `ending_burning_lab`: stage 0, checkpoint 4. White and red fades, X looks on, with Zero if not lost, message `$52`.
2. `ending_cast`: X runs, with Zero if not lost. Enemy names scroll by, message `$12`, then the bosses with messages `$69` to `$79`.
3. `ending_logo`: three texts, `$48` to `$4A`. It then waits for ever.

`wram_ending_started` is 1 in the first part and 2 from the cast on.

## Stages

| Stage | What | Weapon won |
| --- | --- | --- |
| 0 | Opening stage; also the base, the ending and the opening's scenes | |
| 1 | Blast Hornet | `$04` Parasitic Bomb |
| 2 | Blizzard Buffalo | `$0E` Frost Shield |
| 3 | Gravity Beetle | `$0C` Gravity Well |
| 4 | Toxic Seahorse | `$02` Acid Burst |
| 5 | Volt Catfish | `$06` Triad Thunder |
| 6 | Crush Crawfish | `$08` Spinning Blade |
| 7 | Tunnel Rhino | `$10` Tornado Fang |
| 8 | Neon Tiger | `$0A` Ray Splasher |
| 9 | Vile's factory, reached by teleporter | |
| `$0A` to `$0D` | Doppler's lab 1 to 4. `$0C` has the rematches, `$0D` Sigma | |
| `$0E` | Lab 2 while Vile is not beaten for good | |
| `$0F`, `$10`, `$11` | Boss intro, weapon get, title | |

## Progress

| Name | Meaning |
| --- | --- |
| `wram_progress_flags` | `$01` no new songs, `$04` Bit's talk seen, `$08` Byte's, `$10` Vile's, `$20` lab shown on the map, `$40` Zero lost, `$80` X has the sabre |
| `wram_armour`, `wram_ride_armours_and_chips` | See `player.md` |
| `wram_heart_tanks` | One bit for each stage, 1 to 8 |
| `wram_sub_tanks` | Four bytes: bit 7 owned, low bits the energy, at most 14 |
| `wram_rivals_beaten` | `$03` Bit, `$0C` Byte, `$30` Vile |
| `wram_rivals_appeared` | Stages where they came: low four bits Bit, high four Byte |
| `wram_rematches_won` | One bit for each rematch. A game over clears it |
| `wram_final_stage` | Lab stages beaten, 0 to 3; 5 when Sigma is beaten |
| `wram_stage_flags` | `$01` Zero was called, `$02` item map shown, `$04` ride armour destroyed |
| `wram_restart_song` | 9 starts the stage's song again after a section change |

## Leftovers

- `show_stage_exit_text` and `stage_exit_load_unused_scene`: nothing starts them, so states 4 to `$0A` and `$12` to `$16` of the stage exit never run. States `$1E` to `$22` never run either.
- `weapon_get_wipe` is skipped by `weapon_get_skip_wipe`.
- `load_demo_from_sram` and the `wireframe_logo_old_spin` group are not reached.
