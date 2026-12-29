# Boot, tasks and interrupts

Read from the code at `$00:8000-$00:83B8` and the RAM block at `$08:8000-$08:8623`. Code at `$7E:2000-$7E:2621` runs from RAM. Its ROM copy is at `$08:8000` plus the same offset.

Some entry points below have only an address. They are reached through a vector or a pointer and have no label of their own yet.

## Vectors

The ROM vectors point into low RAM, where boot writes three `JML` instructions copied from `$06:8075`.

| Vector | RAM | Label | Goes to |
| --- | --- | --- | --- |
| Native NMI | `$1FF3` | `ram_nmi_stub` | `nmi_handler`, `$7E:2000` |
| Native IRQ | `$1FF7` | `ram_irq_stub` | `irq_idle`, `$7E:23C0`, until the game changes it |
| Reset | none | `reset` | `$00:8000` |
| All others | `$1FFB` | `ram_crash_stub` | `crash_loop`, a loop that reads the Cx4 status for ever |

X2 has the three RAM jumps four bytes lower.

The IRQ target is changed by writing `$1FF8-$1FF9`:

- `run_wireframe_logo` (`$07:8000`) selects the split screen handler, `irq_split_screen` (`$7E:24AE`), one byte at a time.
- `stop_split_screen` (`$00:88A6`) puts `$7E:23C0` back and sets `SEI`.

## Reset

`reset` runs with interrupts off:

1. It clears `wram_sound_loaded`, so the sound program is sent again.
2. `cx4_setup` (`$00:80C1`) points the Cx4 at its program at `$02:8000` and sets its vectors.
3. `cx4_copy_stubs` (`$00:D8BF`) copies `$14F` bytes from `$00:D770` to `$7E:26A0`. The entries are `cx4_load_and_run`, `cx4_run`, `cx4_load_page`, `cx4_start_dma`, `cx4_run_last_page`, `cx4_load_page_no_guard` and `cx4_run_no_guard`. The first five turn NMI off while the Cx4 works; the `_no_guard` pair does not.
4. `$624` bytes go from `$08:8000` to `$7E:2000`, and 12 bytes from `$06:8075` to `$1FF3`.
5. The list at `$06:8000` sets the hardware registers. Each entry is a byte, a 16-bit address, then the values. The byte is the number of registers times two. If its low bit is set, each register gets two values in a row. A zero byte ends the list.
6. `$0000-$1FE1` and `$1FFE-$1FFF` are cleared. Each task slot gets its stack from the seven words at `$06:8067`.
7. `wram_random_seed` is set to `$0D37`.
8. The boot task (`task_boot`, `$00:81DA`) is started in slot 0, NMI is turned on, and the scheduler runs.

## Boot task

1. Loads the first graphics and palettes, then `boot_cx4` (`$00:D8D2`) tests the Cx4.
2. Shows text 6 for 120 frames.
3. Sets bit 0 of `wram_progress_flags` if B is held on pad 2, and clears it if not. `sound_play_song` does nothing while bit 0 or 1 is set.
4. Sends the sound program with `sound_upload`.
5. Checks the saved settings (below).
6. Plays song `$11` and shows the logo. `check_logo_skip` lets a button end it.
7. Jumps to `clear_objects_loop_2`, the loop that stands after `clear_objects` (which itself does not run). It clears `wram_game_mode`, then runs the mode once a frame: 0 `run_attract_mode`, 2 `run_title_menu`, 4 `run_title_screen`.

The settings at `$7E:FFC0-$7E:FFDA` survive a reset: `wram_pad_config`, `wram_next_demo`, `wram_sound_mode` and `wram_saved_password`. They are kept only when all of these hold. If not, 27 default bytes are copied from `$06:E0E3`.

- `wram_header_copy` matches the 32 bytes of `rom_header`.
- `$7E:FFC8` OR `$7E:FFC9` gives 0 or `$11`, and `wram_sound_mode` is `$F7` or `$F8`.
- The six button bytes use six different bits.
- Every password digit is 7 or less.

## Tasks

The game is a set of cooperative tasks. Slot `n` is `$10` bytes at `$30 + n * $10`:

| Offset | Meaning |
| --- | --- |
| `+0` | State: 0 free, 1 start, 2 waiting, 3 running |
| `+1` | Frames left to wait |
| `+2` | Start address, in bank `$00` |
| `+4` | Saved stack pointer |
| `+6` | Stack top |

| Slot | RAM | Stack top | Tasks |
| --- | --- | --- | --- |
| 0 | `$30` | `$013F` | boot, then the main game loop |
| 1 | `$40` | `$017F` | `start_load_section_sprites`, `start_load_graphics_set`, the title logo fade started by `wireframe_logo_end` |
| 2 | `$50` | `$01BF` | `start_load_section_tiles`, the palette flash started by `boss_explode_flash_start` |
| 3 | `$60` | `$01FF` | message text, from `start_message` |
| 4 | `$70` | `$023F` | `start_fade_in`, `start_fade_out` |
| 5 | `$80` | `$027F` | a layer 3 scroll started by the boss door. Never runs, see below |
| 6 | `$90` | `$02BF` | `start_unpack_graphics`, and the unused `start_unpack_fill` |

The door starts slot 5 only when `door_freezes_enemies` returns 0. It always returns 1.

Code waits for slots 1 and 2 by reading `$40` and `$50` until they are 0. Slots 1 to 3 are not queued: starting a task in a busy slot replaces it.

`scheduler` (`$00:80FB`) uses the stack at `$02FF` and waits until `wram_frame_done` (`$09CE`) is not zero. An interrupt does that once per frame. It adds one to `$09CB`, then walks slots 0 to 5:

- state 1: load the slot's stack and jump to the start address;
- state 2: take one off the wait. At zero, restore the stack and return into the task;
- anything else: next slot.

After slot 5 it clears `$09CE`, so the frame counts as done, and then looks at slot 6. State 1 starts it. State 2 resumes it at once without looking at the wait. So slot 6 is a background task that uses the time left over in a frame.

`$09CB` is `wram_task_frames`: it counts every frame the tasks run. `$09CF` counts every NMI, and nothing reads it.

| Routine | Use |
| --- | --- |
| `task_start` `$00:81A3` | Start address in A, slot offset in X. The long form is `task_start_long` |
| `task_stop` `$00:81B9` | Frees the slot at offset X |
| `task_stop_mask` `$00:81C0` | Frees every slot whose bit is set in A |
| `task_end` | Jumped to at the end of a task. The running task frees its own slot |
| `task_yield` `$00:8162` | Waits one frame |
| `task_wait` `$00:816E` | Waits A frames. The long form is `task_wait_long` |
| `task_yield_if_late` `$00:8187` | For slot 6: returns at once unless NMI has set bit 7 of `$09CE` |

`task_yield` and `task_wait` keep X, Y and the flags and lose A. `task_yield_if_late` also makes A 8-bit and changes N, V and Z.

The data bank and direct page are not saved. A task wakes up with whatever the last task left. Loaders that read from another bank therefore set bank `$06` before they wait and put their own back after; `yield_to_other_tasks` does this for slot 1.

## NMI

The handler saves the registers, sets the data bank to `$06`, turns the screen off, and then:

1. calls `nmi_dispatch`, which picks a mode from `wram_nmi_mode`;
2. sends one sound command with `nmi_send_sound`, unless this is a lag frame;
3. sets `$09CE` to `$FF` and clears `wram_nmi_skip`;
4. calls `read_joypads`.

A lag frame is one where the tasks have not finished: `$09CE` or `wram_nmi_skip` (`$09D0`) is not zero on entry. No write to `$09D0` other than the clears was found.

| `$09D1` | Mode |
| --- | --- |
| 0, 2 | `nmi_mode_normal`, `nmi_mode_same_as_normal`: video updates, HDMA on from `wram_hdma_enable`, and, when that is not 0, a copy of `$50` bytes from `$0952` to `$0902`. All of it is skipped on a lag frame, but brightness and the main and sub screen registers are still written |
| 4 | `nmi_mode_split`: video updates even on a lag frame, only BG3 shown, all scrolls zero, `$80` in `wram_irq_split`, and an IRQ set for line `$47` |

`$09D5` would force mode 4. No write to it was found. Nothing sets `$09D1` to 4 either: the game only clears it, or puts back a value saved before the pause menu.

Video updates, in order:

| Routine | Source | Destination |
| --- | --- | --- |
| `nmi_upload_oam_palette` | `$6000`, or `wram_sprite_copy` when `wram_copy_sprites` is set | OAM, `$220` bytes |
| | `wram_palette`, when `wram_palette_dirty` is set | All palettes |
| | `$0420`, when `wram_sprite_palette_dirty` is set | `$60` bytes from colour `$90` |
| | `$B5-$C0`, `$C5-$CF`, `wram_mosaic` | Scroll, window, colour maths, mode and mosaic registers |
| | `$0992-$0995`, when `wram_layer_3_scroll_off` is set | `$0973-$0976` and `$0978-$097B` in RAM |
| | `wram_hdma_channels`, seven records of 7 bytes | HDMA channels 7 to 1. The enable mask is built in `wram_hdma_enable` |
| `nmi_upload_vram` | `$7E:2622`, one bit of `wram_tilemap_dirty` per area | Fills VRAM areas with one byte pair, because the DMA source stays still |
| | `wram_vram_queue`, `wram_vram_queue_size` bytes used | Queue of DMAs: VRAM mode, address, size, 24-bit source |
| | `wram_tilemap_queue`, `wram_tilemap_queue_size` bytes used | Queue with the data inline: VRAM mode, address, one size byte, data |
| | `wram_vram_long_queue`, `wram_vram_long_queue_size` bytes used | The same format |
| `nmi_upload_big` | `$00:6300`, when `wram_big_upload` is set | `$900` bytes to the VRAM address in `wram_big_upload_vram` |

Each queue hangs the game on purpose if it overflows: `$100` bytes for the first two, `$800` for the long one.

Bits of `$A3`: 0 fills VRAM `$5000`, 1 `$5800`, 2 `$0800`, 3 `$6000`, 4 `$5A60`, 5 `$5E60`. The first three are `$1000` bytes, the fourth `$400`, the last two `$300`.

`nmi_unused_hook` reads `$1F66` and does nothing with it.

## IRQ

**Idle, `$7E:23C0`.** It clears the request and looks at `wram_irq_split`:

- 0: clears `$09D0`;
- bit 7 set: writes `$09D5`, masked with `$17`, to the main screen register, and clears `$09D0`;
- 2, 4 or 6: nothing more.

It then writes `$81` to `NMITIMEN`, which turns the IRQ off until the next NMI.

**Split screen, `$7E:24AE`.** Used only by the wireframe logo. NMI is off, and this handler does its work. `wram_irq_half_counter` (`$1FDC`) counts the interrupts:

- even, at line `$20` the first time and `$0E` after that: wait for horizontal blank, set the brightness from `wram_brightness`, and add one to `$09CE`, which lets the scheduler run. The next one is at line `$BE`;
- odd, at line `$BE`: wait for horizontal blank, turn the screen off, copy the display registers, read the joypads, then call `irq_upload_frame`, `irq_upload_palette` and `irq_set_scroll`. The next one is at line `$0E`.

`irq_upload_frame` copies `$2800` bytes from `$7E:B000` to VRAM `$6000` when `wram_surface_upload` (`$1FDD`) is set.

## Joypads

`read_joypads` waits for the automatic read to end. A value with any of its low four bits set counts as no buttons.

| | Pad 1 | Pad 2 |
| --- | --- | --- |
| Held | `wram_pad1_held` | `wram_pad2_held` |
| Held last frame | `wram_pad1_last` | `wram_pad2_last` |
| New this frame | `wram_pad1_pressed` | `wram_pad2_pressed` |

Pad 1 is left alone while `wram_pad1_off` is not zero. The light capsule uses this to play its demo.

`read_player_pad` turns pad 1 into `wram_player_pad_held` and `wram_player_pad_pressed`, by the button settings in `wram_pad_config`. `stage_play` skips it while `wram_freeze_player` is set.

## Sound queue

`sound_queue` (`$00:8579`) and `sound_queue_with` (`$00:857D`, parameter in Y) add a command and a parameter at `wram_sound_queue`: 16 pairs, write position `wram_sound_queue_end`. `nmi_send_sound` sends one pair per frame from read position `wram_sound_queue_start`:

- it sends only when `APUIO2` equals `wram_sound_counter`, then adds one to the counter;
- the parameter goes to `APUIO1` and the command to `APUIO0`;
- commands `$F0` to `$FD` also clear `APUIO2` and put the parameter in `APUIO3`;
- commands `$FE` and `$FF` clear `APUIO2` and put 2 in `APUIO3`; `APUIO1` keeps the parameter.

`sound_queue_at_object_long` works out the parameter from how far the object is from the player: half of `OBJ_X - wram_player_x`, held between -127 and 127. `sound_queue_centred_long` uses 0. `sound_play_song` and the sample loaders send most things without the queue: `sound_upload` waits for the sound chip itself. But `sound_play_song` queues `$FB` when the song is already loaded and needs no samples, and `sound_load_samples_fade_in` queues `$F5`.
