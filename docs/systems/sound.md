# Sound

The sound CPU (SPC700) has its own 64 KB of RAM. The game sends it the driver, songs, effects and samples through ports `$2140-$2143`.

The driver is X2's, byte for byte (2,783 bytes at `$02C0`), and so are the shared samples. X2's note `docs/systems/sound.md` describes its commands, tracks and samples, and all of that holds here. This note covers what X3 has of its own.

## Uploads

The table at `$09:8000` has 98 entries, `$00` to `$61`; `$03` to `$10` are empty. An entry is a distance from the start of bank `$09` (`data_formats.md`). An upload is a list of blocks: a size, a sound RAM address and the bytes. A size of 0 ends it, and the word after that is where to start running, used only by upload `$00`.

`$00:83D5` sends one. `A` is the number and `Y` the command that makes the driver listen.

| Upload | Holds | Sound RAM | Same as X2 |
| --- | --- | --- | --- |
| `$00` | driver and echo presets | `$02C0`, `$0DA0` | yes |
| `$01` | sound effects every stage has | `$1870` | no |
| `$02` | samples every stage has: directory, instruments, samples | `$3900`, `$39C8`, `$3AF4` | yes |
| `$11-$4C` | one song each | `$0DD0` | only `$11` and the silent ones |
| `$4D-$56` | one extra sample each | from `$39A8`, `$3AC4`, `$9804` | yes |
| `$57-$61` | extra effects for a stage or boss | `$1952`, `$3400` | no |

`$28` and `$32` to `$4C` are silent songs of 18 bytes.

`tools/sound.py` turns all of it into source. Each block is written with asar's `base`, so its labels are sound RAM addresses: `spc_12_track_0DE0` is a track of upload `$12`. The `sound` hint says which kind of block each sound RAM address holds.

## Playing a song

`$00:84CA` takes a song number from `$10` to `$31`. The 34 bytes at `$06:8087`, one per song, give the distance from `$06:8087` to the song's record: the song's upload, then the uploads it needs, then `$FF`. The extra uploads go first with command `$F9`, then the song with `$FA`, which also starts it. The upload number of the loaded song is kept in `$7E:FFFD`.

Song numbers and upload numbers are the same, except for `$28`, which plays upload `$30`. Song `$10` names upload `$10`, which is empty.

`$00:850F` sends extra effects only. Bosses use it for uploads `$58` to `$5F`.

## Effects

Upload `$01` has a count of 128, but only the 111 pointers from 1 to `$6F` are set. The 16 from number `$70` on, at `$1952`, are filled in by uploads `$57` to `$61`. Those blocks also have a header and 112 empty pointers at `$3400`. X2 repeats the 16 pointers after them; X3 does not.

## Wrong addresses in the original

Six jumps were left with an address from somewhere else. The source keeps them as they are.

| Effect | Jump at | Goes to | What happens |
| --- | --- | --- | --- |
| `$0E`, upload `$01` | `$1CC7` | `$1C94` | X2's address. Here it is inside the effect's own pointers, which play as a few notes until a `$17` ends it |
| `$1C`, upload `$01` | `$20E7` | `$20CC` | 3 bytes too early, inside a command. It is back in step 7 bytes later |
| `$75`, `$77`, `$78`, upload `$60` | `$362E`, `$369E`, `$36D7` | `$C3F0`, `$C460`, `$C499` | `$8DD0` too high, so the track runs on into sample data |
| `$72`, upload `$61` | `$359B` | `$C364` | the same |

The first two are written as a label plus an offset. The other four are listed under `strays` in the `sound` hint and stay numbers. Any other jump out of its block fails the build.
