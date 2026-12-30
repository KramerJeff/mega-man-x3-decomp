# C port

The game rewritten in portable C11 under `port/`. Each routine is proved by running it beside the real one.

## Layout

| Path | What it is |
| --- | --- |
| `port/include/machine.h` | `Game`: work RAM, ROM, the registers a routine takes and gives back, and the hooks to the hardware |
| `port/include/game.h` | reading and writing RAM, object fields, ROM and hardware registers |
| `port/src/` | the game. One C file per file in `asm/`, at the same path |
| `port/cx4/`, `port/sound/` | the Cx4 program and the sound driver |
| `port/play/` | what the whole game needs around it: tasks, time, sound, and the ROM beside it |
| `port/window/main.c` | the window, keyboard and speaker of `mmx3.exe` |
| `port/host/shadow.c` | the checker |
| `tools/port.py` | finds the ported routines, writes the headers and builds the library |
| `tools/port_project.py` | what the disassembly knows about each routine |
| `tools/live_out.py` | which registers each routine hands back |
| `tools/check_port.py` | the command that runs the checks |
| `config/port.yaml` | calls that read a register nobody set |

Most of the C was drafted by a tool from the disassembly; `docs/systems/drafter.md` says how. About 700 routines came over from X2, where the X3 code has the same shape. The rest was written by hand: boot, tasks, interrupts, the options and password screens, and code whose branches cross.

`names.h`, `routines.h`, `registry.c` and `stubs.c` are made in `build/port/`. A routine that is not in C yet is a stub that runs the original, so C and original code mix freely.

## How a routine is checked

1. A movie plays in the emulator. When the game reaches the start of a ported routine, the whole console is saved.
2. The original routine runs until it returns. The result is kept.
3. The console is loaded back and the C routine runs.
4. These must match: all work RAM, video RAM, colours, sprites, the Cx4's memory, the DMA channels, the sound ports, the video and colour addresses, the direct page and the data bank. So must every register and flag that some caller reads. When callers read only one half of A, only that half counts.
5. The console is loaded back and the game goes on, so a check never changes the game.

Two things are held still during a check: HDMA is off, and a Cx4 program that was already running is finished first. C code always finds the Cx4 done, because the port has no clock to wait for.

Three things are not compared:

- `$0000-$001F`. It is scratch. What one routine leaves there for the next is checked when the caller is in C.
- 128 bytes below the stack pointer.
- Registers that no caller reads. `live_out` finds the readers by following every caller.

## Random states

Movies do not reach every branch. After each check the RAM bytes the routine has just read are changed at random, up to 60 times a movie, and both versions run again. Code held in RAM is left alone.

A routine no movie reaches borrows a state from another routine. Its direct page is one the routine really uses, taken from the logs and from its callers. If that page is an object, the object must be live. A routine that gets nowhere waits before it borrows again, longer each time. One that has never returned after 6 tries is dropped.

Some routines need more than that: a graphics pointer or a partner object that only their own fight sets up. If every borrowed state was impossible, the routine gets a second pass, in which a pointer may lead to page zero. Both versions then read the same leftovers, so most of the code can still be compared. A difference found this way says `loose state` and proves less: the routine may have read scratch memory it had just written.

A made-up state can be impossible. Then the original does something no real state makes it do, and the state does not count. These are:

| What the original does | Why it is impossible |
| --- | --- |
| runs outside the known code, or jumps where its table does not point | the game never does |
| reads past the end of a table, or goes across the end of a bank | same |
| follows an object pointer out of work RAM, to `$0000`, into scratch or into its own stack | no object is there |
| follows a data pointer into page zero, its own stack or empty space | no data is there |
| writes through a pointer into ROM | the game never does |
| copies with DMA from scratch, its own stack or empty space | same |
| goes 256 bytes deep in stack | the routine calls itself for ever |

Four more differences do not count, because they come from the check and not from the C:

- The routine was called with A in the other width.
- The screen's blank began during the check and the sprites differ. The blank resets the sprite address, and C runs in no time.
- X or Y differs only above the width the original returned with.
- The return address differs after a routine dropped it to leave its caller too.

If the C waits far longer than the original did, the check stops it and says `it never stops waiting`.

Some impossible states still get through. Each was seen once or twice in 60 tries. The causes come from reading the original beside the values that differed:

- `queue_map_row` with a data bank for the block table that no stage has. The original writes the queue size through that bank, so it misses `$00A6`.
- `load_frame_tiles_ram` with a target that likely copies tiles over the stack: the original comes back with another data bank.
- `floor_quicksand` with a pointer in `$2C` that points at itself.

Check a folder in parts of about 14 files, one to nine minutes each. A routine that waits inside one from another part then says `it calls a routine that waits and is not in C`. Run those again without files and with `--only NAME ...`, which builds all the C.

A copy to video RAM starts two bus accesses after the write to `$420B`. C code must use `start_dma`, which waits for it. Without that, the next write to a video register reaches the copy that is just starting. The whole-game check does not see this, because there copies start at once.

`not reached` lists instructions that no run got to. The C for them was read, not proved.

## Routines that wait

A menu or a scene hands control to the other tasks with `task_yield` or `task_wait` and goes on a frame later. For these the original runs first, with the other tasks and the interrupts in between. The console is saved before and after each wait. The C routine must then reach the same wait with the same memory, and goes on from the state after it. `task_end` never comes back. A task that loops for ever is checked for its first 24 waits.

## The Cx4 program

`port/cx4/` holds the chip's own program in C, and `port/include/chip.h` what it works on: the chip's RAM, the ROM and `r0` to `r15`. `python -m tools.port_chip [FILES ...]` plays movies, and each time the game starts the chip it runs the emulated chip and the C from the same state. Then it does the same with changed registers and RAM. All of the chip's RAM must match, and the registers the routine names in `CHIP_JOB(name, outputs)`: those that hold a result. The other registers hold leftovers.

## The sound driver

`port/sound/` holds the sound driver in C, and `port/include/sound.h` what it works on: the sound CPU's RAM, the four ports and the sound chip's registers. Its state stays where the original keeps it, so all of sound RAM can be compared. `python -m tools.port_sound` does this in two ways:

- It loads every song and effect set into sound RAM, and runs the original and the C one tick or command at a time from the same state. It also sends random commands and changes voice state.
- It plays movies, and checks every tick, command and upload the game makes.

RAM, the writes to the sound chip and the answers on the ports must match. Left out are `$A0-$AF`, `$B3` and `$C4`, which every tick and command sets before use, and the stack. During an upload the echo area is left out too, because the chip writes there.

## The whole game

`python -m tools.play_port --build` makes `build/port/play/mmx3.exe`. Run it with the path of the ROM.

| Key | Button | Key | Button |
| --- | --- | --- | --- |
| arrows | direction pad | `C` | A (dash) |
| `Z` | B (jump) | `S` | X |
| `X` | Y (shoot) | `A`, `D` | L, R |
| Enter | Start | right Shift | Select |

Esc ends it. `--verify` runs the ROM beside it and stops at the first difference. `--frames N` ends it after N frames, `--hidden` opens no window.

The game, the Cx4 program and the sound driver run in C. LakeSnes supplies only the picture chip, DMA and the sound chip. Its sound CPU runs the console's boot ROM until the game has sent its driver; then it stops, and the C driver starts.

Each task is a Windows fiber, a thread that only switches when told. `port/play/tasks.c` holds the scheduler and the waits, because the original does them by swapping stacks.

The original empties its stack when the player skips the intro or goes back to the title. The C calls the title screens again from inside, so each return uses a little more of the task's 1 MB stack: an estimated 100 to 200 bytes, enough for thousands of returns.

`python -m tools.play_port [--movies ...]` checks this. It runs the C game and the ROM beside each other, and compares after every interrupt and every frame: work RAM, video RAM, colours, sprites, Cx4 RAM, the direct page and the data bank. Three things differ from a real console:

- Game logic takes no time, on both sides. So the slowdown of the real game does not happen, except in the two TAS movies: they store where the game lagged, and both sides repeat it (`docs/TAS.md`). The other movies do not reach the same places as on the normal emulator. Stage movies hold the stage number from the first frame, or the game would load the stage before the movie picks it.
- Both sides run the original sound driver, for the same number of cycles. The C driver has its own check.
- Not compared: `$0000-$001F`, the stacks, the saved stack pointers, and the parameter of a queued sound command that has none. The original leaves a stray value there.

## Rules

- No inline assembly.
- No code whose only purpose is to make the comparison pass.
- An original bug is kept only when the disassembly shows it, and is written up in `bugs.md`.

## Known gaps

- When an object finder finds no free slot, several callers of the original go on with 16-bit index registers and misread their next instruction (`find_enemy_slot` in `bugs.md`). The C goes on as if the slot search had just failed. No movie fills all slots.
- A routine whose A is 8 bits from one caller and 16 from another has one width in the checker. The five where that matters are in `porting_guide.md`. The whole-game check does see them.
- Four routines are not in C, because no C calls them: `draw_pause_x_parts` and `draw_pause_zero_parts`, whose work is in their caller, and `nmi_big_upload_end` and `nmi_big_upload_end_no_split`, the ends of the interrupt.
- `palette_add_long`, `palette_subtract_long`, `upload_sprite_tiles_long` and `load_section_palettes_changed` differ in made-up states. Nothing in the game calls them, so there is no real state to try. The first three only pass the call on to a routine that the movies do run.
- `maoh_part_half_speed`, `maoh_part_quarter_speed`, `maoh_part_three_quarter_speed` and `maoh_part_scale_speed_end` end by restoring what `maoh_part_scale_speed` saved. They are checked only as part of it.
