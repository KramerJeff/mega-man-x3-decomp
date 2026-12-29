# Menus and text

Stage select, pause, passwords, options and messages. When each one opens is in `game_flow.md`.

## Stage select

Code: `$00:C236` on, and `$03:8000-$03:8748`. It uses the camera record at `$1E58`:

| Address | Use |
| --- | --- |
| `$1E59`, `$1E5A` | State, step |
| `$1E7E`, `$1E80` | Timer, brightness |
| `$1E81`, `$1E82` | Cursor, last cursor |
| `$1E84` | Weapons owned, 0 to 8 (`count_beaten_stages`) |

The cursor is a byte offset into ten records of 9 bytes at `$06:9C04`: cursor x and y, map x and y, stage number. There are two rows of five. Up and down add or take `$2D`, left and right 9, and all go round. `$3F` is the lab. The square above it does nothing but make a sound.

| State | Routine |
| --- | --- |
| 0, 2, 4 | `stage_select_load`, `stage_select_draw_map`, `stage_select_fade_in` |
| 6 | `stage_select_reveal_lab` |
| 8 | `stage_select_nothing` |
| `$0A` | `stage_select_choose` |
| `$0C` | `stage_select_leave` |

- Below eight weapons the cursor jumps over the lab.
- With eight weapons and `wram_final_stage` 0, the lab appears with a shake and explosions. Bit 5 of `wram_progress_flags` makes it happen once.
- With eight weapons the cursor starts on the lab, and song `$23` plays in place of `$1D` (`stage_select_load`).
- B, Y or Start chooses. The lab gives stage `$0A` + `wram_final_stage`. Stage `$0B` becomes `$0E` while bit 4 of `wram_rivals_beaten` is clear.
- `wram_stage_select_cursor` keeps the square for the next time.
- `stage_select_portrait` shows the boss. The Cx4 scales it as it flies from the map to its frame.
- With the helmet, `stage_select_item_list` prints three lines: heart tank, sub tank or ride armour, capsule. An item not owned uses the next message, in another colour.

| Stage | Sub tank or ride armour | Capsule |
| --- | --- | --- |
| 1 | Chimera | Helmet chip |
| 2 | Sub tank | Legs |
| 3 | Frog | Buster chip |
| 4 | Kangaroo | Leg chip |
| 5 | Sub tank | Body |
| 6 | Hawk | Body chip |
| 7 | Sub tank | Helmet |
| 8 | Sub tank | Buster |

## Pause menu

`check_pause` opens it on Start, or when bit 5 of `$1F5D` asks. It is refused while `wram_pause_off` is set or the player has no health. The record is `wram_pause_menu`, `$1ED8`.

| Offset | Use | Offset | Use |
| --- | --- | --- | --- |
| `$01` | 0 open, 2 choose, 4 close | `$2A`, `$2B`, `$2C` | Fill timer, energy left, sub tank |
| `$02` | Section, below | `$34` | Busy |
| `$0A` | Item | `$35` | Weapon at the start |
| `$14` to `$26` | Saved display registers | `$37`, `$38` | Section to go back to, highlight |
| `$27` | Leave the stage | `$39` | `wram_pause_call_kind` |
| `$28` | Weapon to go back to | `$3D` | Timer of the call |

| Section | Routine |
| --- | --- |
| 0, 2, 4 | `pause_menu_weapons`, `pause_menu_sub_tanks`, `pause_menu_exit` |
| 6 | `pause_menu_slide_to_call` |
| 8 | `pause_menu_call_choose` |
| `$0A`, `$0C` | `pause_menu_call_wait_text`, `pause_menu_call_switch` |
| `$0E` | `pause_menu_slide_back` |
| `$10`, `$12`, `$14` | `pause_menu_call_forced`, then the same two |

Items are the weapon number, `$16` to `$1C` for sub tanks, `$1E` for the exit. Start closes the menu.

- **Weapon.** `apply_menu_weapon` runs on closing. A new weapon removes all shots and the charge, and `release_parasitic_bomb_targets` and `release_caught_enemies` let go of what the shots held. Hyper Charge ends.
- **Sub tank.** The fire button uses one. Each step of two frames gives 1 health. A full tank holds 14 and gives 28; any other gives what it holds. The tank is used up even if health is full before it is empty. `level_sub_tanks` then packs what is left into the first tanks. Zero cannot use them.
- **Exit.** `check_exit_allowed` wants stages 1 to 8 with that stage's weapon owned.

**Calling Zero or X.** R opens the second pane, L closes it. Start calls, and the two change places when the menu closes (state `$76`, see `player.md`).

| `wram_pause_call_kind` | When |
| --- | --- |
| 0 | X can call Zero |
| 2 | Zero can call X |
| 4 | Not possible: stages 0, 9, `$0C` and `$0D`; in a ride armour or a swap; Zero is lost or was called in this stage; bit 7 of `$1F5D` |

`$1F5D` is `wram_scene_vars+10`. A boss door sets bit 7, and so do other boss scenes. The line before a door (`update_zero_call_line`) sets bit 5 when Zero comes to it. The menu then opens by itself on the call pane with message `$2F`, and X comes back.

The menu saves what it overwrites: palettes at `$7F:BC00`, HDMA at `$7F:B600`, the first seven effects at `$7F:C840`, the back tile map (VRAM `$5800`) at `$7F:A400`. The front layer is drawn again. The way back is in `loading_and_maps.md`.

## Passwords

`run_password_entry` and `run_password_display` use `$1E58` too: column in `$1E5C`, row in `$1E5F`, digits from `$1E74`. `wram_saved_password` keeps the 16 digits.

On entry, Y raises a digit, and B cancels. Start, or Y on the button below the digits, tries the password. `wram_password_result` is 0 when it is accepted and 1 when cancelled.

A digit is 1 to 8 and holds three bits. `make_password` first packs six bytes:

| Offset | Holds |
| --- | --- |
| `$1C` | `wram_armour`, with the sub tanks |
| `$1D` | `wram_heart_tanks` |
| `$1E` | Weapons owned, inverted |
| `$1F` | Bits 0 and 1 a random key, bit 2 the sabre, bits 3 to 7 the parity of `$1C`, `$1D`, `$1E`, `$21`, `$20` |
| `$20` | `wram_ride_armours_and_chips` |
| `$21` | `wram_rivals_beaten`, bit 6 opening done, bit 7 Zero lost |

The key times `$11` is mixed into the five data bytes with an exclusive or. Six tables from `make_password_data` spread the bits over the digits, and `password_digit_values` changes the value of each digit by its place.

`read_password` turns it back and checks:

- All five parities must fit.
- The sabre needs all eight weapons and Zero lost.
- Without the opening done, everything else must be empty.

A wrong password plays sound `$5A` and clears all progress. A right one gives 2 lives.

Not kept: `wram_final_stage`, lives, the energy in sub tanks and weapons. All four chips together, the gold armour, are taken away. The buster chip alone gives Hyper Charge back, empty.

## Options

`run_options_menu` has eight rows: six buttons, sound, exit. The row is in `$7E:FF80`.

- `options_set_button`: press a button to give it to the row, or use left and right. If another row has it, the two swap. The settings are in `wram_pad_config`.
- `options_set_sound` changes `wram_sound_mode` between `$F7` and `$F8`.
- `options_exit` needs Start, Y or A.

## Messages

`start_message` takes the number in A and runs as task 3. Bit 7 leaves out the upload of the letters. Bit 6 of `wram_message_flags` puts the letters in front. The text is in bank `$39`.

A byte below `$80` is a letter. `$C0` and up set the palette with the low three bits. `$80` to `$8C` are commands:

| Byte | Routine | Byte | Routine |
| --- | --- | --- | --- |
| `$80` | `message_new_line` | `$87` | `message_pause` |
| `$81` | `message_wait_button` | `$88` | `message_set_letter_wait` |
| `$82` | `message_end` | `$89` | `message_set_position` |
| `$83` | `message_indent` | `$8A` | `message_next_cue` |
| `$84` | `message_marked_letter_49` | `$8B` | `message_set_cue` |
| `$85` | `message_marked_letter_47` | `$8C` | `message_plain_letter` |
| `$86` | `message_scroll` | | |

`wram_message_running` is set until the end. `wram_message_cue` tells scenes who speaks or when to go on: 1 Zero, or Mac or Doppler as a boss; 2 the player; 3 Dr Cain, or Doppler after the fight with Sigma. The other bosses talk while it is 0. `wram_message_paused` is set while no letters come. A held button speeds the text up.

`open_message_window` makes effect `$2A`, `update_message_window`: it grows a window, starts the message, waits and shrinks. `open_message_window_at` takes centre x and y, half width, half height and message from `$0000-$0008`. While it is up, bit 7 of `wram_message_state` is set, and pausing and weapon switching are off. Bits 2 and 3 of `$1F5F` keep it open between two messages.

## Original bugs

- `stage_select_scroll_start` always asks for `stage_select_scroll_hold`. The states that move the map between its two halves never run.

## Leftovers

- `check_exit_allowed` tests stage 5 with `wram_final_stage` 4, an X2 rule. X3 never sets 4.
- `open_wide_message_window` and `read_password_unused_return` are not called.
- `run_debug_map_editor` (`$03:874C`) edits blocks with two pads. Nothing calls it.
